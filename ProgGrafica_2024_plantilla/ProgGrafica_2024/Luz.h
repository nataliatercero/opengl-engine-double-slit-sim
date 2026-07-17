#pragma once
#include "common.h"
#include "libMath.h"

class Luz {
public:
    vector4float posicion = { 0, 0, 0, 1 };
    float Ia = 0.2f, Id = 0.3f, Is = 1.0f;
    vector4float color = { 1, 1, 1, 1 };
    bool activa = true;

    Luz(vector4float pos, vector4float color = { 1, 1, 1, 1 },
        float Ia = 0.2f, float Id = 0.3f, float Is = 1.0f);

    void move(double timeStep);
};
