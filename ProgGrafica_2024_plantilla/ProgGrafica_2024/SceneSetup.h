#pragma once
#include "Object3D.h"
#include "libMath.h"

// Crea un Object3D a partir de un fichero .frs con material solido sin textura.
Object3D* createCubeObject(vector4float position, vector4float scale,
    vector4float color, int objType, const char* file);

// Proyecta coordenadas de textura UV usando el rango XY local del objeto.
void projectTextureCoordsXY(Object3D* obj);
