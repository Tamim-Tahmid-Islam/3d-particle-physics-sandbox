#include "Camera.h"
#include "ParticleSystem.h"
#include "PhysicsWorld.h"
#include "Renderer.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace {

constexpr int kInitialWidth = 1280;
constexpr int kInitialHeight = 720;
constexpr int kTimerIntervalMs = 16;
constexpr float kFixedDt = 1.0f / 60.0f;
constexpr float kSphereMoveSpeed = 4.5f; // units per second

enum MenuAction {
    MENU_EMITTER_FOUNTAIN = 1,
    MENU_EMITTER_RADIAL_BURST,
    MENU_EMITTER_VORTEX,
    MENU_TOGGLE_BLEND,
    MENU_TOGGLE_VELOCITY_VECTORS,
    MENU_TOGGLE_LIGHTING,
    MENU_TOGGLE_WIREFRAME,
    MENU_GRAVITY_DECREASE,
    MENU_GRAVITY_INCREASE,
    MENU_RESTITUTION_DECREASE,
    MENU_RESTITUTION_INCREASE,
    MENU_RESET_SPHERE,
    MENU_CAM_PRESET_DEFAULT,
    MENU_CAM_PRESET_FRONT,
    MENU_CAM_PRESET_TOP,
    MENU_CAM_PRESET_LOW,
    MENU_CAM_ZOOM_IN,
    MENU_CAM_ZOOM_OUT,
    MENU_TOGGLE_PAUSE,
    MENU_RESET_SIM,
    MENU_SAVE_SCREENSHOT,
    MENU_EXIT
};

struct AppState {
    Camera camera;
    PhysicsWorld world;
    ParticleSystem particles;
    RenderConfig renderConfig;
    Renderer renderer;

    int windowWidth = kInitialWidth;
    int windowHeight = kInitialHeight;
    bool paused = false;

    // Mouse orbit tracking
    bool leftMouseDown = false;
    int lastMouseX = 0;
    int lastMouseY = 0;

    // Smooth sphere movement key states
    bool moveNegZ = false; // W / Up
    bool movePosZ = false; // S / Down
    bool moveNegX = false; // A / Left
    bool movePosX = false; // D / Right

    // Timing and FPS tracking
    std::chrono::steady_clock::time_point lastTickTime;
    float accumulator = 0.0f;
    float fpsTimer = 0.0f;
    int frameCount = 0;
    float measuredFps = 60.0f;
    float lastFrameDt = kFixedDt;

    std::string pendingScreenshotPath;
    int screenshotCounter = 0;
};

AppState g_app;

void updateSphereFromKeys(float dt) {
    float dx = 0.0f;
    float dz = 0.0f;
    if (g_app.moveNegX) dx -= 1.0f;
    if (g_app.movePosX) dx += 1.0f;
    if (g_app.moveNegZ) dz -= 1.0f;
    if (g_app.movePosZ) dz += 1.0f;

    if (dx != 0.0f || dz != 0.0f) {
        const float step = kSphereMoveSpeed * dt;
        g_app.world.moveSphere(dx * step, dz * step);
    }
}

void resetSimulation() {
    g_app.world.reset();
    g_app.particles.reset();
    g_app.paused = false;
}

