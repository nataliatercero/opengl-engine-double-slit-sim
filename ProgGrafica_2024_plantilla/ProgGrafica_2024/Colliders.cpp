#include "Colliders.h"
#include <cmath>
#include <algorithm>

static inline float sphereLen3(vector4float v) {
    return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}

static inline float clampColliderFloat(float value, float minValue, float maxValue) {
    if (value < minValue) return minValue;
    if (value > maxValue) return maxValue;
    return value;
}

static inline bool boxBoxCollision(const BoxCollider* a, const BoxCollider* b) {
    return
        a->minCorner.x <= b->maxCorner.x && a->maxCorner.x >= b->minCorner.x &&
        a->minCorner.y <= b->maxCorner.y && a->maxCorner.y >= b->minCorner.y &&
        a->minCorner.z <= b->maxCorner.z && a->maxCorner.z >= b->minCorner.z;
}

static inline bool sphereBoxCollision(const Sphere* sphere, const BoxCollider* box) {
    float closestX = clampColliderFloat(sphere->center.x, box->minCorner.x, box->maxCorner.x);
    float closestY = clampColliderFloat(sphere->center.y, box->minCorner.y, box->maxCorner.y);
    float closestZ = clampColliderFloat(sphere->center.z, box->minCorner.z, box->maxCorner.z);

    float dx = sphere->center.x - closestX;
    float dy = sphere->center.y - closestY;
    float dz = sphere->center.z - closestZ;

    return dx * dx + dy * dy + dz * dz < sphere->radius * sphere->radius;
}

bool Sphere::collisionTest(Collider* coll) {
    if (Sphere* other = dynamic_cast<Sphere*>(coll)) {
        float dx = center.x - other->center.x;
        float dy = center.y - other->center.y;
        float dz = center.z - other->center.z;
        return sqrtf(dx * dx + dy * dy + dz * dz) < (radius + other->radius);
    }

    if (BoxCollider* box = dynamic_cast<BoxCollider*>(coll)) {
        return sphereBoxCollision(this, box);
    }

    return false;
}

void Sphere::addParticle(particle3D* p) {
    particleList.push_back(p);

    maxBound.x = std::fmaxf(maxBound.x, p->pos.x + p->size.x * 0.5f);
    maxBound.y = std::fmaxf(maxBound.y, p->pos.y + p->size.y * 0.5f);
    maxBound.z = std::fmaxf(maxBound.z, p->pos.z + p->size.z * 0.5f);
    minBound.x = std::fminf(minBound.x, p->pos.x - p->size.x * 0.5f);
    minBound.y = std::fminf(minBound.y, p->pos.y - p->size.y * 0.5f);
    minBound.z = std::fminf(minBound.z, p->pos.z - p->size.z * 0.5f);

    vector4float diag = {
        maxBound.x - minBound.x,
        maxBound.y - minBound.y,
        maxBound.z - minBound.z,
        0.0f
    };
    radius = sphereLen3(diag) * 0.5f;
    centerPrime = center = {
        minBound.x + diag.x * 0.5f,
        minBound.y + diag.y * 0.5f,
        minBound.z + diag.z * 0.5f,
        1.0f
    };
}

// Aplica la matriz de modelo al centro (en espacio local) para obtener el centro en mundo.
// El radio se recalcula con el diagonal transformado para cubrir escalados.
void Sphere::updateCollider(matrix4x4float mat) {
    center = mat * centerPrime;
    vector4float newMax = mat * maxBound;  // maxBound tiene w=0 -> solo rot+escala
    vector4float newMin = mat * minBound;
    vector4float diag = {
        newMax.x - newMin.x,
        newMax.y - newMin.y,
        newMax.z - newMin.z,
        0.0f
    };
    radius = sphereLen3(diag) * 0.5f;
}

bool BoxCollider::collisionTest(Collider* coll) {
    if (BoxCollider* other = dynamic_cast<BoxCollider*>(coll)) {
        return boxBoxCollision(this, other);
    }

    if (Sphere* sphere = dynamic_cast<Sphere*>(coll)) {
        return sphereBoxCollision(sphere, this);
    }

    return false;
}

