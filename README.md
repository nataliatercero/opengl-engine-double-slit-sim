# OpenGL Engine — Double-Slit Simulation

A small C++ / OpenGL rendering engine built from scratch for the Computer Graphics course at UTAD, featuring a custom math library (no GLM used at runtime), a Phong lighting pipeline, an AABB/sphere collision system with a bounding-volume tree, and a real-time physical simulation of the **double-slit experiment** (wave diffraction and interference via the Huygens-Fresnel principle).

## Custom math library (`libMath.h`)

All vector, matrix and quaternion math is hand-written — GLM is only vendored as a fallback dependency, it is not what the engine's transform pipeline runs on.

- **`vector4float`**: a homogeneous 4-component vector (`x,y,z,w`), unioned with an `r,g,b,a` view and a raw `float v[4]` array, so the same memory can be read as a position, a direction or a color depending on context.
- **Vector operations**: `normalize` (guards against normalizing a point instead of a vector, via `w`), `+`/`-` operators that track whether the result is a point or a vector by combining the operands' `w`, `dot_product`, `cross_product`, and scalar multiplication.
- **`matrix4x4float`**: a 4x4 matrix stored as rows of `vector4float`, so it can be indexed as `.rows[i]`, `.matrix[i][j]` or a flat `.elements[16]`.
- **Matrix builders**: `make_identityf`, `make_traslate`, `make_scale`, `make_rotateX/Y/Z` and a combined `make_rotate(x,y,z)` (Z · Y · X order), plus matrix `+`, `-`, `*` (matrix-matrix and matrix-vector) and `make_transposed`.
- **`make_inverse`**: a full 4x4 Gauss-Jordan inversion with partial pivoting (picks the largest-magnitude pivot per column), and validates the result against the identity matrix within an epsilon before returning it — falls back to identity if the matrix turns out to be singular.
- **Quaternions (`quaternion4d`)**: `make_quaternion(x,y,z,angle)` builds a normalized axis-angle quaternion, and `make_rotate(quaternion4d)` converts it into a 4x4 rotation matrix.
- Helpers: `clamp_float`, and `PI`/`TO_RAD`/`TO_ANGLE` conversion constants.

## Camera (`Camera.h/.cpp`)

- Free-fly camera driven by mouse look (yaw/pitch, clamped to ±89° on pitch) and arrow keys for movement, built entirely on the custom vector/matrix math above.
- `computeViewMatrix()` builds the view matrix manually from the camera's right/up/forward basis (Gram-Schmidt-style: `right = forward × up`, `upCamera = right × forward`) rather than calling a library lookAt.
- `computeProjectionMatrix()` builds a perspective projection matrix directly from `fovy`, `aspectRatio`, `zNear`/`zFar`.
- The camera owns its own `Sphere` collider (a 0.25³ particle at its position); `moveCamera()` saves the previous position, applies input, and rolls back the movement if the new position collides with any scene object — simple collide-and-slide-to-stop.
- `getPhaseShift()` derives initial yaw/pitch from a look direction, used to initialize `rot` consistently with an arbitrary starting `lookAt`.

## Collision system (`Colliders.h/.cpp`)

