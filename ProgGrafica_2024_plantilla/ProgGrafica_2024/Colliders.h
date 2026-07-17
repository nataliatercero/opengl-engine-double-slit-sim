#pragma once
#include "libMath.h"
#include "common.h"

struct particle3D {
    vector4float pos;
    vector4float size;
};

class Collider {
public:
    std::vector<particle3D*> particleList;
    vector4float maxBound = { -1e6f, -1e6f, -1e6f, 0.0f };
    vector4float minBound = { 1e6f,  1e6f,  1e6f, 0.0f };

    virtual ~Collider() {}
    virtual bool collisionTest(Collider* coll) = 0;
    virtual void addParticle(particle3D* p) = 0;
    virtual void updateCollider(matrix4x4float mat) = 0;
};

class Sphere : public Collider {
public:
    float radius = 0.0f;
    vector4float center = { 0.0f, 0.0f, 0.0f, 1.0f };
    vector4float centerPrime = { 0.0f, 0.0f, 0.0f, 1.0f };

    bool collisionTest(Collider* coll) override;
    void addParticle(particle3D* p) override;
    void updateCollider(matrix4x4float mat) override;
};

class BoxCollider : public Collider {
public:
    vector4float minCorner = { 1e6f,  1e6f,  1e6f, 1.0f };
    vector4float maxCorner = { -1e6f, -1e6f, -1e6f, 1.0f };
    vector4float center = { 0.0f,  0.0f,  0.0f, 1.0f };

    bool collisionTest(Collider* coll) override;
    void addParticle(particle3D* p) override;
    void updateCollider(matrix4x4float mat) override;
};

struct colliderNode {
    Collider* bv = nullptr;
    colliderNode* sons[2] = { nullptr, nullptr };
};

template <class TypeCollider>
class ColliderTree {
public:
    colliderNode* root = nullptr;

    ColliderTree(colliderNode* r = nullptr) : root(r) {}

    static bool collisionTest(colliderNode* a, colliderNode* b) {
        if (!a || !b || !a->bv || !b->bv) return false;
        if (a->bv->collisionTest(b->bv)) {
            if (a->sons[0] || a->sons[1] || b->sons[0] || b->sons[1]) {
                bool hit = false;
                if (a->sons[0] && b->sons[0]) {
                    for (int i = 0; i < 2; i++)
                        for (int j = 0; j < 2; j++)
                            if (a->sons[i] && b->sons[j])
                                hit |= collisionTest(a->sons[i], b->sons[j]);
                }
                else if (!a->sons[0]) {
                    for (int j = 0; j < 2; j++)
                        if (b->sons[j])
                            hit |= collisionTest(a, b->sons[j]);
                }
                else {
                    for (int i = 0; i < 2; i++)
                        if (a->sons[i])
                            hit |= collisionTest(a->sons[i], b);
                }
                return hit;
            }
            return true;
        }
        return false;
    }

    static void subdivide(colliderNode* node) {
        if (!node || !node->bv || node->bv->particleList.size() <= 1) return;

        colliderNode* n1 = new colliderNode;
        colliderNode* n2 = new colliderNode;
        n1->bv = new TypeCollider();
        n2->bv = new TypeCollider();
        n1->sons[0] = n1->sons[1] = nullptr;
        n2->sons[0] = n2->sons[1] = nullptr;

        vector4float c = ((TypeCollider*)node->bv)->center;
        for (auto& p : node->bv->particleList) {
            if (p->size.x >= p->size.y && p->size.x >= p->size.z)
                (p->pos.x < c.x ? n1 : n2)->bv->addParticle(p);
            else if (p->size.y >= p->size.x && p->size.y >= p->size.z)
                (p->pos.y < c.y ? n1 : n2)->bv->addParticle(p);
            else
                (p->pos.z < c.z ? n1 : n2)->bv->addParticle(p);
        }

        if (!n1->bv->particleList.empty() && !n2->bv->particleList.empty()) {
            node->sons[0] = n1;
            node->sons[1] = n2;
            subdivide(n1);
            subdivide(n2);
        }
        else {
            delete n1->bv; delete n1;
            delete n2->bv; delete n2;
            node->sons[0] = node->sons[1] = nullptr;
        }
    }

    static void updateTree(colliderNode* root, matrix4x4float mat) {
        if (!root) return;
        root->bv->updateCollider(mat);
        if (root->sons[0]) {
            updateTree(root->sons[0], mat);
            updateTree(root->sons[1], mat);
        }
    }
};

// Slab method ray-AABB. Devuelve true si el rayo (origin + t*dir) toca box en t ∈ [tMin, tMax].
// 'dir' debe estar normalizado. Usa tMin > 0 para evitar auto-interseccion en el origen.
bool rayIntersectsBox(vector4float origin, vector4float dir,
                      float tMin, float tMax,
                      const BoxCollider* box);


