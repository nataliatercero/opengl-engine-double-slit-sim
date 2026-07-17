#include "SceneSetup.h"

Object3D* createCubeObject(vector4float position, vector4float scale,
    vector4float color, int objType, const char* file) {

    Object3D* obj = new Object3D();
    obj->loadFromFile(file);
    obj->position = position;
    obj->scale = scale;
    obj->objType = objType;

    obj->mat->usaTextura = false;
    obj->mat->color = color;
    obj->mat->ka = 0.7f;
    obj->mat->kd = 0.4f;
    obj->mat->ks = 0.1f;
    obj->mat->alpha = color.a;

    obj->updateModelMatrix();
    if (obj->coll) {
        obj->coll->updateCollider(obj->modelMatrix);
    }

    return obj;
}

void projectTextureCoordsXY(Object3D* obj) {
    if (!obj || obj->vertexList.empty()) return;

    float minX = obj->vertexList[0].posicion.x;
    float maxX = obj->vertexList[0].posicion.x;
    float minY = obj->vertexList[0].posicion.y;
    float maxY = obj->vertexList[0].posicion.y;

    for (const vertex_t& vertex : obj->vertexList) {
        if (vertex.posicion.x < minX) minX = vertex.posicion.x;
        if (vertex.posicion.x > maxX) maxX = vertex.posicion.x;
        if (vertex.posicion.y < minY) minY = vertex.posicion.y;
        if (vertex.posicion.y > maxY) maxY = vertex.posicion.y;
    }

    float width = maxX - minX;
    float height = maxY - minY;
    if (width <= 0.0001f) width = 1.0f;
    if (height <= 0.0001f) height = 1.0f;

    for (vertex_t& vertex : obj->vertexList) {
        float u = (vertex.posicion.x - minX) / width;
        float v = (vertex.posicion.y - minY) / height;
        vertex.texturaCoords = { u, v, 0.0f, 0.0f };
    }
}
