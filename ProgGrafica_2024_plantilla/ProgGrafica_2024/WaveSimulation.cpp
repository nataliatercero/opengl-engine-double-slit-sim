#include "WaveSimulation.h"
#include <cmath>

static float clampFloat(float value, float minValue, float maxValue) {
    if (value < minValue) return minValue;
    if (value > maxValue) return maxValue;
    return value;
}

WaveSimulation::WaveSimulation() {
    cells.resize(textureWidth * textureHeight);
}

WaveSimulation::WaveSimulation(int textureWidth, int textureHeight) {
    setTextureSize(textureWidth, textureHeight);
}

WaveSimulation::~WaveSimulation() {
    delete intensityTexture;
}

void WaveSimulation::setScene(Object3D* sourceObj, Object3D* barrierObj, Object3D* screenObj) {
    source = sourceObj;
    barrier = barrierObj;
    screen = screenObj;
}

void WaveSimulation::setTextureSize(int width, int height) {
    textureWidth = std::max(1, width);
    textureHeight = std::max(1, height);
    cells.assign(textureWidth * textureHeight, ScreenCell{});

    delete intensityTexture;
    intensityTexture = nullptr;
}

void WaveSimulation::initializeTexture() {
    if (!intensityTexture) {
        intensityTexture = new Texture(textureWidth, textureHeight, { 0, 0, 0, 0xFF });
    }
}

void WaveSimulation::clearApertures() {
    apertures.clear();
}

void WaveSimulation::addAperture(float centerX, float centerY, float width, float height,
    int samplesX, int samplesY, int sourceId) {

    Aperture aperture;
    aperture.localCenter = { centerX, centerY, 0.0f, 1.0f };
    aperture.width = std::max(0.0001f, width);
    aperture.height = std::max(0.0001f, height);
    aperture.samplesX = std::max(1, samplesX);
    aperture.samplesY = std::max(1, samplesY);
    aperture.sourceId = sourceId;
    apertures.push_back(aperture);
}

void WaveSimulation::configureDoubleSlit(float separation, float slitWidth, float slitHeight,
    int samplesX, int samplesY) {

    clearApertures();
    addAperture(-separation * 0.5f, 0.0f, slitWidth, slitHeight, samplesX, samplesY, 0);
    addAperture(separation * 0.5f, 0.0f, slitWidth, slitHeight, samplesX, samplesY, 1);
}

void WaveSimulation::configureDoubleSlitFromBlocks(Object3D* leftBlock, Object3D* centerBlock,
    Object3D* rightBlock, int samplesX, int samplesY) {

    if (!leftBlock || !centerBlock || !rightBlock) return;

    barrier = centerBlock;
    vector4float barrierPosition = getBarrierPosition();

    float slitAminX = getObjectWorldMaxX(leftBlock);
    float slitAmaxX = getObjectWorldMinX(centerBlock);
    float slitBminX = getObjectWorldMaxX(centerBlock);
    float slitBmaxX = getObjectWorldMinX(rightBlock);

    float minY = std::max(getObjectWorldMinY(leftBlock),
        std::max(getObjectWorldMinY(centerBlock), getObjectWorldMinY(rightBlock)));
    float maxY = std::min(getObjectWorldMaxY(leftBlock),
        std::min(getObjectWorldMaxY(centerBlock), getObjectWorldMaxY(rightBlock)));

    float slitHeight = std::max(0.0001f, maxY - minY);
    float slitCenterY = (minY + maxY) * 0.5f - barrierPosition.y;

    clearApertures();
    addAperture(
        ((slitAminX + slitAmaxX) * 0.5f) - barrierPosition.x,
        slitCenterY,
        std::max(0.0001f, slitAmaxX - slitAminX),
        slitHeight,
        samplesX,
        samplesY,
        0
    );
    addAperture(
        ((slitBminX + slitBmaxX) * 0.5f) - barrierPosition.x,
        slitCenterY,
        std::max(0.0001f, slitBmaxX - slitBminX),
        slitHeight,
        samplesX,
        samplesY,
        1
    );
}

void WaveSimulation::recompute() {
    initializeTexture();
    clearCells();
    generateSamples();
    accumulateSamples();
    writeTextureFromCells();
    buildDebugRays(); // actualizar rayos de debug tras recomputar
}

void WaveSimulation::clearCells() {
    cells.assign(textureWidth * textureHeight, ScreenCell{});
}