void handleAction(int action) {
    switch (action) {
        case MENU_EMITTER_FOUNTAIN:
            g_app.particles.setEmitterMode(EmitterMode::Fountain);
            break;
        case MENU_EMITTER_RADIAL_BURST:
            g_app.particles.setEmitterMode(EmitterMode::RadialBurst);
            break;
        case MENU_EMITTER_VORTEX:
            g_app.particles.setEmitterMode(EmitterMode::Vortex);
            break;
        case MENU_TOGGLE_BLEND:
            g_app.renderConfig.additiveBlend = !g_app.renderConfig.additiveBlend;
            break;
        case MENU_TOGGLE_VELOCITY_VECTORS:
            g_app.renderConfig.showVelocityVectors = !g_app.renderConfig.showVelocityVectors;
            break;
        case MENU_TOGGLE_LIGHTING:
            g_app.renderConfig.lightingEnabled = !g_app.renderConfig.lightingEnabled;
            break;
        case MENU_TOGGLE_WIREFRAME:
            g_app.renderConfig.wireframeMode = !g_app.renderConfig.wireframeMode;
            break;
        case MENU_GRAVITY_DECREASE:
            g_app.world.adjustGravityY(-1.0f);
            break;
        case MENU_GRAVITY_INCREASE:
            g_app.world.adjustGravityY(1.0f);
            break;
        case MENU_RESTITUTION_DECREASE:
            g_app.world.adjustRestitution(-0.05f);
            break;
        case MENU_RESTITUTION_INCREASE:
            g_app.world.adjustRestitution(0.05f);
            break;
        case MENU_RESET_SPHERE:
            g_app.world.resetSpherePosition();
            break;
        case MENU_CAM_PRESET_DEFAULT:
            g_app.camera.applyPreset(0);
            break;
        case MENU_CAM_PRESET_FRONT:
            g_app.camera.applyPreset(1);
            break;
        case MENU_CAM_PRESET_TOP:
            g_app.camera.applyPreset(2);
            break;
        case MENU_CAM_PRESET_LOW:
            g_app.camera.applyPreset(3);
            break;
        case MENU_CAM_ZOOM_IN:
            g_app.camera.zoom(-1.2f);
            break;
        case MENU_CAM_ZOOM_OUT:
            g_app.camera.zoom(1.2f);
            break;
        case MENU_TOGGLE_PAUSE:
            g_app.paused = !g_app.paused;
            break;
        case MENU_RESET_SIM:
            resetSimulation();
            break;
        case MENU_SAVE_SCREENSHOT: {
            char nameBuf[64];
            ++g_app.screenshotCounter;
            std::snprintf(nameBuf, sizeof(nameBuf), "screenshot_%03d.bmp", g_app.screenshotCounter);
            g_app.pendingScreenshotPath = nameBuf;
            break;
        }
        case MENU_EXIT:
            g_app.renderer.cleanup();
#ifdef FREEGLUT
            glutLeaveMainLoop();
#else
            std::exit(0);
#endif
            break;
        default:
            break;
    }
    glutPostRedisplay();
}

void displayCallback() {
    HudStats stats;
    stats.activeParticles = g_app.particles.getActiveCount();
    stats.maxParticles = g_app.particles.getCapacity();
    stats.fps = g_app.measuredFps;
    stats.dt = g_app.lastFrameDt;
    stats.emitterMode = g_app.particles.getEmitterMode();
    stats.paused = g_app.paused;

    const std::string shotPath = g_app.pendingScreenshotPath;
    g_app.pendingScreenshotPath.clear();

    g_app.renderer.render(
        g_app.camera,
        g_app.world,
        g_app.particles,
        g_app.renderConfig,
        stats,
        g_app.windowWidth,
        g_app.windowHeight,
        shotPath
    );
}

void reshapeCallback(int width, int height) {
    g_app.windowWidth = std::max(1, width);
    g_app.windowHeight = std::max(1, height);
    glViewport(0, 0, g_app.windowWidth, g_app.windowHeight);
}

void timerCallback(int /*value*/) {
    const auto now = std::chrono::steady_clock::now();
    float frameDt = std::chrono::duration<float>(now - g_app.lastTickTime).count();
    g_app.lastTickTime = now;

    // Clamp frame delta to avoid spiral of death after window drag or debugger pause
    frameDt = std::clamp(frameDt, 0.0001f, 0.05f);
    g_app.lastFrameDt = frameDt;

    g_app.fpsTimer += frameDt;
    ++g_app.frameCount;
    if (g_app.fpsTimer >= 0.25f) {
        g_app.measuredFps = static_cast<float>(g_app.frameCount) / g_app.fpsTimer;
        g_app.fpsTimer = 0.0f;
        g_app.frameCount = 0;
    }

    // Allow sphere positioning even while simulation is paused
    updateSphereFromKeys(frameDt);

    if (!g_app.paused) {
        g_app.accumulator += frameDt;
        int substeps = 0;
        while (g_app.accumulator >= kFixedDt && substeps < 4) {
            g_app.particles.update(kFixedDt, g_app.world);
            g_app.accumulator -= kFixedDt;
            ++substeps;
        }
    } else {
        g_app.accumulator = 0.0f;
    }

    glutPostRedisplay();
    glutTimerFunc(kTimerIntervalMs, timerCallback, 0);
}

