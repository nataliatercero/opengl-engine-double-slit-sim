#pragma once
#include "WaveSimulation.h"
#include "Camera.h"

// Dibuja los DebugRays de la simulacion como GL_LINES usando el shader de un objeto de referencia.
// Rayos bloqueados en rojo, rayos vivos en verde.
void drawDebugRays(const WaveSimulation& wave, Camera* cam, Object3D* shaderRef);