void BoxCollider::addParticle(particle3D* p) {
    particleList.push_back(p);

    maxBound.x = std::fmaxf(maxBound.x, p->pos.x + p->size.x * 0.5f);
    maxBound.y = std::fmaxf(maxBound.y, p->pos.y + p->size.y * 0.5f);
    maxBound.z = std::fmaxf(maxBound.z, p->pos.z + p->size.z * 0.5f);
    minBound.x = std::fminf(minBound.x, p->pos.x - p->size.x * 0.5f);
    minBound.y = std::fminf(minBound.y, p->pos.y - p->size.y * 0.5f);
    minBound.z = std::fminf(minBound.z, p->pos.z - p->size.z * 0.5f);

    minBound.w = 1.0f;
    maxBound.w = 1.0f;
    minCorner = minBound;
    maxCorner = maxBound;
    center = {
        (minCorner.x + maxCorner.x) * 0.5f,
        (minCorner.y + maxCorner.y) * 0.5f,
        (minCorner.z + maxCorner.z) * 0.5f,
        1.0f
    };
}

bool rayIntersectsBox(vector4float origin, vector4float dir,
                      float tMin, float tMax,
                      const BoxCollider* box) {
    float tNear = tMin;
    float tFar  = tMax;

    auto checkSlab = [](float o, float d, float bMin, float bMax,
                        float& tN, float& tF) -> bool {
        if (std::abs(d) < 1e-8f) {
            return (o >= bMin && o <= bMax);
        }
        float t1 = (bMin - o) / d;
        float t2 = (bMax - o) / d;
        if (t1 > t2) std::swap(t1, t2);
        tN = std::max(tN, t1);
        tF = std::min(tF, t2);
        return tN <= tF;
    };

    if (!checkSlab(origin.x, dir.x, box->minCorner.x, box->maxCorner.x, tNear, tFar)) return false;
    if (!checkSlab(origin.y, dir.y, box->minCorner.y, box->maxCorner.y, tNear, tFar)) return false;
    if (!checkSlab(origin.z, dir.z, box->minCorner.z, box->maxCorner.z, tNear, tFar)) return false;

    return tFar >= tMin;
}

void BoxCollider::updateCollider(matrix4x4float mat) {
    vector4float corners[8] = {
        { minBound.x, minBound.y, minBound.z, 1.0f },
        { maxBound.x, minBound.y, minBound.z, 1.0f },
        { minBound.x, maxBound.y, minBound.z, 1.0f },
        { maxBound.x, maxBound.y, minBound.z, 1.0f },
        { minBound.x, minBound.y, maxBound.z, 1.0f },
        { maxBound.x, minBound.y, maxBound.z, 1.0f },
        { minBound.x, maxBound.y, maxBound.z, 1.0f },
        { maxBound.x, maxBound.y, maxBound.z, 1.0f }
    };

    vector4float transformed = mat * corners[0];
    minCorner = transformed;
    maxCorner = transformed;

    for (int i = 1; i < 8; ++i) {
        transformed = mat * corners[i];

        minCorner.x = std::fminf(minCorner.x, transformed.x);
        minCorner.y = std::fminf(minCorner.y, transformed.y);
        minCorner.z = std::fminf(minCorner.z, transformed.z);
        maxCorner.x = std::fmaxf(maxCorner.x, transformed.x);
        maxCorner.y = std::fmaxf(maxCorner.y, transformed.y);
        maxCorner.z = std::fmaxf(maxCorner.z, transformed.z);
    }

    minCorner.w = 1.0f;
    maxCorner.w = 1.0f;
    center = {
        (minCorner.x + maxCorner.x) * 0.5f,
        (minCorner.y + maxCorner.y) * 0.5f,
        (minCorner.z + maxCorner.z) * 0.5f,
        1.0f
    };
}