void WaveSimulation::generateSamples() {
    samples.clear();

    const float k = 2.0f * PI / std::max(0.0001f, wavelength);

    // Modo plano de barrera: genera muestras en toda la region y filtra con raycast.
    // Solo sobreviven muestras cuya trayectoria fuente->punto no choca con ningun opaco.
    if (barrierPlaneModeActive) {
        vector4float sourcePos = getSourcePosition();
        vector4float barrierPos = getBarrierPosition();
        float sampleArea = (bpsHalfW * 2.0f * bpsHalfH * 2.0f) / (float)(bpsNumX * bpsNumY);

        for (int yi = 0; yi < bpsNumY; ++yi) {
            float v = ((float)yi + 0.5f) / (float)bpsNumY;
            float worldY = barrierPos.y + (v - 0.5f) * bpsHalfH * 2.0f;
            for (int xi = 0; xi < bpsNumX; ++xi) {
                float u = ((float)xi + 0.5f) / (float)bpsNumX;
                float worldX = barrierPos.x + (u - 0.5f) * bpsHalfW * 2.0f;

                vector4float samplePos = { worldX, worldY, barrierPos.z, 1.0f };
                float path = distance3(sourcePos, samplePos);

                WaveSample sample;
                sample.position = samplePos;
                sample.direction = normalize(samplePos - sourcePos);
                sample.amplitude = sampleArea;
                sample.opticalPath = path;
                sample.phase = k * path;
                sample.sourceId = 0;
                // Bloquear si la posicion de la muestra cae dentro de un objeto opaco
                sample.alive = !isPathBlocked(sourcePos, samplePos);
                samples.push_back(sample);
            }
        }
        return;
    }

    vector4float sourcePosition = getSourcePosition();

    for (const Aperture& aperture : apertures) {
        int totalSamples = aperture.samplesX * aperture.samplesY;
        float sampleArea = (aperture.width * aperture.height) / (float)totalSamples;

        for (int y = 0; y < aperture.samplesY; ++y) {
            float v = ((float)y + 0.5f) / (float)aperture.samplesY;
            for (int x = 0; x < aperture.samplesX; ++x) {
                float u = ((float)x + 0.5f) / (float)aperture.samplesX;
                vector4float aperturePoint = getAperturePoint(aperture, u, v);
                float path = distance3(sourcePosition, aperturePoint);

                WaveSample sample;
                sample.position = aperturePoint;
                sample.direction = normalize(aperturePoint - sourcePosition);
                sample.amplitude = sampleArea;
                sample.opticalPath = path;
                sample.phase = k * path;
                sample.alive = true;
                // Bloquear si la trayectoria fuente->apertura choca con algun objeto opaco
                if (!opaqueObjects.empty() && isPathBlocked(sourcePosition, sample.position))
                    sample.alive = false;
                sample.sourceId = aperture.sourceId;
                samples.push_back(sample);
            }
        }
    }
}

void WaveSimulation::accumulateSamples() {
    if (samples.empty()) return;

    const float k = 2.0f * PI / std::max(0.0001f, wavelength);

    for (int y = 0; y < textureHeight; ++y) {
        float v = ((float)y + 0.5f) / (float)textureHeight;
        for (int x = 0; x < textureWidth; ++x) {
            float u = ((float)x + 0.5f) / (float)textureWidth;
            vector4float screenPoint = getScreenPoint(u, v);

            ScreenCell& cell = cells[y * textureWidth + x];
            for (const WaveSample& sample : samples) {
                if (!sample.alive) continue;
                // Saltar si hay un obstaculo opaco entre la muestra y la celda de pantalla
                if (!opaqueObjects.empty() && isPathBlocked(sample.position, screenPoint))
                    continue;

                float segment = distance3(sample.position, screenPoint);
                float amplitude = sample.amplitude;
                if (useDistanceAttenuation) {
                    amplitude /= std::max(0.001f, segment);
                }

                float phase = sample.phase + k * segment;
                cell.real += amplitude * std::cos(phase);
                cell.imag += amplitude * std::sin(phase);
            }
            cell.intensity = cell.real * cell.real + cell.imag * cell.imag;
        }
    }
}

