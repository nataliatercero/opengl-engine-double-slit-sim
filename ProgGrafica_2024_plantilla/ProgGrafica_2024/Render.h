#pragma once
#include "Object3D.h"
#include "Camera.h"
#include "Luz.h"
#include "WaveSimulation.h"
#include "DebugDraw.h"

class Render {
public:
    typedef struct {
        unsigned int bufferID;
        unsigned int vertexBufferID;
        unsigned int indexBufferID;
    } bufferObject_t;

    GLFWwindow* window = nullptr;
    Camera* cam = nullptr;
    Luz*    luz = nullptr;
    std::vector<Object3D*> objectList;
    std::map<unsigned int, bufferObject_t> bufferObjectList;
    bool salir = false;

    WaveSimulation* wave       = nullptr;
    Object3D*       waveSource = nullptr;
    Object3D*       waveScreen = nullptr;
    bool            showDebugRays = false;

    Render(int width, int height);
    ~Render();

    void initGL(int width, int height);
    void setupObject(Object3D* obj);
    void updateObjects(double timeStep);
    void drawObjects();
    void mainLoop();

    // Obtiene todos los objetos de tipo objType que colisionen con obj
    std::vector<Object3D*> getCollisions(Object3D* obj, int objType);

    // Elimina un objeto del sistema liberando su memoria
    void deleteObject(Object3D* obj);

    void setCamera(Camera* c) { cam = c; }

private:
    void removeObject(Object3D* obj);
    void handleWaveInput(double now);
    double lastWaveKeyTime = 0.0;
    bool   vWasDown        = false;
};