void keyboardDownCallback(unsigned char key, int /*x*/, int /*y*/) {
    switch (key) {
        case 'w': case 'W':
            g_app.moveNegZ = true;
            break;
        case 's': case 'S':
            g_app.movePosZ = true;
            break;
        case 'a': case 'A':
            g_app.moveNegX = true;
            break;
        case 'd': case 'D':
            g_app.movePosX = true;
            break;
        case '1':
            handleAction(MENU_EMITTER_FOUNTAIN);
            break;
        case '2':
            handleAction(MENU_EMITTER_RADIAL_BURST);
            break;
        case '3':
            handleAction(MENU_EMITTER_VORTEX);
            break;
        case 'b': case 'B':
            handleAction(MENU_TOGGLE_BLEND);
            break;
        case 'v': case 'V':
            handleAction(MENU_TOGGLE_VELOCITY_VECTORS);
            break;
        case 'l': case 'L':
            handleAction(MENU_TOGGLE_LIGHTING);
            break;
        case 'm': case 'M':
            handleAction(MENU_TOGGLE_WIREFRAME);
            break;
        case 'g': case 'G':
            handleAction(MENU_GRAVITY_DECREASE);
            break;
        case 'h': case 'H':
            handleAction(MENU_GRAVITY_INCREASE);
            break;
        case '[':
            handleAction(MENU_RESTITUTION_DECREASE);
            break;
        case ']':
            handleAction(MENU_RESTITUTION_INCREASE);
            break;
        case '+': case '=':
            handleAction(MENU_CAM_ZOOM_IN);
            break;
        case '-': case '_':
            handleAction(MENU_CAM_ZOOM_OUT);
            break;
        case 'r': case 'R':
            handleAction(MENU_RESET_SIM);
            break;
        case 'p': case 'P':
            handleAction(MENU_SAVE_SCREENSHOT);
            break;
        case ' ':
            handleAction(MENU_TOGGLE_PAUSE);
            break;
        case 27: // Escape
            handleAction(MENU_EXIT);
            break;
        default:
            break;
    }
}

void keyboardUpCallback(unsigned char key, int /*x*/, int /*y*/) {
    switch (key) {
        case 'w': case 'W':
            g_app.moveNegZ = false;
            break;
        case 's': case 'S':
            g_app.movePosZ = false;
            break;
        case 'a': case 'A':
            g_app.moveNegX = false;
            break;
        case 'd': case 'D':
            g_app.movePosX = false;
            break;
        default:
            break;
    }
}

void specialDownCallback(int key, int /*x*/, int /*y*/) {
    switch (key) {
        case GLUT_KEY_UP:
            g_app.moveNegZ = true;
            break;
        case GLUT_KEY_DOWN:
            g_app.movePosZ = true;
            break;
        case GLUT_KEY_LEFT:
            g_app.moveNegX = true;
            break;
        case GLUT_KEY_RIGHT:
            g_app.movePosX = true;
            break;
        case GLUT_KEY_F1:
            handleAction(MENU_CAM_PRESET_DEFAULT);
            break;
        case GLUT_KEY_F2:
            handleAction(MENU_CAM_PRESET_FRONT);
            break;
        case GLUT_KEY_F3:
            handleAction(MENU_CAM_PRESET_TOP);
            break;
        case GLUT_KEY_F4:
            handleAction(MENU_CAM_PRESET_LOW);
            break;
        default:
            break;
    }
}

void specialUpCallback(int key, int /*x*/, int /*y*/) {
    switch (key) {
        case GLUT_KEY_UP:
            g_app.moveNegZ = false;
            break;
        case GLUT_KEY_DOWN:
            g_app.movePosZ = false;
            break;
        case GLUT_KEY_LEFT:
            g_app.moveNegX = false;
            break;
        case GLUT_KEY_RIGHT:
            g_app.movePosX = false;
            break;
        default:
            break;
    }
}

void mouseButtonCallback(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            g_app.leftMouseDown = true;
            g_app.lastMouseX = x;
            g_app.lastMouseY = y;
        } else if (state == GLUT_UP) {
            g_app.leftMouseDown = false;
        }
    } else if (state == GLUT_DOWN && button == 3) {
        // Scroll up fallback on X11 / classic GLUT
        g_app.camera.zoom(-1.0f);
        glutPostRedisplay();
    } else if (state == GLUT_DOWN && button == 4) {
        // Scroll down fallback on X11 / classic GLUT
        g_app.camera.zoom(1.0f);
        glutPostRedisplay();
    }
}

