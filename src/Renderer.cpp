#include "Renderer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <vector>

namespace {
constexpr float kPi = 3.14159265358979323846f;

const char* emitterModeLabel(EmitterMode mode) {
    switch (mode) {
        case EmitterMode::Fountain:
            return "Fountain";
        case EmitterMode::RadialBurst:
            return "Radial Burst";
        case EmitterMode::Vortex:
            return "Vortex / Swirl";
    }
    return "Unknown";
}
} // namespace

Renderer::~Renderer() {
    cleanup();
}

void Renderer::initGL() {
    glClearColor(0.055f, 0.068f, 0.098f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);

    // Configure GL_LIGHT0 for Phong-like diffuse & specular shading
    const GLfloat ambient[] = {0.18f, 0.20f, 0.25f, 1.0f};
    const GLfloat diffuse[] = {0.95f, 0.94f, 0.90f, 1.0f};
    const GLfloat specular[] = {1.00f, 1.00f, 1.00f, 1.0f};
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specular);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHTING);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    createParticleTexture();
}

void Renderer::cleanup() {
    if (m_particleTexture != 0) {
        glDeleteTextures(1, &m_particleTexture);
        m_particleTexture = 0;
    }
}

void Renderer::createParticleTexture() {
    if (m_particleTexture != 0) {
        return;
    }

    constexpr int kTexSize = 32;
    std::array<unsigned char, kTexSize * kTexSize * 4> pixels{};

    for (int y = 0; y < kTexSize; ++y) {
        for (int x = 0; x < kTexSize; ++x) {
            const float u = (static_cast<float>(x) + 0.5f) / static_cast<float>(kTexSize) * 2.0f - 1.0f;
            const float v = (static_cast<float>(y) + 0.5f) / static_cast<float>(kTexSize) * 2.0f - 1.0f;
            const float r2 = u * u + v * v;
            const float falloff = std::max(0.0f, 1.0f - r2);
            const float intensity = falloff * falloff;

            const std::size_t idx = static_cast<std::size_t>((y * kTexSize + x) * 4);
            pixels[idx + 0] = 255;
            pixels[idx + 1] = 255;
            pixels[idx + 2] = 255;
            pixels[idx + 3] = static_cast<unsigned char>(std::clamp(intensity * 255.0f, 0.0f, 255.0f));
        }
    }

    glGenTextures(1, &m_particleTexture);
    glBindTexture(GL_TEXTURE_2D, m_particleTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, kTexSize, kTexSize, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    glBindTexture(GL_TEXTURE_2D, 0);
}

void Renderer::render(
    const Camera& camera,
    const PhysicsWorld& world,
    const ParticleSystem& particleSystem,
    const RenderConfig& config,
    const HudStats& stats,
    int viewportWidth,
    int viewportHeight,
    const std::string& screenshotPath
) const {
    const int safeHeight = std::max(1, viewportHeight);
    const double aspect = static_cast<double>(viewportWidth) / static_cast<double>(safeHeight);

    glViewport(0, 0, viewportWidth, safeHeight);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // 1. Setup 3D perspective projection
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, aspect, 0.1, 120.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    const Vec3 eye = camera.getPosition();
    const Vec3 target = camera.getTarget();
    const Vec3 up = camera.getUp();
    gluLookAt(eye.x, eye.y, eye.z, target.x, target.y, target.z, up.x, up.y, up.z);

    // Position light in world coordinates after camera transform
    const GLfloat lightPos[] = {5.5f, 10.5f, 6.5f, 1.0f};
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

    if (config.lightingEnabled) {
        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT0);
    } else {
        glDisable(GL_LIGHTING);
        glDisable(GL_LIGHT0);
    }

    glPolygonMode(GL_FRONT_AND_BACK, config.wireframeMode ? GL_LINE : GL_FILL);

    // 2. Render 3D scene geometry
    drawFloorAndGrid(world, config.wireframeMode);
    drawBoundingBox(world);
    drawEmitterMarker(particleSystem.getEmitterOrigin(), particleSystem.getEmitterMode());
    drawPhongSphere(world.getSphereCenter(), world.getSphereRadius(), 32, 24, config.wireframeMode);

    // Reset polygon mode to fill before rendering billboard particles and HUD
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    // 3. Render particles and optional velocity debug lines
    drawParticles(camera, particleSystem, config.additiveBlend);

    if (config.showVelocityVectors) {
        drawVelocityVectors(particleSystem, config.velocityVectorScale);
    }

    // 4. Render 2D orthographic HUD overlay cleanly
    drawHudOverlay(world, config, stats, viewportWidth, safeHeight);

    if (!screenshotPath.empty()) {
        saveFramebufferBmp(screenshotPath, viewportWidth, safeHeight);
    }

    glutSwapBuffers();
}

