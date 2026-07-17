#include "Render.h"
#include "EventManager.h"
#include <iostream>

using namespace std;

Render::Render(int width, int height) {
    initGL(width, height);
}

Render::~Render() {
    for (auto& pair : bufferObjectList) {
        glDeleteVertexArrays(1, &pair.second.bufferID);
        glDeleteBuffers(1, &pair.second.vertexBufferID);
        glDeleteBuffers(1, &pair.second.indexBufferID);
    }
    glfwTerminate();
}

void Render::initGL(int width, int height) {
    if (glfwInit() != GLFW_TRUE) {
        cout << "ERROR Iniciando GLFW\n";
        return;
    }

    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    this->window = glfwCreateWindow(width, height, "Practica 6 - Colisiones", nullptr, nullptr);
    glfwSetInputMode(this->window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetCursorPos(window, 0, 0);
    glfwMakeContextCurrent(this->window);

    gladLoadGL(glfwGetProcAddress);

    EventManager::initEventManager(this->window);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void Render::setupObject(Object3D* obj) {
    bufferObject_t bolsa{};

    glGenVertexArrays(1, &bolsa.bufferID);
    glGenBuffers(1, &bolsa.vertexBufferID);
    glGenBuffers(1, &bolsa.indexBufferID);

    glBindVertexArray(bolsa.bufferID);

    glBindBuffer(GL_ARRAY_BUFFER, bolsa.vertexBufferID);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertex_t) * obj->vertexList.size(),
        obj->vertexList.data(), GL_STATIC_DRAW);

    if (obj->shader) {
        obj->shader->useProgram();

        GLint posLoc = obj->shader->getAttributeLocation("vPos");
        if (posLoc != -1) {
            glEnableVertexAttribArray(posLoc);
            glVertexAttribPointer(posLoc, 4, GL_FLOAT, GL_FALSE,
                sizeof(vertex_t), (void*)offsetof(vertex_t, posicion));
        }

        GLint colLoc = obj->shader->getAttributeLocation("vColor");
        if (colLoc != -1) {
            glEnableVertexAttribArray(colLoc);
            glVertexAttribPointer(colLoc, 4, GL_FLOAT, GL_FALSE,
                sizeof(vertex_t), (void*)offsetof(vertex_t, color));
        }

        GLint norLoc = obj->shader->getAttributeLocation("vNormal");
        if (norLoc != -1) {
            glEnableVertexAttribArray(norLoc);
            glVertexAttribPointer(norLoc, 4, GL_FLOAT, GL_FALSE,
                sizeof(vertex_t), (void*)offsetof(vertex_t, normal));
        }

        GLint texLoc = obj->shader->getAttributeLocation("vTextureCoords");
        if (texLoc != -1) {
            glEnableVertexAttribArray(texLoc);
            glVertexAttribPointer(texLoc, 4, GL_FLOAT, GL_FALSE,
                sizeof(vertex_t), (void*)offsetof(vertex_t, texturaCoords));
        }
    }

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, bolsa.indexBufferID);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(unsigned int) * obj->idList.size(),
        obj->idList.data(), GL_STATIC_DRAW);

    glBindVertexArray(0);

    bufferObjectList[obj->objectId] = bolsa;
    objectList.push_back(obj);
}

void Render::updateObjects(double deltaTime) {
    if (cam) cam->moveCamera(deltaTime, objectList);
    if (luz) luz->move(deltaTime);
    for (auto& obj : objectList) {
        obj->move(deltaTime);
    }
}

void Render::drawObjects() {
    if (!cam) return;

    for (auto& obj : objectList) {
        if (!obj->shader) continue;

        obj->shader->useProgram();

        auto& bolsa = bufferObjectList[obj->objectId];
        glBindVertexArray(bolsa.bufferID);

        obj->updateModelMatrix();
        matrix4x4float model = obj->modelMatrix;

        matrix4x4float mvp = make_transposed(
            cam->computeProjectionMatrix() * cam->computeViewMatrix() * model
        );
        matrix4x4float M = make_transposed(model);

        GLint mvpLoc = obj->shader->getMVPLocation();
        if (mvpLoc != -1)
            glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, (const GLfloat*)&mvp.matrix);

        GLint mLoc = obj->shader->getUniformLocation("M");
        if (mLoc != -1)
            glUniformMatrix4fv(mLoc, 1, GL_FALSE, (const GLfloat*)&M.matrix);

        if (luz) obj->shader->setLight(luz);
        obj->shader->setMaterial(obj->mat);
        obj->shader->setCamera(cam);

        glDrawElements(GL_TRIANGLES, (GLsizei)obj->idList.size(), GL_UNSIGNED_INT, nullptr);

        glBindVertexArray(0);
    }
}