- Two collider primitives sharing a `Collider` interface: `Sphere` (center + radius) and `BoxCollider` (AABB, `minCorner`/`maxCorner`).
- Colliders are built from `particle3D` samples (position + half-size) and track running min/max bounds as particles are added.
- **`ColliderTree<TypeCollider>`**: a generic bounding-volume hierarchy. `subdivide()` recursively splits particles along the box's dominant axis (whichever of x/y/z has the largest extent) into two children, stopping when a node can't be split further. `collisionTest()` walks two trees in parallel and only recurses into children when the parent volumes actually overlap, pruning most of the tree on a typical query.
- **`rayIntersectsBox`**: a slab-method ray/AABB intersection test (used both by the wave simulation's occlusion checks and available as a general raycast primitive), parameterized by `tMin`/`tMax` to avoid self-intersection at the ray origin.
- `Object3D` and `Camera` each own a `Collider*`, and `Render::getCollisions()` exposes broad-phase queries filtered by object type.

## Shaders and materials (`Shader.h/.cpp`, `Material.h`, `data/shader.vertex`, `data/shader.fragment`)

- `ShaderProgram` compiles a single vertex or fragment stage from a source file and checks compile status; `Shader` links a full program, introspects its active attributes/uniforms into a `varList` map, and exposes typed setters (`setMatrix`, `setLight`, `setMaterial`, `setCamera`, `setAttributeData`).
- The fragment shader implements a **Phong lighting model** entirely by hand: ambient (`Ia·ka`), diffuse (`Id·kd·max(dot(L,N),0)`) and specular (`Is·ks·pow(max(dot(R,V),0), shiny)`) terms are summed and modulate either the material's flat color or a sampled texture, then combined with per-vertex color and alpha.
- `Material` holds the `ka`/`kd`/`ks`/`shiny`/`alpha` Phong coefficients, a flat color, and an optional `Texture*`.

## Textures (`Texture.h/.cpp`)

- `Texture` can be constructed as a flat-colored placeholder (`w × h` filled with a `pixel_t`) or loaded from disk via `stb_image`, and uploads itself to an OpenGL texture object with `updateTexture()`.
- Used both for regular surface textures and, critically, as the live output buffer of the wave simulation (see below): the simulation writes computed intensities into a `Texture`'s raw pixel buffer every frame it recomputes.

## Lights (`Luz.h/.cpp`)

- A single scene light (`Luz`) with position, color, and independent ambient/diffuse/specular intensities (`Ia`, `Id`, `Is`), toggled on/off via `activa` and uploaded to the shader each frame through `Shader::setLight`.

## Object system (`Object3D.h/.cpp`, `SceneSetup.h/.cpp`)

- `Object3D` bundles a transform (position/rotation/scale → `modelMatrix`, rebuilt through the custom matrix builders), a mesh (`vertexList`/`idList` loaded from custom `.frs` files), a `Shader*`, a `Material*`, and an optional `Collider*`.
- `computeNormals()` derives per-vertex normals from the loaded geometry; `buildSphereCollider()` wraps the mesh in a bounding sphere.
- `SceneSetup` provides scene-building helpers: `createCubeObject()` for solid-colored blocks (used as the double-slit barrier pieces) and `projectTextureCoordsXY()` for planar UV projection (used on the projection screen).

## Double-slit wave simulation (`WaveSimulation.h/.cpp`, `DebugDraw.h/.cpp`)

The centerpiece of the project: a real-time simulation of **wave diffraction and interference through a double slit**, computed in 3D (not the far-field/Fraunhofer approximation) and rendered as a live intensity texture.

- **Physical model**: each aperture is sampled into many point sources (`Aperture`, with `samplesX × samplesY` samples). Each `WaveSample` carries an amplitude, phase and traveled optical path. For every screen pixel, `accumulateSamples()` sums the complex field contributed by every live sample — `E = A·e^(iφ)` — and the final pixel intensity is `I = |ΣE|² = (ΣA·cosφ)² + (ΣA·sinφ)²`: the actual Huygens-Fresnel superposition, not a precomputed interference-pattern formula.
- **Barrier-aware occlusion**: `configureDoubleSlitFromBlocks()` derives the two slit apertures directly from the world-space bounds of three barrier objects (left block, center block, right block) rather than hardcoded slit coordinates, so moving the barrier objects in the scene reconfigures the slits. `isPathBlocked()` raycasts every sample's path against registered opaque `BoxCollider`s (via `rayIntersectsBox`) so samples occluded by scene geometry don't contribute to the pattern.
- **Live tunable parameters**, all editable at runtime and recomputed on change (`needsRecompute`): wavelength (`Q`/`A`), exposure (`E`/`D`), display gamma (`R`/`F`), and samples per slit (`T`/`G`).
- **Output**: `writeTextureFromCells()` converts the accumulated per-cell intensities into a `Texture`, normalized and gamma-corrected, which is rendered directly onto the projection screen object in the scene.
- **Debug visualization**: `buildDebugRays()` keeps a decimated subset of sample paths (`debugRayStep`) and `drawDebugRays()` renders them as `GL_LINES` — green for rays that reached the screen, red for rays blocked by an obstacle — toggled with `V`.
- An alternative sampling mode, `configureBarrierPlaneSampling()`, scans the whole barrier plane instead of two fixed apertures, useful for visualizing occlusion/shadowing independently of the slit configuration.

## Controls

| Input | Action |
|---|---|
| Mouse | Look around |
| Arrow keys | Move camera (forward/back/strafe), collides with scene geometry |
| `Q` / `A` | Increase / decrease wavelength |
| `E` / `D` | Increase / decrease exposure |
| `R` / `F` | Increase / decrease display gamma |
| `T` / `G` | Increase / decrease samples per slit |
| `V` | Toggle debug ray visualization |
| `Esc` | Exit |

## Project structure

```
ProgGrafica_2024_plantilla/
├── ProgGrafica_2024.sln          # Visual Studio solution
├── ProgGrafica_2024/              # Engine source
│   ├── libMath.h                  # Custom vector/matrix/quaternion math
│   ├── Camera.h/.cpp
│   ├── Object3D.h/.cpp
│   ├── Material.h
│   ├── Luz.h/.cpp
│   ├── Texture.h/.cpp
│   ├── Shader.h/.cpp
│   ├── Colliders.h/.cpp
│   ├── WaveSimulation.h/.cpp      # Double-slit simulation
│   ├── DebugDraw.h/.cpp
│   ├── SceneSetup.h/.cpp
│   ├── Render.h/.cpp
│   ├── EventManager.h/.cpp
│   ├── data/                      # Shaders, textures, .frs models
│   └── MainPRGR_2024.cpp
└── externalLibs/                  # Third-party deps (not tracked, see below)
    ├── glad/
    ├── glfw/
    └── glm/
```

## Dependencies

Third-party libraries are **not tracked in this repository** (see `.gitignore`) — the engine's own transform pipeline is hand-written (`libMath.h`); these are only used for the GL context/loader and as a fallback math dependency. Before building, download each one and place it under `ProgGrafica_2024_plantilla/externalLibs/<name>/`, matching the `inc/` (and `lib/` where applicable) layout the Visual Studio project expects:

- [GLAD](https://glad.dav1d.de/) — OpenGL loader
- [GLFW](https://www.glfw.org/download.html) — windowing and OpenGL context
- [GLM](https://github.com/g-truc/glm) — header-only, kept as a vendored fallback

## Building

1. Open `ProgGrafica_2024_plantilla/ProgGrafica_2024.sln` in Visual Studio.
2. Make sure `externalLibs/` contains the three libraries above.
3. Build and run (Debug or Release, x64).
