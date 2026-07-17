#pragma once
#include "libMath.h"
#include "vertex.h"
#include "common.h"
#include "Shader.h"
#include "Material.h"
#include "Colliders.h"

class Object3D {
public:
    static unsigned int globalIdCounter;

    vector4float position = { 0.0f, 0.0f, 0.0f, 1.0f };
    vector4float rotation = { 0.0f, 0.0f, 0.0f, 0.0f };
    vector4float scale    = { 1.0f, 1.0f, 1.0f, 1.0f };

    int objType = 0;   // tipo de objeto para filtrado de colisiones
    bool active = true; // false -> sera eliminado del sistema en el proximo frame

    matrix4x4float modelMatrix = make_identityf();

    std::vector<vertex_t>     vertexList;
    std::vector<unsigned int> idList;

    unsigned int objectId;
    bool shouldDelete = false;

    Collider* coll = nullptr;

    Shader*   shader = nullptr;
    Material* mat    = new Material();

    Object3D();

    virtual void move(double timeStep);
    void updateModelMatrix();
    void loadFromFile(const char* fileName);
    void buildSphereCollider();
    void computeNormals();
};
