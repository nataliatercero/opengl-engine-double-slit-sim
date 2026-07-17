#pragma once
#include "common.h"
#include "libMath.h"
#include "Texture.h"

class Material {
public:
    float ka = 1.0f, kd = 1.0f, ks = 1.0f;
    bool usaTextura = false;
    vector4float color = { 1, 1, 1, 1 };
    int shiny = 200;
    float alpha = 1.0f;
    Texture* textura = nullptr;
    Material() {}
};