void mouseMotionCallback(int x, int y) {
    if (!g_app.leftMouseDown) {
        return;
    }
    const int dx = x - g_app.lastMouseX;
    const int dy = y - g_app.lastMouseY;
    g_app.lastMouseX = x;
    g_app.lastMouseY = y;

    constexpr float kOrbitSensitivity = 0.35f;
    g_app.camera.orbit(-static_cast<float>(dx) * kOrbitSensitivity, static_cast<float>(dy) * kOrbitSensitivity);
    glutPostRedisplay();
}

#ifdef FREEGLUT
void mouseWheelCallback(int /*wheel*/, int direction, int /*x*/, int /*y*/) {
    g_app.camera.zoom(direction > 0 ? -1.0f : 1.0f);
    glutPostRedisplay();
}
#endif

void createContextMenu() {
    const int emitterMenu = glutCreateMenu(handleAction);
    glutAddMenuEntry("1: Fountain", MENU_EMITTER_FOUNTAIN);
    glutAddMenuEntry("2: Radial Burst / Explosion", MENU_EMITTER_RADIAL_BURST);
    glutAddMenuEntry("3: Vortex / Swirl", MENU_EMITTER_VORTEX);

    const int renderMenu = glutCreateMenu(handleAction);
    glutAddMenuEntry("Toggle Blend Mode (B)", MENU_TOGGLE_BLEND);
    glutAddMenuEntry("Toggle Velocity Vectors (V)", MENU_TOGGLE_VELOCITY_VECTORS);
    glutAddMenuEntry("Toggle Lighting (L)", MENU_TOGGLE_LIGHTING);
    glutAddMenuEntry("Toggle Wireframe / Solid (M)", MENU_TOGGLE_WIREFRAME);

    const int physicsMenu = glutCreateMenu(handleAction);
    glutAddMenuEntry("Decrease Gravity (G)", MENU_GRAVITY_DECREASE);
    glutAddMenuEntry("Increase Gravity (H)", MENU_GRAVITY_INCREASE);
    glutAddMenuEntry("Decrease Restitution ([)", MENU_RESTITUTION_DECREASE);
    glutAddMenuEntry("Increase Restitution (])", MENU_RESTITUTION_INCREASE);
    glutAddMenuEntry("Reset Sphere Position", MENU_RESET_SPHERE);

    const int cameraMenu = glutCreateMenu(handleAction);
    glutAddMenuEntry("Default 3/4 View (F1)", MENU_CAM_PRESET_DEFAULT);
    glutAddMenuEntry("Front Elevation (F2)", MENU_CAM_PRESET_FRONT);
    glutAddMenuEntry("Top-Down Overview (F3)", MENU_CAM_PRESET_TOP);
    glutAddMenuEntry("Low Angle View (F4)", MENU_CAM_PRESET_LOW);
    glutAddMenuEntry("Zoom In (+)", MENU_CAM_ZOOM_IN);
    glutAddMenuEntry("Zoom Out (-)", MENU_CAM_ZOOM_OUT);

    glutCreateMenu(handleAction);
    glutAddSubMenu("Emitter Mode", emitterMenu);
    glutAddSubMenu("Render & Debug", renderMenu);
    glutAddSubMenu("Physics Parameters", physicsMenu);
    glutAddSubMenu("Camera Presets", cameraMenu);
    glutAddMenuEntry("Pause / Resume (Space)", MENU_TOGGLE_PAUSE);
    glutAddMenuEntry("Reset Simulation (R)", MENU_RESET_SIM);
    glutAddMenuEntry("Save Screenshot (P)", MENU_SAVE_SCREENSHOT);
    glutAddMenuEntry("Exit (Esc)", MENU_EXIT);

    glutAttachMenu(GLUT_RIGHT_BUTTON);
}

} // namespace

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(kInitialWidth, kInitialHeight);
    glutCreateWindow("C++17 OpenGL 3D Particle System & Physics Sandbox");

    g_app.renderer.initGL();
    g_app.lastTickTime = std::chrono::steady_clock::now();

    glutDisplayFunc(displayCallback);
    glutReshapeFunc(reshapeCallback);
    glutKeyboardFunc(keyboardDownCallback);
    glutKeyboardUpFunc(keyboardUpCallback);
    glutSpecialFunc(specialDownCallback);
    glutSpecialUpFunc(specialUpCallback);
    glutMouseFunc(mouseButtonCallback);
    glutMotionFunc(mouseMotionCallback);
#ifdef FREEGLUT
    glutMouseWheelFunc(mouseWheelCallback);
#endif

    createContextMenu();
    glutTimerFunc(kTimerIntervalMs, timerCallback, 0);

    glutMainLoop();
    return 0;
}
