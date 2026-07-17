# Simulación de doble rendija — Documentación técnica completa

## Índice

1. [Física: qué se está simulando](#1-física-qué-se-está-simulando)
2. [Archivos implicados](#2-archivos-implicados)
3. [Estructuras de datos](#3-estructuras-de-datos)
4. [Flujo completo de inicialización](#4-flujo-completo-de-inicialización)
5. [configureDoubleSlitFromBlocks — cómo se calculan las rendijas](#5-configuredoubleslitfromblocks--cómo-se-calculan-las-rendijas)
6. [recompute() — el pipeline de cálculo](#6-recompute--el-pipeline-de-cálculo)
7. [generateSamples() — creación de muestras](#7-generatesamples--creación-de-muestras)
8. [accumulateSamples() — la integral de Huygens-Fresnel](#8-accumulatesamples--la-integral-de-huygens-fresnel)
9. [writeTextureFromCells() — intensidad a textura GL](#9-writetexturefromcells--intensidad-a-textura-gl)
10. [buildDebugRays() — rayos de visualización](#10-builddebugRays--rayos-de-visualización)
11. [isPathBlocked() y rayIntersectsBox() — el raycast](#11-ispathblocked-y-rayintersectsbox--el-raycast)
12. [BoxCollider::updateCollider() — AABB en espacio mundo](#12-boxcolliderupdatecollider--aabb-en-espacio-mundo)
13. [Bucle principal y controles](#13-bucle-principal-y-controles)
14. [drawDebugRays() — renderizado GL_LINES](#14-drawdebugRays--renderizado-gl_lines)
15. [Modos de muestreo alternativos](#15-modos-de-muestreo-alternativos)
16. [Parámetros y sus efectos](#16-parámetros-y-sus-efectos)

---

## 1. Física: qué se está simulando

La **difracción e interferencia de onda** en una doble rendija se modela con el **principio de Huygens-Fresnel**: cada punto de una apertura actúa como fuente secundaria de ondas esféricas. La amplitud total en un punto de la pantalla es la superposición de todas esas ondas secundarias.

Para una onda monocromática de longitud de onda λ, el campo complejo que llega a la pantalla desde una sola fuente secundaria en posición **r_j** con amplitud A_j es:

```
E_j = A_j · e^(i·φ_j)
```

donde la fase total es:

```
φ_j = k · (d_fuente→apertura + d_apertura→pantalla)
k = 2π / λ
```

La intensidad observada es el módulo cuadrado de la suma de todos los campos:

```
I = |Σ E_j|² = (Σ A_j·cos φ_j)² + (Σ A_j·sin φ_j)²
```

Esto es exactamente lo que calcula `accumulateSamples()`. No es una aproximación de campo lejano (Fraunhofer): calcula las distancias reales en 3D, por lo que funciona también en campo cercano.

---

## 2. Archivos implicados

| Archivo | Responsabilidad |
|---|---|
| `WaveSimulation.h` | Declaración de `WaveSimulation`, `WaveSample`, `ScreenCell`, `Aperture`, `DebugRay` |
| `WaveSimulation.cpp` | Toda la lógica de simulación: generar, acumular, texturizar, raycast |
| `Colliders.h` | `BoxCollider` (AABB), `Sphere`, `ColliderTree`, `rayIntersectsBox` |
| `Colliders.cpp` | Implementación de colisiones y `rayIntersectsBox` (slab method) |
| `SceneSetup.h/cpp` | `createCubeObject`, `projectTextureCoordsXY` — helpers de escena |
| `DebugDraw.h/cpp` | `drawDebugRays` — renderizado GL de los rayos de debug |
| `MainPRGR_2024.cpp` | `handleWaveInput`, `main()` — escena, bucle, controles |
| `Object3D.h/cpp` | Geometría 3D, shader, material, collider por objeto |
| `Texture.h/cpp` | Textura GL con `rawImage` editable y `updateTexture()` |

---

## 3. Estructuras de datos

### `WaveSample` — `WaveSimulation.h`

Representa un punto de Huygens en una apertura (o en el plano de barrera).

```cpp
struct WaveSample {
    vector4float position;    // posición 3D del punto en la rendija (espacio mundo)
    vector4float direction;   // dirección normalizada fuente→apertura (no usada en cálculo de fase, informativa)
    float amplitude;          // A_j = área_rendija / num_muestras (ponderación)
    float phase;              // k · distancia(fuente, apertura) — fase acumulada hasta la apertura
    float opticalPath;        // distancia(fuente, apertura) en unidades de escena
    bool alive;               // false si la trayectoria fuente→apertura está bloqueada por un opaco
    int sourceId;             // 0 = rendija izquierda, 1 = rendija derecha (para multi-fuente futuro)
};
```

**Importante:** `phase` ya acumula la parte fuente→apertura del camino óptico. En `accumulateSamples` solo se añade la parte apertura→pantalla, de forma que la fase total es `k·(d1 + d2)`.

### `ScreenCell` — `WaveSimulation.h`

Una celda del plano de la pantalla, equivalente a un píxel de la textura de interferencia.

```cpp
struct ScreenCell {
    float real;       // parte real de la suma: Σ A_j·cos(φ_total_j)
    float imag;       // parte imaginaria:      Σ A_j·sin(φ_total_j)
    float intensity;  // módulo cuadrado:       real² + imag²
};
```

El array `cells` tiene `textureWidth × textureHeight` celdas y se indexa como `cells[y * textureWidth + x]`.

### `Aperture` — `WaveSimulation.h`

Describe una rendija (un hueco en la barrera) en coordenadas locales respecto al objeto barrera.

```cpp
struct Aperture {
    vector4float localCenter;  // centro de la rendija relativo a barrierPosition (plano XY)
    float width;               // anchura de la rendija en unidades de escena
    float height;              // altura de la rendija en unidades de escena
    int samplesX;              // subdivisiones horizontales (normalmente 1)
    int samplesY;              // subdivisiones verticales — controla T/G
    int sourceId;              // etiqueta para identificar qué rendija es
};
```

### `DebugRay` — `WaveSimulation.h`

Par de puntos que define un segmento de rayo para visualización.

```cpp
struct DebugRay {
    vector4float from;   // punto inicial (posición de la fuente)
    vector4float to;     // punto final (posición de la muestra en la rendija)
    bool blocked;        // true = muestra bloqueada (rojo), false = viva (verde)
};
```

Solo se generan dos segmentos por muestra: fuente→apertura y apertura→centro pantalla.

---

## 4. Flujo completo de inicialización

En `main()` (`MainPRGR_2024.cpp`):

```
1. Render render(900, 650)
       └─ initGL → crea ventana GLFW, contexto OpenGL

2. createCubeObject(...)   ×5  (SceneSetup.cpp)
       └─ new Object3D
       └─ obj->loadFromFile("data/cube.frs")
              └─ parsea vértices, crea BoxCollider con addParticle por cada triángulo
       └─ configura position, scale, material
       └─ updateModelMatrix()  →  modelMatrix = T × R × S
       └─ coll->updateCollider(modelMatrix)  →  AABB en espacio mundo

3. projectTextureCoordsXY(screen)   (SceneSetup.cpp)
       └─ recorre vertexList, calcula minX/maxX/minY/maxY locales
       └─ asigna texturaCoords.u = (x-minX)/width, v = (y-minY)/height

4. WaveSimulation waveSimulation(256, 160)
       └─ setTextureSize(256, 160)  →  cells.assign(256*160, ScreenCell{})
                                    →  delete/nullptr intensityTexture

5. waveSimulation.setScene(source, barrierCenter, screen)
       └─ guarda punteros source/barrier/screen

6. addOpaqueObject(barrierLeft/Center/Right)   ×3
       └─ opaqueObjects.push_back(obj)

7. configureDoubleSlitFromBlocks(barrierLeft, barrierCenter, barrierRight, 1, 1)
       └─ calcula coordenadas de los huecos → crea 2 Apertures  [ver sección 5]

8. waveSimulation.recompute()
       └─ pipeline completo  [ver sección 6]

9. screen->mat->textura = waveSimulation.getTexture()
       └─ la textura GL generada por la simulación se conecta al material del screen

10. render.setupObject(obj)   ×5
        └─ glGenVertexArrays, glGenBuffers
        └─ sube vértices e índices a GPU
        └─ carga shaders (data/shader.vertex + data/shader.fragment)
```

---

## 5. `configureDoubleSlitFromBlocks` — cómo se calculan las rendijas

**Archivo:** `WaveSimulation.cpp`, línea ~68

Esta función mide los huecos entre los tres bloques de la barrera directamente desde sus AABB en espacio mundo.

```cpp
void WaveSimulation::configureDoubleSlitFromBlocks(
    Object3D* leftBlock, Object3D* centerBlock, Object3D* rightBlock,
    int samplesX, int samplesY)
```

**Paso a paso:**

```
1. barrier = centerBlock   (la referencia de posición de la barrera)

2. Mide extremos X de cada bloque usando getObjectWorldMinX/MaxX:
   getObjectWorldMaxX(obj) → obj->position.x + maxX_local * obj->scale.x

   slitAminX = maxX(leftBlock)    → borde derecho del bloque izquierdo
   slitAmaxX = minX(centerBlock)  → borde izquierdo del bloque central
   slitBminX = maxX(centerBlock)  → borde derecho del bloque central
   slitBmaxX = minX(rightBlock)   → borde izquierdo del bloque derecho

3. Mide la altura común (intersección en Y):
   minY = max(minY_left, minY_center, minY_right)
   maxY = min(maxY_left, maxY_center, maxY_right)
   slitHeight = maxY - minY

4. Centro Y de las rendijas relativo a la posición de la barrera:
   slitCenterY = (minY + maxY) / 2 - barrierPosition.y

5. clearApertures()  →  apertures.clear()

6. addAperture(centroX_rendija_A, slitCenterY, anchura_A, slitHeight, samplesX, samplesY, 0)
   addAperture(centroX_rendija_B, slitCenterY, anchura_B, slitHeight, samplesX, samplesY, 1)
```

Con los valores de la escena (barrierLeft en x=-0.85 escala=0.45, barrierCenter en x=0 escala=0.08, barrierRight en x=0.85 escala=0.45):

```
slitAminX ≈ -0.85 + 0.45 = -0.40
slitAmaxX ≈  0.00 - 0.08 = -0.08
slitBminX ≈  0.00 + 0.08 = +0.08
slitBmaxX ≈  0.85 - 0.45 = +0.40

Rendija A: centro X ≈ -0.24, anchura ≈ 0.32
Rendija B: centro X ≈ +0.24, anchura ≈ 0.32
```

---

## 6. `recompute()` — el pipeline de cálculo

**Archivo:** `WaveSimulation.cpp`, línea ~110

```cpp
void WaveSimulation::recompute() {
    initializeTexture();       // crea la textura GL si no existe
    clearCells();              // pone todos los ScreenCell a {0,0,0}
    generateSamples();         // coloca WaveSamples en las rendijas
    accumulateSamples();       // acumula interferencia en cada celda
    writeTextureFromCells();   // convierte intensidades a píxeles RGB
    buildDebugRays();          // genera segmentos para dibujar con GL_LINES
}
```

`initializeTexture()`: llama `new Texture(textureWidth, textureHeight, {0,0,0,0xFF})` solo si `intensityTexture == nullptr`. La textura persiste entre recomputes; solo se sobreescribe su contenido.

`clearCells()`: hace `cells.assign(textureWidth * textureHeight, ScreenCell{})`. Pone real=0, imag=0, intensity=0 en todas las celdas.

---

## 7. `generateSamples()` — creación de muestras

**Archivo:** `WaveSimulation.cpp`, línea ~123

```cpp
void WaveSimulation::generateSamples()
```

Borra el array `samples` y lo repuebla desde `apertures`.

**Para cada `Aperture`:**

```
totalSamples = aperture.samplesX * aperture.samplesY
sampleArea   = (aperture.width * aperture.height) / totalSamples
k            = 2π / wavelength
```

**Para cada celda (x, y) dentro de la apertura:**

```
u = (x + 0.5) / samplesX        ← centroide de la celda, evita borde exacto
v = (y + 0.5) / samplesY

aperturePoint = getAperturePoint(aperture, u, v)
```

`getAperturePoint(aperture, u, v)` calcula la posición 3D:
```
localX = aperture.localCenter.x + (u - 0.5) * aperture.width
localY = aperture.localCenter.y + (v - 0.5) * aperture.height
return { barrierPosition.x + localX,
         barrierPosition.y + localY,
         barrierPosition.z + aperture.localCenter.z,
         1.0 }
```

**Para cada muestra se calcula:**

```
path  = distance3(sourcePosition, aperturePoint)
        = sqrt(Δx² + Δy² + Δz²)   [distancia euclídea 3D]

sample.amplitude   = sampleArea         ← ponderación por área
sample.phase       = k * path           ← fase k·d1 hasta la apertura
sample.opticalPath = path
sample.alive       = true

// Raycast: ¿la trayectoria fuente→apertura está bloqueada?
if (!opaqueObjects.empty() && isPathBlocked(sourcePosition, aperturePoint))
    sample.alive = false;
```

La amplitud es proporcional al área de la subcelda. Esto equivale a una cuadratura numérica de la integral de Huygens-Fresnel: cada muestra representa la contribución de un trozo de apertura de tamaño `sampleArea`.

---

## 8. `accumulateSamples()` — la integral de Huygens-Fresnel

**Archivo:** `WaveSimulation.cpp`, línea ~157

Este es el núcleo físico. Calcula el patrón de interferencia acumulando la contribución de cada muestra en cada celda de la pantalla.

```cpp
void WaveSimulation::accumulateSamples()
```

**Bucle exterior — recorre los píxeles de pantalla:**

```
Para cada píxel (x, y) de la textura:
    u = (x + 0.5) / textureWidth
    v = (y + 0.5) / textureHeight
    screenPoint = getScreenPoint(u, v)
```

`getScreenPoint(u, v)`:
```
worldWidth  = getObjectWorldWidth(screen, 3.0)
worldHeight = getObjectWorldHeight(screen, 2.0)
return { screenPosition.x + (u - 0.5) * worldWidth,
         screenPosition.y + (v - 0.5) * worldHeight,
         screenPosition.z,
         1.0 }
```

**Bucle interior — recorre todas las muestras:**

```
Para cada WaveSample sample en samples:
    if (!sample.alive) continue       ← descarta muestras bloqueadas

    // Segundo raycast: apertura→pantalla
    if (isPathBlocked(sample.position, screenPoint)) continue

    segment   = distance3(sample.position, screenPoint)   ← d2: apertura→pantalla

    amplitude = sample.amplitude
    if (useDistanceAttenuation):
        amplitude /= max(0.001, segment)   ← atenuación 1/r (desactivada por defecto)

    phase = sample.phase + k * segment    ← fase total: k·d1 + k·d2 = k·(d1+d2)

    // Acumulación fasorial (suma de números complejos)
    cell.real += amplitude * cos(phase)
    cell.imag += amplitude * sin(phase)

cell.intensity = cell.real² + cell.imag²  ← |E_total|²
```

**Por qué funciona la interferencia:**
- Cuando dos muestras llegan con la misma fase (diferencia de camino = nλ), sus partes reales e imaginarias se suman → intensidad máxima.
- Cuando llegan en oposición (diferencia = (n+½)λ), se cancelan → intensidad mínima.
- Con pocas muestras el patrón es ruidoso; con muchas converge al patrón analítico.

**Complejidad:** O(textureWidth × textureHeight × numSamples). Con 256×160 píxeles y 100 muestras son ~4 millones de operaciones por recompute.

---

## 9. `writeTextureFromCells()` — intensidad a textura GL

**Archivo:** `WaveSimulation.cpp`, línea ~190

Convierte el array `cells` (flotantes) en píxeles RGBA que OpenGL puede mostrar.

```cpp
void WaveSimulation::writeTextureFromCells()
```

**Paso 1 — Normalización:**
```
maxIntensity = max de todos cell.intensity
if (maxIntensity <= 0) maxIntensity = 1.0   ← evita división por cero si no hay muestras
```

**Paso 2 — Para cada píxel:**
```
value = cell.intensity

if (normalizeIntensity):          ← true por defecto
    value /= maxIntensity         ← escala al rango [0, 1]

value = clamp(value * exposure, 0, 1)     ← brillo global
value = pow(value, displayGamma)          ← corrección gamma

gray = (unsigned char)(value * 255)
rawImage[y * textureWidth + x] = { gray, gray, gray, 0xFF }
```

- **`exposure`**: multiplica la intensidad antes del clamp. >1 satura las franjas más brillantes, revelando las tenues. <1 oscurece todo.
- **`displayGamma`**: exponente de la curva de gamma. <1 aclara los tonos medios (gamma=0.55 equivale a una corrección de pantalla estándar invertida, revelando más detalle en zonas oscuras). >1 oscurece los medios.
- `normalizeIntensity=true` es imprescindible con pocas muestras, donde la intensidad absoluta es muy baja.

**Paso 3:**
```
intensityTexture->updateTexture()
    → glBindTexture(GL_TEXTURE_2D, ...)
    → glTexImage2D(...)    ← sube rawImage a GPU
```

---

## 10. `buildDebugRays()` — rayos de visualización

**Archivo:** `WaveSimulation.cpp`, línea ~413

```cpp
void WaveSimulation::buildDebugRays()
```

Rellena `debugRays` con pares de segmentos para visualizar cómo viajan las ondas. Solo guarda 1 de cada `debugRayStep` muestras (con `debugRayStep=1` se guardan todas).

**Para cada muestra i (con paso debugRayStep):**

```
Segmento 1: fuente → apertura
    r1.from    = getSourcePosition()
    r1.to      = samples[i].position
    r1.blocked = !samples[i].alive

Segmento 2 (solo si alive): apertura → centro de pantalla
    r2.from    = samples[i].position
    r2.to      = getScreenPosition()
    r2.blocked = false
```

Los rayos bloqueados solo tienen el segmento fuente→apertura (rojo). Los vivos tienen los dos segmentos (verde), formando una trayectoria en "V" desde la fuente, a través de la rendija, hasta la pantalla.

---

## 11. `isPathBlocked()` y `rayIntersectsBox()` — el raycast

### `isPathBlocked` — `WaveSimulation.cpp`, línea ~351

```cpp
bool WaveSimulation::isPathBlocked(vector4float from, vector4float to,
    float tMinFrac = 0.02f, float tMaxFrac = 0.98f) const
```

Comprueba si el segmento `[from, to]` cruza algún `BoxCollider` de `opaqueObjects`.

```
1. Calcula dirección normalizada: dir = (to - from) / |to - from|
2. len = |to - from|
3. tMin = tMinFrac * len   (2% del segmento — evita auto-intersección en el origen)
4. tMax = tMaxFrac * len   (98% — evita auto-intersección en el destino)
5. Para cada Object3D* en opaqueObjects:
       box = dynamic_cast<BoxCollider*>(obj->coll)
       if rayIntersectsBox(from, dir, tMin, tMax, box) → return true
6. return false
```

Los márgenes `tMinFrac/tMaxFrac` son críticos: sin ellos, una muestra en la superficie de la rendija detectaría colisión con el propio bloque al que pertenece (`t=0`).

### `rayIntersectsBox` (slab method) — `Colliders.cpp`, línea ~123

Implementa el algoritmo de intersección rayo-AABB por "slabs" (pares de planos paralelos).

```cpp
bool rayIntersectsBox(vector4float origin, vector4float dir,
                      float tMin, float tMax,
                      const BoxCollider* box)
```

**El algoritmo de slabs:**

Para cada par de planos (eje X, Y, Z), calcula los valores de t donde el rayo los cruza:

```
Para eje X:
    t1 = (box.minCorner.x - origin.x) / dir.x    ← entrada en el slab X
    t2 = (box.maxCorner.x - origin.x) / dir.x    ← salida del slab X
    si t1 > t2: swap(t1, t2)   ← ordena entrada < salida

    tNear = max(tNear, t1)     ← la entrada más tardía de todos los ejes
    tFar  = min(tFar,  t2)     ← la salida más temprana de todos los ejes

    si tNear > tFar: no hay intersección (el rayo pasa fuera)

Caso especial: dir.x ≈ 0 (rayo paralelo al eje X)
    → solo hay intersección si origin.x ∈ [box.minCorner.x, box.maxCorner.x]
```

Al final, el rayo intersecta el AABB si y solo si `tFar >= tMin` (la región de intersección se solapa con el intervalo válido `[tMin, tMax]`).

**Por qué funciona:** si el rayo entra en todos los slabs a la vez (tNear ≤ tFar), está dentro del volumen delimitado por los 6 planos, es decir, dentro del AABB.

---

## 12. `BoxCollider::updateCollider()` — AABB en espacio mundo

**Archivo:** `Colliders.cpp`, línea ~149

La AABB se almacena en `minCorner`/`maxCorner` en **espacio mundo**. Cuando el objeto se mueve o escala, hay que recalcularla.

```cpp
void BoxCollider::updateCollider(matrix4x4float mat)
```

**Proceso:**

```
1. Enumera los 8 vértices del AABB local (combinaciones de minBound/maxBound en los 3 ejes)
2. Transforma cada vértice: transformed = mat * corner
3. minCorner = min de todos los vértices transformados (por componente)
   maxCorner = max de todos los vértices transformados (por componente)
```

Por qué 8 vértices y no solo 2: una rotación puede convertir el mínimo local en máximo mundo en cualquier eje. Transformar solo minBound/maxBound da resultados incorrectos tras rotaciones.

`mat` es la `modelMatrix` del Object3D: `T × R × S` (traslación × rotación × escala). Dado que la escena no rota los bloques, en la práctica es solo `T × S`, pero el código es correcto en el caso general.

Después de `updateCollider`, `box->minCorner` y `box->maxCorner` contienen la AABB en espacio mundo, lista para usarse en `rayIntersectsBox`.

---

## 13. Bucle principal y controles

**Archivo:** `MainPRGR_2024.cpp`

### `handleWaveInput` — llamada cada frame

```cpp
static void handleWaveInput(WaveSimulation& wave, double& lastKeyTime, double now)
```

Lee `EventManager::keyMap[]` (array estático de bool, actualizado por GLFW en `EventManager::updateEvents()`). Aplica un **cooldown de 0.12 segundos** entre pulsaciones para evitar que una tecla mantenida dispare cientos de recomputes por segundo.

Solo procesa una tecla por frame (los `else if` encadenados):

| Tecla | Función llamada | Efecto |
|---|---|---|
| Q | `adjustWavelength(+0.005)` | λ += 0.005, franjas más separadas |
| A | `adjustWavelength(-0.005)` | λ -= 0.005, franjas más juntas |
| E | `adjustExposure(+0.05)` | más brillo |
| D | `adjustExposure(-0.05)` | menos brillo |
| R | `adjustGamma(+0.05)` | gamma más alta, medios más oscuros |
| F | `adjustGamma(-0.05)` | gamma más baja, medios más claros |
| T | `adjustSamplesPerSlit(+1)` | +1 muestra por rendija, recompute |
| G | `adjustSamplesPerSlit(-1)` | -1 muestra por rendija, mínimo 1 |

Todas las funciones `adjust*` hacen `needsRecompute = true` al final.

### Tecla V — toggle debug rays

```cpp
if (EventManager::keyMap[GLFW_KEY_V] && !vWasDown) showDebugRays = !showDebugRays;
vWasDown = EventManager::keyMap[GLFW_KEY_V];
```

Detección de flanco de subida: solo actúa en el primer frame en que V está pulsada.

### Bloque `needsRecompute`

```cpp
if (waveSimulation.needsRecompute) {
    waveSimulation.recompute();
    screen->mat->textura = waveSimulation.getTexture();
    waveSimulation.needsRecompute = false;
    // imprime estado por consola
}
```

`recompute()` regenera toda la textura desde cero. Reasignar `screen->mat->textura` es necesario porque `Texture*` puede cambiar si la textura se destruye y recrea (aunque con el código actual la textura persiste; la reasignación es un seguro).

### Orden de render cada frame

```
1. EventManager::updateEvents()   → GLFW procesa eventos del SO
2. handleWaveInput(...)           → modifica parámetros si hay teclas
3. toggle V                       → toggle showDebugRays
4. if needsRecompute → recompute()
5. render.updateObjects(deltaTime)
       └─ Camera::moveCamera(dt, objectList)  → flechas/ratón, colisiones
       └─ actualiza objetos activos
6. glClear(COLOR | DEPTH)
7. render.drawObjects()           → dibuja todos los Object3D con shader Phong
8. if showDebugRays → drawDebugRays(...)
9. glfwSwapBuffers(window)
```

---

## 14. `drawDebugRays()` — renderizado GL_LINES

**Archivo:** `DebugDraw.cpp`

```cpp
void drawDebugRays(const WaveSimulation& wave, Camera* cam, Object3D* shaderRef)
```

Dibuja los segmentos de `debugRays` usando el shader existente del objeto `shaderRef` (la fuente/source), pero con colores por vértice en lugar de textura.

**Proceso:**

```
1. Construye un array temporal de DebugVert { pos, color }:
       blocked=true  → color rojo  { 1.0, 0.1, 0.1, 1.0 }
       blocked=false → color verde { 0.2, 1.0, 0.3, 1.0 }
   Dos vértices por rayo (from y to, con el mismo color).

2. Crea VAO + VBO temporal:
       glGenVertexArrays / glGenBuffers
       glBufferData(GL_ARRAY_BUFFER, ..., GL_STREAM_DRAW)
       GL_STREAM_DRAW: los datos se suben una vez y se dibujan pocas veces (hint de optimización)

3. Activa el shader de shaderRef:
       shaderRef->shader->useProgram()

4. Calcula y sube la MVP (sin matriz de modelo porque los rayos ya están en espacio mundo):
       mvp = transpose(projectionMatrix × viewMatrix)
       glUniformMatrix4fv(mvpLoc, ...)
       (transpose porque libMath almacena en row-major y GL espera column-major)

5. Desactiva la textura:
       glUniform1i(usaTextura, 0)

6. Conecta los atributos:
       vPos   → offset 0              (los primeros 4 floats de DebugVert)
       vColor → offset offsetof(color) (los siguientes 4 floats)

7. glDrawArrays(GL_LINES, 0, verts.size())
       GL_LINES: cada par de vértices forma un segmento independiente

8. Limpia:
       glDeleteBuffers / glDeleteVertexArrays
       (VAO/VBO temporales — se crean y destruyen cada frame)
```

**Por qué usar el shader existente:** `drawDebugRays` no tiene shader propio para no duplicar la carga de archivos GLSL. Reutiliza el shader Phong pero desactiva `usaTextura` y la iluminación (el color viene del atributo de vértice, no del uniform de material).

---

## 15. Modos de muestreo alternativos

El código también implementa **`configureBarrierPlaneSampling`** (`WaveSimulation.cpp`, línea ~375), un modo alternativo que no usa aperturas predefinidas.

```cpp
void WaveSimulation::configureBarrierPlaneSampling(int numX, int numY,
    float barrierHalfW, float barrierHalfH)
```

En lugar de colocar muestras solo en los huecos, genera una rejilla uniforme en todo el plano de la barrera y deja que el raycast decida cuáles sobreviven.

```
- Activa barrierPlaneModeActive = true
- Guarda bpsNumX, bpsNumY, bpsHalfW, bpsHalfH
- clearApertures()   ← las aperturas no se usan en este modo
```

Cuando `recompute()` llama a `generateSamples()`, el primer bloque detecta `barrierPlaneModeActive` y ejecuta la lógica de rejilla en vez del bucle de aperturas:

```
Para cada punto (xi, yi) de la rejilla bpsNumX × bpsNumY:
    worldX = barrierPos.x + (u - 0.5) * bpsHalfW * 2
    worldY = barrierPos.y + (v - 0.5) * bpsHalfH * 2
    sample.alive = !isPathBlocked(sourcePos, samplePos)
```

**Diferencia clave con el modo apertura:**
- Modo apertura: todas las muestras están en los huecos → todas `alive=true` → solo líneas verdes.
- Modo plano barrera: muestras en toda la barrera → las que caen en los bloques son `alive=false` → líneas rojas y verdes, pero pocas muestras útiles para el patrón de interferencia.

`adjustSamplesPerSlit` en modo plano barrera solo ajusta `bpsNumX` (columnas), dejando `bpsNumY` fijo.

---

## 16. Parámetros y sus efectos

| Parámetro | Valor inicial | Rango útil | Efecto físico |
|---|---|---|---|
| `wavelength` | 0.14 | 0.01 – 0.5 | Espaciado entre franjas ∝ λ/d (d = separación rendijas) |
| `exposure` | 1.15 | 0.1 – 5.0 | Brillo global antes del clamp. Revela franjas tenues si >1 |
| `displayGamma` | 0.55 | 0.1 – 2.0 | <1 aclara medios; >1 oscurece. 0.55 ≈ corrección γ estándar |
| `samplesY` | 1 | 1 – ∞ | Más muestras → integral más precisa → patrón más suave |
| `textureWidth` | 256 | – | Resolución horizontal de la pantalla de interferencia |
| `textureHeight` | 160 | – | Resolución vertical |
| `debugRayStep` | 1 | 1 – N | 1 = mostrar todos los rayos; N = mostrar 1 de cada N |
| `normalizeIntensity` | true | – | true = siempre visible aunque la intensidad absoluta sea baja |
| `useDistanceAttenuation` | false | – | true = A /= distancia (atenuación física 1/r, hace patrón más realista pero más tenue) |

**Relación λ con la escena:** la unidad de longitud en la escena no es física (no son metros). Con λ=0.14 y separación de rendijas ≈ 0.48 unidades, el espaciado de franjas en la pantalla a distancia ≈ 3 unidades es aproximadamente `λ·D/d ≈ 0.14·3/0.48 ≈ 0.875 unidades`, que representa unas 3-4 franjas en el ancho de pantalla de ~1.8 unidades. Subir λ agranda las franjas; bajarlo las comprime hasta que son más pequeñas que un píxel y desaparecen.
