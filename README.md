# 3D Particle System & Physics Sandbox (C++17 / OpenGL / FreeGLUT)

An interactive 3D real-time particle simulation and physics sandbox built in **C++17**, **OpenGL**, and **FreeGLUT** for an undergraduate Computer Graphics course project.

## Features
- **Zero-Allocation Object Pool:** Pre-allocated pool supporting up to **15,000 active particles** with Semi-Implicit Euler integration.
- **Runtime-Switchable Emitter Modes:**
  1. **Fountain:** Continuous upward conical spray with a warm-to-cool color gradient over particle lifetime.
  2. **Radial Burst / Explosion:** Periodic spherical impulse bursts from the upper center emitter.
  3. **Vortex / Swirl:** Tangential force field with radial confinement and thermal lift swirling particles upward.
- **Collision Detection & Response:**
  - 6-plane bounding box (`[-5, 5]` on X/Z, `[0, 8]` on Y) using elastic reflection $v' = v - (1 + e)(v \cdot n)n$, tangential friction, and floor settling clamping.
  - Interactive movable central sphere with analytical Phong normals (`GL_LIGHT0`).
- **Rendering & Debugging Modes:**
  - Additive Blending (`GL_SRC_ALPHA, GL_ONE`) vs. Standard Alpha Blending (`GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA`)
  - Instantaneous Velocity Vector visualization (`GL_LINES`)
  - Lighting (`GL_LIGHT0`) and Wireframe / Solid geometry toggles
  - 2D Orthographic HUD (`glutBitmapCharacter`) and full GLUT Right-Click Context Menu

## Project Structure
- `src/Vec3.h` — Lightweight 3D vector math utilities
- `src/Particle.h` — `Particle` struct and `EmitterMode` enum
- `src/ParticleSystem.h/.cpp` — Fixed-capacity pool, emitters, and Semi-Implicit Euler integrator
- `src/PhysicsWorld.h/.cpp` — Bounding box, gravity, drag, restitution, friction, and sphere obstacle
- `src/Camera.h/.cpp` — Spherical orbit camera with zoom and view presets
- `src/Renderer.h/.cpp` — OpenGL scene, billboard particles, velocity vectors, BMP capture, and 2D HUD
- `src/main.cpp` — GLUT initialization, fixed-timestep `glutTimerFunc` loop, input callbacks, and context menu

## Build & Run

### Linux (`g++` + FreeGLUT)
```bash
make
./particle_sandbox
```

### Windows (MinGW / MSYS2 UCRT64 + FreeGLUT)
```powershell
$env:PATH = "C:\msys64\ucrt64\bin;" + $env:PATH
make
.\particle_sandbox.exe
```

## Controls
| Input | Action |
|---|---|
| `Left Mouse Drag` | Orbit camera |
| `Scroll Wheel` / `+` `-` | Zoom camera in / out |
| `F1` – `F4` | Camera presets (3/4, Front, Top-Down, Low Angle) |
| `W / A / S / D` or Arrow Keys | Move central collision sphere along X/Z |
| `1 / 2 / 3` | Switch emitter (Fountain / Radial Burst / Vortex) |
| `B` | Toggle Additive vs. Standard Alpha blending |
| `V` | Toggle Velocity Vector debug lines |
| `L` | Toggle OpenGL lighting (`GL_LIGHT0`) |
| `M` | Toggle Wireframe / Solid geometry |
| `G / H` | Decrease / Increase gravity |
| `[ / ]` | Decrease / Increase restitution |
| `Space` | Pause / Resume simulation |
| `R` | Reset simulation and particle pool |
| `P` | Save BMP framebuffer screenshot |
| `Right Mouse Click` | Open GLUT context menu |