void Renderer::saveFramebufferBmp(const std::string& filepath, int width, int height) const {
    if (width <= 0 || height <= 0) {
        return;
    }

    const std::size_t rowStride = (static_cast<std::size_t>(width) * 3u + 3u) & ~std::size_t(3u);
    const std::size_t imageBytes = rowStride * static_cast<std::size_t>(height);
    std::vector<unsigned char> rgbPixels(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 3u);
    std::vector<unsigned char> bmpPixels(imageBytes, 0);

    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, rgbPixels.data());

    // Convert RGB to bottom-up BGR with 4-byte padded BMP rows
    for (int y = 0; y < height; ++y) {
        const std::size_t srcRow = static_cast<std::size_t>(y) * static_cast<std::size_t>(width) * 3u;
        const std::size_t dstRow = static_cast<std::size_t>(y) * rowStride;
        for (int x = 0; x < width; ++x) {
            const std::size_t s = srcRow + static_cast<std::size_t>(x) * 3u;
            const std::size_t d = dstRow + static_cast<std::size_t>(x) * 3u;
            bmpPixels[d + 0] = rgbPixels[s + 2]; // B
            bmpPixels[d + 1] = rgbPixels[s + 1]; // G
            bmpPixels[d + 2] = rgbPixels[s + 0]; // R
        }
    }

    const std::uint32_t fileSize = 54u + static_cast<std::uint32_t>(imageBytes);
    std::array<unsigned char, 54> header{};
    header[0] = 'B';
    header[1] = 'M';
    header[2] = static_cast<unsigned char>(fileSize & 0xFFu);
    header[3] = static_cast<unsigned char>((fileSize >> 8) & 0xFFu);
    header[4] = static_cast<unsigned char>((fileSize >> 16) & 0xFFu);
    header[5] = static_cast<unsigned char>((fileSize >> 24) & 0xFFu);
    header[10] = 54;
    header[14] = 40;
    header[18] = static_cast<unsigned char>(width & 0xFF);
    header[19] = static_cast<unsigned char>((width >> 8) & 0xFF);
    header[20] = static_cast<unsigned char>((width >> 16) & 0xFF);
    header[21] = static_cast<unsigned char>((width >> 24) & 0xFF);
    header[22] = static_cast<unsigned char>(height & 0xFF);
    header[23] = static_cast<unsigned char>((height >> 8) & 0xFF);
    header[24] = static_cast<unsigned char>((height >> 16) & 0xFF);
    header[25] = static_cast<unsigned char>((height >> 24) & 0xFF);
    header[26] = 1;
    header[28] = 24;

    std::ofstream out(filepath, std::ios::binary);
    if (out.is_open()) {
        out.write(reinterpret_cast<const char*>(header.data()), static_cast<std::streamsize>(header.size()));
        out.write(reinterpret_cast<const char*>(bmpPixels.data()), static_cast<std::streamsize>(bmpPixels.size()));
    }
}

void Renderer::drawFloorAndGrid(const PhysicsWorld& world, bool wireframe) const {
    const Vec3& minB = world.getMinBounds();
    const Vec3& maxB = world.getMaxBounds();

    // Subtle shaded floor quad slightly below y = 0 to prevent z-fighting with grid lines
    if (!wireframe) {
        glPushMatrix();
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(1.0f, 1.0f);
        glColor4f(0.11f, 0.13f, 0.18f, 1.0f);
        glBegin(GL_QUADS);
        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(minB.x, minB.y, minB.z);
        glVertex3f(minB.x, minB.y, maxB.z);
        glVertex3f(maxB.x, minB.y, maxB.z);
        glVertex3f(maxB.x, minB.y, minB.z);
        glEnd();
        glDisable(GL_POLYGON_OFFSET_FILL);
        glPopMatrix();
    }

    // Crisp unlit grid lines on floor plane
    const GLboolean wasLighting = glIsEnabled(GL_LIGHTING);
    glDisable(GL_LIGHTING);
    glLineWidth(1.0f);

    glBegin(GL_LINES);
    for (int i = -5; i <= 5; ++i) {
        const float coord = static_cast<float>(i);
        if (i == 0) {
            glColor4f(0.35f, 0.42f, 0.56f, 0.90f);
        } else {
            glColor4f(0.22f, 0.27f, 0.36f, 0.65f);
        }
        // Line parallel to Z
        glVertex3f(coord, minB.y + 0.002f, minB.z);
        glVertex3f(coord, minB.y + 0.002f, maxB.z);
        // Line parallel to X
        glVertex3f(minB.x, minB.y + 0.002f, coord);
        glVertex3f(maxB.x, minB.y + 0.002f, coord);
    }
    glEnd();

    if (wasLighting) {
        glEnable(GL_LIGHTING);
    }
}

