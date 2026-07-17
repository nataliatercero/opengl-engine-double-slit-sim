#include "DebugDraw.h"

void drawDebugRays(const WaveSimulation& wave, Camera* cam, Object3D* shaderRef) {
    if (!shaderRef || !shaderRef->shader) return;
    const std::vector<DebugRay>& rays = wave.getDebugRays();
    if (rays.empty()) return;

    // Construir buffer de vertices: dos vertices por rayo (from, to), cada uno con color
    struct DebugVert { vector4float pos; vector4float color; };
    std::vector<DebugVert> verts;
    verts.reserve(rays.size() * 2);

    for (const DebugRay& r : rays) {
        vector4float col = r.blocked
            ? vector4float{ 1.0f, 0.1f, 0.1f, 1.0f }  // rojo = bloqueado
            : vector4float{ 0.2f, 1.0f, 0.3f, 1.0f };  // verde = vivo

        verts.push_back({ r.from, col });
        verts.push_back({ r.to,   col });
    }

    // Crear VAO/VBO temporal
    GLuint vao, vbo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(DebugVert), verts.data(), GL_STREAM_DRAW);

    shaderRef->shader->useProgram();

    // MVP con matrices identidad de modelo (los rayos ya estan en espacio mundo)
    matrix4x4float mvp = make_transposed(cam->computeProjectionMatrix() * cam->computeViewMatrix());
    GLint mvpLoc = shaderRef->shader->getMVPLocation();
    if (mvpLoc != -1)
        glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, (const GLfloat*)&mvp.matrix);

    // Desactivar textura y usar color de vertice
    GLint usaTexLoc = glGetUniformLocation(shaderRef->shader->programID, "usaTextura");
    if (usaTexLoc != -1) glUniform1i(usaTexLoc, 0);

    GLint posLoc = shaderRef->shader->getAttributeLocation("vPos");
    if (posLoc != -1) {
        glEnableVertexAttribArray(posLoc);
        glVertexAttribPointer(posLoc, 4, GL_FLOAT, GL_FALSE,
            sizeof(DebugVert), (void*)offsetof(DebugVert, pos));
    }
    GLint colLoc = shaderRef->shader->getAttributeLocation("vColor");
    if (colLoc != -1) {
        glEnableVertexAttribArray(colLoc);
        glVertexAttribPointer(colLoc, 4, GL_FLOAT, GL_FALSE,
            sizeof(DebugVert), (void*)offsetof(DebugVert, color));
    }

    glDrawArrays(GL_LINES, 0, (GLsizei)verts.size());

    glBindVertexArray(0);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
}