void WaveSimulation::writeTextureFromCells() {
    if (!intensityTexture) return;

    float maxIntensity = 0.0f;
    for (const ScreenCell& cell : cells) {
        maxIntensity = std::max(maxIntensity, cell.intensity);
    }
    if (maxIntensity <= 0.0f) maxIntensity = 1.0f;

    for (int y = 0; y < textureHeight; ++y) {
        for (int x = 0; x < textureWidth; ++x) {
            const ScreenCell& cell = cells[y * textureWidth + x];
            float value = cell.intensity;
            if (normalizeIntensity) {
                value /= maxIntensity;
            }

            value = clampFloat(value * exposure, 0.0f, 1.0f);
            value = std::pow(value, std::max(0.001f, displayGamma));

            unsigned char gray = (unsigned char)(value * 255.0f);
            intensityTexture->rawImage[y * textureWidth + x] = { gray, gray, gray, 0xFF };
        }
    }

    intensityTexture->updateTexture();
}

vector4float WaveSimulation::getSourcePosition() const {
    if (source) return source->position;
    return { 0.0f, 0.0f, -3.0f, 1.0f };
}

vector4float WaveSimulation::getBarrierPosition() const {
    if (barrier) return barrier->position;
    return { 0.0f, 0.0f, -1.0f, 1.0f };
}

vector4float WaveSimulation::getScreenPosition() const {
    if (screen) return screen->position;
    return { 0.0f, 0.0f, 2.0f, 1.0f };
}

vector4float WaveSimulation::getAperturePoint(const Aperture& aperture, float u, float v) const {
    vector4float barrierPosition = getBarrierPosition();

    float localX = aperture.localCenter.x + (u - 0.5f) * aperture.width;
    float localY = aperture.localCenter.y + (v - 0.5f) * aperture.height;

    return {
        barrierPosition.x + localX,
        barrierPosition.y + localY,
        barrierPosition.z + aperture.localCenter.z,
        1.0f
    };
}

vector4float WaveSimulation::getScreenPoint(float u, float v) const {
    vector4float screenPosition = getScreenPosition();
    float width = getObjectWorldWidth(screen, 3.0f);
    float height = getObjectWorldHeight(screen, 2.0f);

    return {
        screenPosition.x + (u - 0.5f) * width,
        screenPosition.y + (v - 0.5f) * height,
        screenPosition.z,
        1.0f
    };
}

float WaveSimulation::getObjectWorldWidth(Object3D* obj, float fallback) const {
    if (!obj) return fallback;
    if (obj->vertexList.empty()) return std::abs(obj->scale.x) * fallback;

    float minX = obj->vertexList[0].posicion.x;
    float maxX = obj->vertexList[0].posicion.x;
    for (const vertex_t& vertex : obj->vertexList) {
        minX = std::min(minX, vertex.posicion.x);
        maxX = std::max(maxX, vertex.posicion.x);
    }

    return std::max(0.0001f, (maxX - minX) * std::abs(obj->scale.x));
}

float WaveSimulation::getObjectWorldHeight(Object3D* obj, float fallback) const {
    if (!obj) return fallback;
    if (obj->vertexList.empty()) return std::abs(obj->scale.y) * fallback;

    float minY = obj->vertexList[0].posicion.y;
    float maxY = obj->vertexList[0].posicion.y;
    for (const vertex_t& vertex : obj->vertexList) {
        minY = std::min(minY, vertex.posicion.y);
        maxY = std::max(maxY, vertex.posicion.y);
    }

    return std::max(0.0001f, (maxY - minY) * std::abs(obj->scale.y));
}

float WaveSimulation::getObjectWorldMinX(Object3D* obj) const {
    if (!obj || obj->vertexList.empty()) return 0.0f;

    float minX = obj->vertexList[0].posicion.x;
    for (const vertex_t& vertex : obj->vertexList) {
        minX = std::min(minX, vertex.posicion.x);
    }

    return obj->position.x + minX * obj->scale.x;
}

float WaveSimulation::getObjectWorldMaxX(Object3D* obj) const {
    if (!obj || obj->vertexList.empty()) return 0.0f;

    float maxX = obj->vertexList[0].posicion.x;
    for (const vertex_t& vertex : obj->vertexList) {
        maxX = std::max(maxX, vertex.posicion.x);
    }

    return obj->position.x + maxX * obj->scale.x;
}

float WaveSimulation::getObjectWorldMinY(Object3D* obj) const {
    if (!obj || obj->vertexList.empty()) return 0.0f;

    float minY = obj->vertexList[0].posicion.y;
    for (const vertex_t& vertex : obj->vertexList) {
        minY = std::min(minY, vertex.posicion.y);
    }

    return obj->position.y + minY * obj->scale.y;
}