void Renderer::drawBoundingBox(const PhysicsWorld& world) const {
    const Vec3& mn = world.getMinBounds();
    const Vec3& mx = world.getMaxBounds();

    const GLboolean wasLighting = glIsEnabled(GL_LIGHTING);
    glDisable(GL_LIGHTING);
    glLineWidth(1.5f);
    glColor4f(0.40f, 0.55f, 0.78f, 0.70f);

    glBegin(GL_LINES);
    // Bottom rectangle
    glVertex3f(mn.x, mn.y, mn.z); glVertex3f(mx.x, mn.y, mn.z);
    glVertex3f(mx.x, mn.y, mn.z); glVertex3f(mx.x, mn.y, mx.z);
    glVertex3f(mx.x, mn.y, mx.z); glVertex3f(mn.x, mn.y, mx.z);
    glVertex3f(mn.x, mn.y, mx.z); glVertex3f(mn.x, mn.y, mn.z);

    // Top rectangle
    glVertex3f(mn.x, mx.y, mn.z); glVertex3f(mx.x, mx.y, mn.z);
    glVertex3f(mx.x, mx.y, mn.z); glVertex3f(mx.x, mx.y, mx.z);
    glVertex3f(mx.x, mx.y, mx.z); glVertex3f(mn.x, mx.y, mx.z);
    glVertex3f(mn.x, mx.y, mx.z); glVertex3f(mn.x, mx.y, mn.z);

    // Vertical pillars
    glVertex3f(mn.x, mn.y, mn.z); glVertex3f(mn.x, mx.y, mn.z);
    glVertex3f(mx.x, mn.y, mn.z); glVertex3f(mx.x, mx.y, mn.z);
    glVertex3f(mx.x, mn.y, mx.z); glVertex3f(mx.x, mx.y, mx.z);
    glVertex3f(mn.x, mn.y, mx.z); glVertex3f(mn.x, mx.y, mx.z);
    glEnd();

    glLineWidth(1.0f);
    if (wasLighting) {
        glEnable(GL_LIGHTING);
    }
}

void Renderer::drawEmitterMarker(const Vec3& origin, EmitterMode mode) const {
    const GLboolean wasLighting = glIsEnabled(GL_LIGHTING);
    glDisable(GL_LIGHTING);

    glPushMatrix();
    glTranslatef(origin.x, origin.y, origin.z);

    switch (mode) {
        case EmitterMode::Fountain:
            glColor4f(1.0f, 0.72f, 0.25f, 0.90f);
            break;
        case EmitterMode::RadialBurst:
            glColor4f(1.0f, 0.35f, 0.25f, 0.90f);
            break;
        case EmitterMode::Vortex:
            glColor4f(0.25f, 0.95f, 0.85f, 0.90f);
            break;
    }

    glutWireSphere(0.18, 12, 10);
    glPopMatrix();

    if (wasLighting) {
        glEnable(GL_LIGHTING);
    }
}

