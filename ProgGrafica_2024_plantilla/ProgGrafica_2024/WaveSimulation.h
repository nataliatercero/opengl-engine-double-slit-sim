#pragma once

#include "libMath.h"
#include "Object3D.h"
#include "Texture.h"

struct WaveSample {
    vector4float position = { 0.0f, 0.0f, 0.0f, 1.0f };
    vector4float direction = { 0.0f, 0.0f, 1.0f, 0.0f };
    float amplitude = 1.0f;
    float phase = 0.0f;
    float opticalPath = 0.0f;
    bool alive = true;
    int sourceId = 0;
};

struct ScreenCell {
    float real = 0.0f;
    float imag = 0.0f;
    float intensity = 0.0f;
};

struct Aperture {
    // Centro de la apertura relativo al objeto barrera. Se usa el plano XY.
    vector4float localCenter = { 0.0f, 0.0f, 0.0f, 1.0f };
    float width = 0.08f;
    float height = 1.0f;
    int samplesX = 1;
    int samplesY = 64;
    int sourceId = 0;
};

// Par de extremos de un rayo para visualizacion de debug.
struct DebugRay {
    vector4float from;
    vector4float to;
    bool blocked = false; // true si la muestra fue bloqueada por un objeto opaco
};

class WaveSimulation {
public:
    Object3D* source = nullptr;
    Object3D* barrier = nullptr;
    Object3D* screen = nullptr;

    float wavelength = 0.15f;
    float exposure = 1.0f;
    float displayGamma = 0.55f;
    bool normalizeIntensity = true;
    bool useDistanceAttenuation = false;

    // Cada cuantas muestras se guarda un DebugRay (0 = desactivado).
    int debugRayStep = 1;

    // true si los parametros cambiaron y hay que llamar a recompute().
    bool needsRecompute = false;

    WaveSimulation();
    WaveSimulation(int textureWidth, int textureHeight);
    ~WaveSimulation();

    void setScene(Object3D* sourceObj, Object3D* barrierObj, Object3D* screenObj);
    void setTextureSize(int width, int height);
    void initializeTexture();

    void clearApertures();
    void addAperture(float centerX, float centerY, float width, float height,
        int samplesX = 1, int samplesY = 64, int sourceId = 0);
    void configureDoubleSlit(float separation, float slitWidth, float slitHeight,
        int samplesX = 1, int samplesY = 64);
    void configureDoubleSlitFromBlocks(Object3D* leftBlock, Object3D* centerBlock,
        Object3D* rightBlock, int samplesX = 1, int samplesY = 64);

    // Genera muestras en toda la region del plano de la barrera y filtra con colisiones.
    // Solo sobreviven las muestras cuya trayectoria fuente->apertura no toca ningun opaco.
    void configureBarrierPlaneSampling(int numX, int numY,
        float barrierHalfW = 1.5f, float barrierHalfH = 0.7f);

    // Registra un objeto 3D como obstaculo opaco que bloquea muestras.
    void addOpaqueObject(Object3D* obj);
    void clearOpaqueObjects();

    void recompute();

    // Helpers de interaccion: modifican el parametro y marcan needsRecompute = true.
    void adjustWavelength(float delta);
    void adjustExposure(float delta);
    void adjustGamma(float delta);
    void adjustSamplesPerSlit(int delta); // modifica samplesY de todas las aperturas

    Texture* getTexture() const { return intensityTexture; }
    const std::vector<WaveSample>& getSamples() const { return samples; }
    const std::vector<ScreenCell>& getCells() const { return cells; }
    const std::vector<DebugRay>& getDebugRays() const { return debugRays; }
    int getTextureWidth() const { return textureWidth; }
    int getTextureHeight() const { return textureHeight; }
    int countAliveSamples() const;

private:
    Texture* intensityTexture = nullptr;
    int textureWidth = 256;
    int textureHeight = 256;

    std::vector<Aperture> apertures;
    std::vector<WaveSample> samples;
    std::vector<ScreenCell> cells;
    std::vector<Object3D*> opaqueObjects; // objetos que bloquean muestras
    std::vector<DebugRay> debugRays;      // subconjunto de rayos para visualizacion

    // Modo de muestreo por plano de barrera (configureBarrierPlaneSampling).
    // Cuando esta activo, generateSamples ignora apertures y usa estos parametros.
    bool barrierPlaneModeActive = false;
    int bpsNumX = 40, bpsNumY = 20;
    float bpsHalfW = 1.5f, bpsHalfH = 0.7f;

    // Devuelve true si el segmento [from, to] choca con algun BoxCollider opaco.
    // tMinFrac/tMaxFrac en fraccion [0,1] de la longitud total para evitar auto-colision.
    bool isPathBlocked(vector4float from, vector4float to,
        float tMinFrac = 0.02f, float tMaxFrac = 0.98f) const;

    void clearCells();
    void generateSamples();
    void accumulateSamples();
    void writeTextureFromCells();
    void buildDebugRays(); // rellena debugRays con 1 de cada debugRayStep muestras

    vector4float getSourcePosition() const;
    vector4float getBarrierPosition() const;
    vector4float getScreenPosition() const;
    vector4float getAperturePoint(const Aperture& aperture, float u, float v) const;
    vector4float getScreenPoint(float u, float v) const;

    float getObjectWorldWidth(Object3D* obj, float fallback) const;
    float getObjectWorldHeight(Object3D* obj, float fallback) const;
    float getObjectWorldMinX(Object3D* obj) const;
    float getObjectWorldMaxX(Object3D* obj) const;
    float getObjectWorldMinY(Object3D* obj) const;
    float getObjectWorldMaxY(Object3D* obj) const;
    float distance3(vector4float a, vector4float b) const;
};
