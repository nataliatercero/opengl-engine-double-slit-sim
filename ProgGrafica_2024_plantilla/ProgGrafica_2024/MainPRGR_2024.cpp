#define GLAD_BIN
#include "Render.h"
#include "Camera.h"
#include "Luz.h"
#include "WaveSimulation.h"
#include "SceneSetup.h"
#include <iostream>

int main() {
    // Motor de render
    Render render(900, 650);

    // Parte 1: cubo en 0,0,0
    Object3D* source = createCubeObject(
        { 0.0f, 0.0f, -3.0f, 1.0f },
        { 0.08f, 0.08f, 0.08f, 1.0f },
        { 1.0f, 0.85f, 0.15f, 1.0f },
        0, "data/cube.frs"
    );
    // Sphere collider para el cubo principal
    source->buildSphereCollider();
    // Barreras de la simulacion de doble rendija
    Object3D* barrierLeft = createCubeObject(
        { -0.85f, 0.0f, -1.0f, 1.0f },
        { 0.45f, 1.10f, 0.04f, 1.0f },
        { 0.18f, 0.20f, 0.22f, 1.0f },
        1, "data/cube.frs"
    );
    Object3D* barrierCenter = createCubeObject(
        { 0.0f, 0.0f, -1.0f, 1.0f },
        { 0.08f, 1.10f, 0.04f, 1.0f },
        { 0.18f, 0.20f, 0.22f, 1.0f },
        1, "data/cube.frs"
    );
    Object3D* barrierRight = createCubeObject(
        { 0.85f, 0.0f, -1.0f, 1.0f },
        { 0.45f, 1.10f, 0.04f, 1.0f },
        { 0.18f, 0.20f, 0.22f, 1.0f },
        1, "data/cube.frs"
    );
    // Pantalla en z=2 (delante de barreras desde la camara) para ver el patron completo
    Object3D* screen = createCubeObject(
        { 0.0f, 0.0f, 2.0f, 1.0f },
        { 1.80f, 1.10f, 0.02f, 1.0f },
        { 1.0f, 1.0f, 1.0f, 1.0f },
        2, "data/screen.frs"
    );
    // La pantalla es una superficie de visualizacion, no un obstaculo fisico
    if (screen->coll) { delete screen->coll; screen->coll = nullptr; }
    projectTextureCoordsXY(screen);

    // Simulacion de interferencia
    WaveSimulation waveSimulation(256, 160);
    waveSimulation.setScene(source, barrierCenter, screen);
    waveSimulation.wavelength = 0.14f;
    waveSimulation.exposure = 1.15f;
    waveSimulation.displayGamma = 0.55f;

    // Registrar bloques opacos para que el raycast bloquee muestras
    waveSimulation.addOpaqueObject(barrierLeft);
    waveSimulation.addOpaqueObject(barrierCenter);
    waveSimulation.addOpaqueObject(barrierRight);

    // Muestras colocadas directamente en los huecos de la barrera.
    // samplesY=1 inicial (2 total); T/G sube/baja de 1 en 1 por rendija: 1, 2, 3, 4...
    waveSimulation.configureDoubleSlitFromBlocks(barrierLeft, barrierCenter, barrierRight, 1, 1);
    waveSimulation.recompute();

    // La textura de interferencia se muestra sobre el objeto screen
    screen->mat->textura = waveSimulation.getTexture();
    screen->mat->usaTextura = true;
    screen->mat->color = { 1.0f, 1.0f, 1.0f, 1.0f };
    screen->mat->ka = 1.0f;
    screen->mat->kd = 0.0f;
    screen->mat->ks = 0.0f;

    // Parte 1: camara en 0,0,3 mirando al cubo en 0,0,0
    Camera* cam = new Camera(
        { 0.0f, 0.0f, 3.0f, 1.0f },  // posicion
        { 0.0f, 0.0f, 0.0f, 1.0f },  // lookAt (el cubo)
        { 0.0f, 1.0f, 0.0f, 0.0f },  // up
        0.01f, 100.0f,                // zNear, zFar
        45.0f * (PI / 180.0f),        // FOV en radianes
        900.0f / 650.0f               // aspect ratio
    );
    // Parte 1: luz en 3,3,3 con Phong (Ia=1, Id/Is activan difusa+especular en el cubo)
    Luz* luz = new Luz({ 3.0f, 3.0f, 3.0f, 1.0f }, { 1, 1, 1, 1 }, 1.0f, 0.5f, 0.3f);

    // Registrar objetos en el render
    barrierCenter->coll->updateCollider(barrierCenter->modelMatrix);
    barrierLeft->coll->updateCollider(barrierLeft->modelMatrix);
    barrierRight->coll->updateCollider(barrierRight->modelMatrix);
    render.setCamera(cam);
    render.luz = luz;
    render.setupObject(source);
    render.setupObject(barrierLeft);
    render.setupObject(barrierCenter);
    render.setupObject(barrierRight);
    render.setupObject(screen);

    std::cout << "PR6 - Doble rendija con muchas muestras y fase\n";
    std::cout << "Flechas: mover camara | Raton: rotar camara\n";
    std::cout << "Q/A: longitud de onda +/-  |  E/D: exposicion +/-  |  R/F: gamma +/-\n";
    std::cout << "T/G: muestras por rendija +/-  |  V: rayos debug  |  ESC: salir\n";
    std::cout << "Muestras generadas: " << waveSimulation.getSamples().size() << "\n";

    render.wave         = &waveSimulation;
    render.waveSource   = source;
    render.waveScreen   = screen;
    render.showDebugRays = true;

    render.mainLoop();

    delete cam;
    delete luz;

    return 0;
}