void Render::removeObject(Object3D* obj) {
    if (bufferObjectList.count(obj->objectId)) {
        bufferObject_t bolsa = bufferObjectList[obj->objectId];
        glDeleteVertexArrays(1, &bolsa.bufferID);
        glDeleteBuffers(1, &bolsa.vertexBufferID);
        glDeleteBuffers(1, &bolsa.indexBufferID);
        bufferObjectList.erase(obj->objectId);
    }
    objectList.erase(remove(objectList.begin(), objectList.end(), obj), objectList.end());
}

void Render::deleteObject(Object3D* obj) {
    removeObject(obj);
    delete obj;
}

std::vector<Object3D*> Render::getCollisions(Object3D* obj, int objType) {
    std::vector<Object3D*> result;
    if (!obj || !obj->coll) return result;
    for (auto& o : objectList) {
        if (o == obj) continue;
        if (o->objType != objType) continue;
        if (!o->coll) continue;
        if (obj->coll->collisionTest(o->coll))
            result.push_back(o);
    }
    return result;
}

void Render::handleWaveInput(double now) {
    const double KEY_COOLDOWN = 0.12;
    if (!wave || (now - lastWaveKeyTime) <= KEY_COOLDOWN) return;

    if      (EventManager::keyMap[GLFW_KEY_Q]) wave->adjustWavelength(+0.005f);
    else if (EventManager::keyMap[GLFW_KEY_A]) wave->adjustWavelength(-0.005f);
    else if (EventManager::keyMap[GLFW_KEY_E]) wave->adjustExposure(+0.05f);
    else if (EventManager::keyMap[GLFW_KEY_D]) wave->adjustExposure(-0.05f);
    else if (EventManager::keyMap[GLFW_KEY_R]) wave->adjustGamma(+0.05f);
    else if (EventManager::keyMap[GLFW_KEY_F]) wave->adjustGamma(-0.05f);
    else if (EventManager::keyMap[GLFW_KEY_T]) wave->adjustSamplesPerSlit(+1);
    else if (EventManager::keyMap[GLFW_KEY_G]) wave->adjustSamplesPerSlit(-1);
    else return;
    lastWaveKeyTime = now;
}

void Render::mainLoop() {
    double lastTime = glfwGetTime();
    double newTime  = 0;
    double deltaTime = 0;

    while (!salir && !glfwWindowShouldClose(window)) {

        EventManager::updateEvents();

        if (EventManager::keyMap[GLFW_KEY_ESCAPE])
            salir = true;

        newTime   = glfwGetTime();
        deltaTime = newTime - lastTime;
        lastTime  = newTime;

        handleWaveInput(newTime);

        if (EventManager::keyMap[GLFW_KEY_V] && !vWasDown) showDebugRays = !showDebugRays;
        vWasDown = EventManager::keyMap[GLFW_KEY_V];

        if (wave && wave->needsRecompute) {
            wave->recompute();
            if (waveScreen) waveScreen->mat->textura = wave->getTexture();
            wave->needsRecompute = false;
            std::cout << "lambda=" << wave->wavelength
                      << " exp=" << wave->exposure
                      << " gamma=" << wave->displayGamma
                      << " muestras_vivas=" << wave->countAliveSamples() << "\n";
        }

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        updateObjects(deltaTime);

        // Eliminar objetos inactivos
        auto it = objectList.begin();
        while (it != objectList.end()) {
            Object3D* obj = *it;
            if (!obj->active || obj->shouldDelete) {
                if (bufferObjectList.count(obj->objectId)) {
                    bufferObject_t bolsa = bufferObjectList[obj->objectId];
                    glDeleteVertexArrays(1, &bolsa.bufferID);
                    glDeleteBuffers(1, &bolsa.vertexBufferID);
                    glDeleteBuffers(1, &bolsa.indexBufferID);
                    bufferObjectList.erase(obj->objectId);
                }
                delete obj;
                it = objectList.erase(it);
            } else {
                ++it;
            }
        }

        drawObjects();

        if (showDebugRays && wave && waveSource)
            drawDebugRays(*wave, cam, waveSource);

        glfwSwapBuffers(window);
    }

    glfwTerminate();
}
