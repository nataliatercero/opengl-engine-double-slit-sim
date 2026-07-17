#include "Camera.h"
#include "Object3D.h"

Camera::Camera(vector4float pos, vector4float lookAt, vector4float up, float zNear, float zFar, float fovy, float aspectRatio)
{
    this->pos = pos;
    this->up = up;
    this->lookAt = lookAt;
    this->zFar = zFar;
    this->zNear = zNear;
    this->fovy = fovy;
    this->aspectRatio = aspectRatio;

    this->forward = normalize(lookAt - pos);
    this->anglePhaseShift = this->getPhaseShift(forward);
    this->rot = this->rot + this->anglePhaseShift;
    this->right = normalize(cross_product(this->forward, this->up));

    // Colisionador de camara: una particula de 0.25x0.25x0.25 en la posicion inicial
    coll = new Sphere();
    particle3D* camParticle = new particle3D;
    camParticle->pos  = pos;
    camParticle->size = { 0.25f, 0.25f, 0.25f, 0.0f };
    coll->addParticle(camParticle);
}

matrix4x4float Camera::computeViewMatrix()
{
    matrix4x4float view = make_identityf();

    vector4float forward = normalize(this->forward);
    vector4float right = normalize(cross_product(forward, this->up));
    vector4float upCamera = normalize(cross_product(right, forward));

    view.rows[0] = { right.x, right.y, right.z, 0 };
    view.rows[1] = { upCamera.x, upCamera.y, upCamera.z, 0 };
    view.rows[2] = { -forward.x, -forward.y, -forward.z, 0 };

    view.matrix[0][3] = -dot_product(right, this->pos);
    view.matrix[1][3] = -dot_product(upCamera, this->pos);
    view.matrix[2][3] = dot_product(forward, this->pos);

    return view;
}

void Camera::moveCamera(double timeStep, std::vector<Object3D*>& objects) {
    float speed = 5.0f * (float)timeStep;
    float sensitivity = 0.1f;

    // Guardar posicion previa antes de mover
    vector4float savedPos = pos;

    if (firstMouse) {
        lastMouseX = EventManager::posMX;
        lastMouseY = EventManager::posMY;
        firstMouse = false;
    }

    float deltaX = (float)(EventManager::posMX - lastMouseX);
    float deltaY = (float)(EventManager::posMY - lastMouseY);
    lastMouseX = EventManager::posMX;
    lastMouseY = EventManager::posMY;

    this->rot.y -= deltaX * sensitivity;
    this->rot.x += deltaY * sensitivity;

    if (this->rot.x > 89.0f)  this->rot.x = 89.0f;
    if (this->rot.x < -89.0f) this->rot.x = -89.0f;

    matrix4x4float rotMatrix = make_rotate(this->rot.x, this->rot.y, this->rot.z);
    this->forward = normalize(rotMatrix * this->lookAtPrime);
    this->right = normalize(cross_product(this->forward, this->up));

    if (EventManager::keyMap[GLFW_KEY_UP]) {
        pos = pos + (forward * speed);
    }
    if (EventManager::keyMap[GLFW_KEY_DOWN]) {
        pos = pos - (forward * speed);
    }
    if (EventManager::keyMap[GLFW_KEY_RIGHT]) {
        pos = pos + (right * speed);
    }
    if (EventManager::keyMap[GLFW_KEY_LEFT]) {
        pos = pos - (right * speed);
    }

    // Actualizar colisionador a la nueva posicion
    if (coll) {
        Sphere* s = static_cast<Sphere*>(coll);
        s->center      = pos;
        s->centerPrime = pos;
    }

    // Detectar colision con objetos de la escena; si la hay, retroceder
    if (coll) {
        for (auto& obj : objects) {
            if (obj && obj->coll && coll->collisionTest(obj->coll)) {
                pos = savedPos;
                Sphere* s = static_cast<Sphere*>(coll);
                s->center      = savedPos;
                s->centerPrime = savedPos;
                break;
            }
        }
    }

    this->lookAt = pos + forward;
}

vector4float Camera::getPhaseShift(vector4float forward)
{
    forward.y = -forward.y;
    vector4float dir = normalize(forward);
    vector4float angleShift = { 0, 0, 0, 0 };
    angleShift.x = asin(dir.y);
    angleShift.y = atan2(dir.x, dir.z);
    angleShift.x *= TO_ANGLE;
    angleShift.y *= TO_ANGLE;
    return angleShift;
}

matrix4x4float Camera::computeProjectionMatrix()
{
    matrix4x4float projMatrix = make_identityf();
    projMatrix.matrix[0][0] = 1.0f / (this->aspectRatio * tan(this->fovy * 0.5f));
    projMatrix.matrix[1][1] = 1.0f / tan(this->fovy * 0.5f);
    projMatrix.matrix[2][2] = -(this->zFar + this->zNear) / (this->zFar - this->zNear);
    projMatrix.matrix[2][3] = 2.0f * this->zFar * this->zNear / (this->zFar - this->zNear);
    projMatrix.matrix[3][2] = -1.0f;
    return projMatrix;
}
