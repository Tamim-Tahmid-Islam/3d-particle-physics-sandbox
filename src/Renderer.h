#pragma once

#include "Camera.h"
#include "ParticleSystem.h"
#include "PhysicsWorld.h"

#include <cstddef>
#include <string>

#if defined(__APPLE__)
#  include <GLUT/glut.h>
#elif defined(__has_include)
#  if __has_include(<GL/freeglut.h>)
#    include <GL/freeglut.h>
#  else
#    include <GL/glut.h>
#  endif
#else
#  include <GL/glut.h>
#endif

/// Runtime toggleable OpenGL visualization and debugging options.
struct RenderConfig {
    bool additiveBlend = true;
    bool showVelocityVectors = false;
    bool lightingEnabled = true;
    bool wireframeMode = false;
    float velocityVectorScale = 0.14f;
};

/// Telemetry passed to the 2D orthographic HUD overlay.
struct HudStats {
    std::size_t activeParticles = 0;
    std::size_t maxParticles = ParticleSystem::kMaxParticles;
    float fps = 0.0f;
    float dt = 0.0f;
    EmitterMode emitterMode = EmitterMode::Fountain;
    bool paused = false;
};

/// Encapsulates all OpenGL 3D scene rendering, particle blending, debug lines, and 2D HUD.
class Renderer {
public:
    Renderer() = default;
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void initGL();
    void cleanup();

    void render(
        const Camera& camera,
        const PhysicsWorld& world,
        const ParticleSystem& particleSystem,
        const RenderConfig& config,
        const HudStats& stats,
        int viewportWidth,
        int viewportHeight,
        const std::string& screenshotPath = ""
    ) const;

private:
    void saveFramebufferBmp(const std::string& filepath, int width, int height) const;
    void createParticleTexture();
    void drawFloorAndGrid(const PhysicsWorld& world, bool wireframe) const;
    void drawBoundingBox(const PhysicsWorld& world) const;
    void drawEmitterMarker(const Vec3& origin, EmitterMode mode) const;
    void drawPhongSphere(const Vec3& center, float radius, int slices, int stacks, bool wireframe) const;
    void drawParticles(const Camera& camera, const ParticleSystem& particleSystem, bool additiveBlend) const;
    void drawVelocityVectors(const ParticleSystem& particleSystem, float scale) const;
    void drawHudOverlay(
        const PhysicsWorld& world,
        const RenderConfig& config,
        const HudStats& stats,
        int width,
        int height
    ) const;
    void drawBitmapText(float x, float y, const std::string& text, void* font) const;

    GLuint m_particleTexture = 0;
};