float WaveSimulation::getObjectWorldMaxY(Object3D* obj) const {
    if (!obj || obj->vertexList.empty()) return 0.0f;

    float maxY = obj->vertexList[0].posicion.y;
    for (const vertex_t& vertex : obj->vertexList) {
        maxY = std::max(maxY, vertex.posicion.y);
    }

    return obj->position.y + maxY * obj->scale.y;
}

float WaveSimulation::distance3(vector4float a, vector4float b) const {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

// --- Nuevos metodos ---

void WaveSimulation::addOpaqueObject(Object3D* obj) {
    if (obj) opaqueObjects.push_back(obj);
}

void WaveSimulation::clearOpaqueObjects() {
    opaqueObjects.clear();
}

// Comprueba si el segmento [from, to] intersecta algun BoxCollider de opaqueObjects.
// tMinFrac y tMaxFrac son fracciones de la longitud total para evitar auto-colision en extremos.
bool WaveSimulation::isPathBlocked(vector4float from, vector4float to,
    float tMinFrac, float tMaxFrac) const {

    float dx = to.x - from.x;
    float dy = to.y - from.y;
    float dz = to.z - from.z;
    float len = std::sqrt(dx*dx + dy*dy + dz*dz);
    if (len < 1e-8f) return false;

    vector4float dir = { dx/len, dy/len, dz/len, 0.0f };
    float tMin = tMinFrac * len;
    float tMax = tMaxFrac * len;

    for (Object3D* obj : opaqueObjects) {
        if (!obj || !obj->coll) continue;
        BoxCollider* box = dynamic_cast<BoxCollider*>(obj->coll);
        if (!box) continue;
        if (rayIntersectsBox(from, dir, tMin, tMax, box))
            return true;
    }
    return false;
}

// Activa el modo de muestreo por plano de barrera y guarda los parametros.
// La generacion real ocurre en generateSamples() (llamada desde recompute()),
// para que recompute() funcione correctamente tras cambiar wavelength, etc.
void WaveSimulation::configureBarrierPlaneSampling(int numX, int numY,
    float barrierHalfW, float barrierHalfH) {

    barrierPlaneModeActive = true;
    bpsNumX = numX;
    bpsNumY = numY;
    bpsHalfW = barrierHalfW;
    bpsHalfH = barrierHalfH;
    apertures.clear(); // no se usan aperturas en este modo
}

// Rellena debugRays con 1 de cada debugRayStep muestras: fuente->apertura y apertura->pantalla.
void WaveSimulation::buildDebugRays() {
    debugRays.clear();
    if (debugRayStep <= 0) return;

    vector4float sourcePos = getSourcePosition();
    vector4float screenCenter = getScreenPosition();

    for (int i = 0; i < (int)samples.size(); i += debugRayStep) {
        // Tramo fuente -> apertura
        DebugRay r1;
        r1.from = sourcePos;
        r1.to = samples[i].position;
        r1.blocked = !samples[i].alive;
        debugRays.push_back(r1);

        // Si la muestra vive, dibujar tambien apertura -> centro de pantalla
        if (samples[i].alive) {
            DebugRay r2;
            r2.from = samples[i].position;
            r2.to = screenCenter;
            r2.blocked = false;
            debugRays.push_back(r2);
        }
    }
}

int WaveSimulation::countAliveSamples() const {
    int count = 0;
    for (const WaveSample& s : samples)
        if (s.alive) count++;
    return count;
}

// Helpers de interaccion: modifican el parametro y marcan needsRecompute = true.

void WaveSimulation::adjustWavelength(float delta) {
    wavelength = std::max(0.01f, wavelength + delta);
    needsRecompute = true;
}

void WaveSimulation::adjustExposure(float delta) {
    exposure = std::max(0.01f, exposure + delta);
    needsRecompute = true;
}

void WaveSimulation::adjustGamma(float delta) {
    displayGamma = std::max(0.1f, std::min(2.0f, displayGamma + delta));
    needsRecompute = true;
}

void WaveSimulation::adjustSamplesPerSlit(int delta) {
    if (barrierPlaneModeActive) {
        // En modo plano de barrera solo crece el numero de columnas (X).
        // numY se fija al configurar; T/G controla cuantas columnas hay en total.
        bpsNumX = std::max(1, bpsNumX + delta);
    } else {
        for (Aperture& a : apertures)
            a.samplesY = std::max(1, a.samplesY + delta);
    }
    needsRecompute = true;
}
