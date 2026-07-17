#pragma once
#include "common.h"
#include "libMath.h"

// Declaraciones anticipadas para evitar includes circulares
class Luz;
class Camera;
class Material;

using namespace std;

class ShaderProgram {
public:
    typedef enum {
        vertex   = GL_VERTEX_SHADER,
        fragment = GL_FRAGMENT_SHADER,
        error    = -1,
    } ProgramType;

    string fileName = "";
    string code     = "";
    ProgramType type = error;
    unsigned int shaderID = -1;
    bool compiled = false;

    ShaderProgram(string fileName);
    void checkErrors();
    ~ShaderProgram();
};

class Shader {
public:
    unsigned int programID = ShaderProgram::error;
    vector<ShaderProgram*> programs;
    map<string, unsigned int> varList;
    bool linked = false;

    // Nombres de variables segun su rol
    string vertPosName   = "";
    string vertColorName = "";
    string mvpName       = "";

    Shader() {}
    void addShaderProgram(string fileName);
    void linkProgram();
    void checkErrors();
    void useProgram() { glUseProgram(programID); }
    void readVarList();
    void setMatrix(matrix4x4float m, string matrixName);
    void setAttributeData(string attribName, int count, GLenum dataType, size_t stride, void* offset);

    GLint getAttributeLocation(string varName);
    GLint getUniformLocation(string varName);
    GLint getVertPosLocation()   { return getAttributeLocation(vertPosName); }
    GLint getVertColorLocation() { return getAttributeLocation(vertColorName); }
    GLint getMVPLocation()       { return getUniformLocation(mvpName); }

    void setLight(Luz* luz);
    void setMaterial(Material* mat);
    void setCamera(Camera* cam);
};