void Renderer::drawPhongSphere(const Vec3& center, float radius, int slices, int stacks, bool wireframe) const {
    glPushMatrix();
    glTranslatef(center.x, center.y, center.z);

    const GLfloat matSpecular[] = {0.95f, 0.95f, 1.00f, 1.0f};
    const GLfloat matShininess[] = {64.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, matSpecular);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, matShininess);

    if (wireframe) {
        glColor4f(0.38f, 0.78f, 0.96f, 1.0f);
    } else {
        glColor4f(0.24f, 0.56f, 0.82f, 1.0f);
    }

    // Custom UV-sphere tessellation with analytical unit normals for Phong shading
    for (int stack = 0; stack < stacks; ++stack) {
        const float phi0 = kPi * (static_cast<float>(stack) / static_cast<float>(stacks) - 0.5f);
        const float phi1 = kPi * (static_cast<float>(stack + 1) / static_cast<float>(stacks) - 0.5f);

        const float y0 = std::sin(phi0);
        const float r0 = std::cos(phi0);
        const float y1 = std::sin(phi1);
        const float r1 = std::cos(phi1);

        glBegin(GL_TRIANGLE_STRIP);
        for (int slice = 0; slice <= slices; ++slice) {
            const float theta = 2.0f * kPi * static_cast<float>(slice) / static_cast<float>(slices);
            const float cosT = std::cos(theta);
            const float sinT = std::sin(theta);

            const float nx1 = r1 * cosT;
            const float ny1 = y1;
            const float nz1 = r1 * sinT;
            glNormal3f(nx1, ny1, nz1);
            glVertex3f(nx1 * radius, ny1 * radius, nz1 * radius);

            const float nx0 = r0 * cosT;
            const float ny0 = y0;
            const float nz0 = r0 * sinT;
            glNormal3f(nx0, ny0, nz0);
            glVertex3f(nx0 * radius, ny0 * radius, nz0 * radius);
        }
        glEnd();
    }

    // Reset material specular so subsequent unlit/other primitives stay clean
    const GLfloat noSpecular[] = {0.0f, 0.0f, 0.0f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, noSpecular);

    glPopMatrix();
}

void Renderer::drawParticles(const Camera& camera, const ParticleSystem& particleSystem, bool additiveBlend) const {
    const GLboolean wasLighting = glIsEnabled(GL_LIGHTING);
    glDisable(GL_LIGHTING);

    glEnable(GL_BLEND);
    if (additiveBlend) {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glDepthMask(GL_FALSE);
    } else {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
    }

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, m_particleTexture);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    Vec3 camRight, camUp, camForward;
    camera.getBasis(camRight, camUp, camForward);

    glBegin(GL_QUADS);
    for (const Particle& p : particleSystem.getParticles()) {
        if (!p.active) {
            continue;
        }

        const float halfSize = p.size * 0.5f;
        const Vec3 rx = camRight * halfSize;
        const Vec3 ry = camUp * halfSize;

        const Vec3 v0 = p.position - rx - ry;
        const Vec3 v1 = p.position + rx - ry;
        const Vec3 v2 = p.position + rx + ry;
        const Vec3 v3 = p.position - rx + ry;

        glColor4f(p.color.x, p.color.y, p.color.z, p.alpha);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(v0.x, v0.y, v0.z);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(v1.x, v1.y, v1.z);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(v2.x, v2.y, v2.z);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(v3.x, v3.y, v3.z);
    }
    glEnd();

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
    glDepthMask(GL_TRUE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    if (wasLighting) {
        glEnable(GL_LIGHTING);
    }
}

void Renderer::drawVelocityVectors(const ParticleSystem& particleSystem, float scale) const {
    const GLboolean wasLighting = glIsEnabled(GL_LIGHTING);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glLineWidth(1.0f);

    glBegin(GL_LINES);
    for (const Particle& p : particleSystem.getParticles()) {
        if (!p.active) {
            continue;
        }
        const Vec3 tip = p.position + p.velocity * scale;
        glColor4f(0.25f, 0.95f, 0.45f, 0.75f);
        glVertex3f(p.position.x, p.position.y, p.position.z);
        glColor4f(1.0f, 1.0f, 0.55f, 0.90f);
        glVertex3f(tip.x, tip.y, tip.z);
    }
    glEnd();

    if (wasLighting) {
        glEnable(GL_LIGHTING);
    }
}

