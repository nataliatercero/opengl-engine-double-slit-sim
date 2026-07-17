#pragma once
#include "common.h"
#include "libMath.h"
#include "EventManager.h"
#include "Colliders.h"

class Object3D;

using namespace std;

class Camera {
public:
    vector4float pos;
    vector4float rot = { 0, 0, 0, 0 };
    vector4float lookAt;
    vector4float lookAtPrime = { 0, 0, 1, 1 };
    vector4float forward, right, up;
    float zNear, zFar, fovy, aspectRatio;
    float yaw = -90.0f;
    float pitch = 0.0f;
    double lastMouseX = 0, lastMouseY = 0;
    bool firstMouse = true;
    vector4float anglePhaseShift;

    Collider* coll = nullptr; // esfera colisionadora de la camara

    Camera(vector4float pos, vector4float lookAt, vector4float up, float zNear, float zFar, float fovy, float aspectRatio);
    matrix4x4float computeViewMatrix();
    matrix4x4float computeProjectionMatrix();
    void moveCamera(double timeStep, std::vector<Object3D*>& objects);
    vector4float getPhaseShift(vector4float forward);
};