void Renderer::drawHudOverlay(
    const PhysicsWorld& world,
    const RenderConfig& config,
    const HudStats& stats,
    int width,
    int height
) const {
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0.0, static_cast<double>(width), 0.0, static_cast<double>(height));

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    // Semi-transparent top-left HUD backdrop
    const float panelX = 12.0f;
    const float panelTop = static_cast<float>(height) - 12.0f;
    const float panelW = 380.0f;
    const float panelH = 204.0f;

    glColor4f(0.04f, 0.05f, 0.09f, 0.72f);
    glBegin(GL_QUADS);
    glVertex2f(panelX, panelTop - panelH);
    glVertex2f(panelX + panelW, panelTop - panelH);
    glVertex2f(panelX + panelW, panelTop);
    glVertex2f(panelX, panelTop);
    glEnd();

    glColor4f(0.38f, 0.56f, 0.82f, 0.55f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(panelX, panelTop - panelH);
    glVertex2f(panelX + panelW, panelTop - panelH);
    glVertex2f(panelX + panelW, panelTop);
    glVertex2f(panelX, panelTop);
    glEnd();

    char lineBuf[128];
    float cursorY = panelTop - 22.0f;
    const float textX = panelX + 12.0f;
    const float lineStep = 18.0f;

    glColor3f(0.55f, 0.85f, 1.0f);
    drawBitmapText(textX, cursorY, "3D PARTICLE PHYSICS SANDBOX", GLUT_BITMAP_9_BY_15);
    cursorY -= lineStep + 4.0f;

    glColor3f(0.92f, 0.94f, 0.97f);
    std::snprintf(lineBuf, sizeof(lineBuf), "Particles   : %zu / %zu", stats.activeParticles, stats.maxParticles);
    drawBitmapText(textX, cursorY, lineBuf, GLUT_BITMAP_8_BY_13);
    cursorY -= lineStep;

    std::snprintf(lineBuf, sizeof(lineBuf), "FPS / dt    : %.1f FPS  (%.4f s)", stats.fps, stats.dt);
    drawBitmapText(textX, cursorY, lineBuf, GLUT_BITMAP_8_BY_13);
    cursorY -= lineStep;

    std::snprintf(lineBuf, sizeof(lineBuf), "Emitter     : %s", emitterModeLabel(stats.emitterMode));
    drawBitmapText(textX, cursorY, lineBuf, GLUT_BITMAP_8_BY_13);
    cursorY -= lineStep;

    std::snprintf(lineBuf, sizeof(lineBuf), "Blend Mode  : %s", config.additiveBlend ? "Additive" : "Standard Alpha");
    drawBitmapText(textX, cursorY, lineBuf, GLUT_BITMAP_8_BY_13);
    cursorY -= lineStep;

    std::snprintf(lineBuf, sizeof(lineBuf), "Gravity     : %.2f m/s^2", world.getGravityY());
    drawBitmapText(textX, cursorY, lineBuf, GLUT_BITMAP_8_BY_13);
    cursorY -= lineStep;

    std::snprintf(lineBuf, sizeof(lineBuf), "Restitution : %.2f", world.getRestitution());
    drawBitmapText(textX, cursorY, lineBuf, GLUT_BITMAP_8_BY_13);
    cursorY -= lineStep;

    std::snprintf(
        lineBuf,
        sizeof(lineBuf),
        "Debug       : Vec[%s] Light[%s] Wire[%s]",
        config.showVelocityVectors ? "ON" : "OFF",
        config.lightingEnabled ? "ON" : "OFF",
        config.wireframeMode ? "ON" : "OFF"
    );
    glColor3f(0.75f, 0.82f, 0.92f);
    drawBitmapText(textX, cursorY, lineBuf, GLUT_BITMAP_8_BY_13);

    if (stats.paused) {
        cursorY -= lineStep + 2.0f;
        glColor3f(1.0f, 0.80f, 0.30f);
        drawBitmapText(textX, cursorY, "[PAUSED] Press Space to resume", GLUT_BITMAP_8_BY_13);
    }

    // Bottom-left quick controls strip
    glColor4f(0.72f, 0.78f, 0.88f, 0.85f);
    drawBitmapText(
        14.0f,
        14.0f,
        "LMB:Orbit | Scroll/+/-:Zoom | WASD/Arrows:Move Sphere | 1/2/3:Emitter | B:Blend | V:Vel | L:Light | M:Wire | G/H:Grav | R:Reset | RMB:Menu",
        GLUT_BITMAP_8_BY_13
    );

    glPopMatrix(); // ModelView
    glMatrixMode(GL_PROJECTION);
    glPopMatrix(); // Projection
    glMatrixMode(GL_MODELVIEW);

    glEnable(GL_DEPTH_TEST);
}

void Renderer::drawBitmapText(float x, float y, const std::string& text, void* font) const {
    glRasterPos2f(x, y);
    for (unsigned char c : text) {
        glutBitmapCharacter(font, c);
    }
}
