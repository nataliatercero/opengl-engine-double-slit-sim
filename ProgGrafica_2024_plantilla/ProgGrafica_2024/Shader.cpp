#include "Shader.h"
#include "Luz.h"
#include "Material.h"
#include "Camera.h"

ShaderProgram::ShaderProgram(string fileName)
{
    this->fileName = fileName;
    std::ifstream f(fileName);
    if (f.is_open()) {
        this->code = std::string(std::istreambuf_iterator<char>(f), {});
    } else {
        std::cout << "ERROR: FICHERO NO ENCONTRADO " <<
            __FILE__ << ":" << __LINE__ << " " << fileName << "\n";
    }

    if (fileName.ends_with(".vertex"))
        this->type = vertex;
    if (fileName.ends_with(".fragment"))
        this->type = fragment;

    this->shaderID = glCreateShader(this->type);

    const char* src[] = { this->code.c_str() };
    glShaderSource(this->shaderID, 1, src, nullptr);
    glCompileShader(this->shaderID);

    ShaderProgram::checkErrors();
}

void ShaderProgram::checkErrors()
{
    GLint fragment_compiled;
    glGetShaderiv(this->shaderID, GL_COMPILE_STATUS, &fragment_compiled);
    if (fragment_compiled != GL_TRUE) {
        GLsizei log_length = 0;
        GLchar message[1024];
        glGetShaderInfoLog(this->shaderID, 1024, &log_length, message);
        std::cout << "ERROR " << fileName << "\n" << message << "\n\n";
    } else {
        this->compiled = true;
    }
}

ShaderProgram::~ShaderProgram()
{
    glDeleteShader(this->shaderID);
}

void Shader::addShaderProgram(string fileName)
{
    ShaderProgram* shPrg = new ShaderProgram(fileName);
    this->programs.push_back(shPrg);
}

void Shader::linkProgram()
{
    this->programID = glCreateProgram();
    for (auto& shPrg : this->programs)
        glAttachShader(this->programID, shPrg->shaderID);
    glLinkProgram(this->programID);

    Shader::checkErrors();
    Shader::readVarList();

    for (auto& shPrg : this->programs) {
        glDetachShader(this->programID, shPrg->shaderID);
        delete shPrg;
    }
}

void Shader::checkErrors()
{
    GLint program_linked;
    glGetProgramiv(this->programID, GL_LINK_STATUS, &program_linked);
    if (program_linked != GL_TRUE) {
        GLsizei log_length = 0;
        GLchar message[1024];
        glGetProgramInfoLog(this->programID, 1024, &log_length, message);
        std::cout << "ERROR " << message << "\n\n";
    } else {
        this->linked = true;
    }
}

void Shader::readVarList()
{
    int numAttributes = 0, numUniforms = 0;
    glGetProgramiv(this->programID, GL_ACTIVE_ATTRIBUTES, &numAttributes);
    for (int i = 0; i < numAttributes; i++) {
        char varName[100];
        int bufSize = 100, length = 0, size = 0;
        GLenum type = -1;
        glGetActiveAttrib(this->programID, (GLuint)i, bufSize, &length, &size, &type, varName);
        varList[std::string(varName)] = glGetAttribLocation(this->programID, varName);
    }
    glGetProgramiv(this->programID, GL_ACTIVE_UNIFORMS, &numUniforms);
    for (int i = 0; i < numUniforms; i++) {
        string varName; varName.resize(100);
        int bufSize = 100, length = 0, size = 0;
        GLenum type = -1;
        glGetActiveUniform(this->programID, (GLuint)i, bufSize, &length, &size, &type, varName.data());
        varName = std::string(varName.c_str());
        if (varName[varName.length() - 1] == ']') {
            std::string arrName = varName.substr(0, varName.find('['));
            for (int j = 0; j < size; j++) {
                std::string arrNameIdx = arrName + "[" + std::to_string(j) + "]";
                varList[arrNameIdx] = glGetUniformLocation(this->programID, arrNameIdx.c_str());
            }
        } else {
            varList[varName] = glGetUniformLocation(this->programID, varName.c_str());
        }
    }
}

void Shader::setMatrix(matrix4x4float m, string matrixName)
{
    auto var = varList.find(matrixName);
    if (var != varList.end())
        glUniformMatrix4fv(var->second, 1, GL_FALSE, (float*)&m.matrix);
    else
        cout << "Variable " << matrixName << " no encontrada\n";
}

void Shader::setAttributeData(string attribName, int count, GLenum dataType, size_t stride, void* offset)
{
    auto var = varList.find(attribName);
    if (var != varList.end()) {
        glEnableVertexAttribArray(var->second);
        glVertexAttribPointer(var->second, count, dataType, GL_FALSE, stride, offset);
    } else {
        cout << "Variable " << attribName << " no encontrada\n";
    }
}

GLint Shader::getAttributeLocation(string varName)
{
    auto var = varList.find(varName);
    if (var != varList.end()) return var->second;
    cout << "Atributo " << varName << " no encontrado\n";
    return -1;
}

GLint Shader::getUniformLocation(string varName)
{
    auto var = varList.find(varName);
    if (var != varList.end()) return var->second;
    cout << "Uniform " << varName << " no encontrado\n";
    return -1;
}

// ---------- Nuevos metodos para iluminacion y material ----------

void Shader::setLight(Luz* luz)
{
    glUniform4f(varList["luz.pos"],   luz->posicion.x, luz->posicion.y, luz->posicion.z, luz->posicion.w);
    glUniform4f(varList["luz.color"], luz->color.x,    luz->color.y,    luz->color.z,    luz->color.w);
    glUniform1f(varList["luz.Ia"],    luz->Ia);
    glUniform1f(varList["luz.Id"],    luz->Id);
    glUniform1f(varList["luz.Is"],    luz->Is);
    glUniform1i(varList["luz.activa"], luz->activa);
}

void Shader::setMaterial(Material* mat)
{
    glUniform4f(varList["material.color"], mat->color.x, mat->color.y, mat->color.z, mat->color.w);
    glUniform1f(varList["material.ka"],    mat->ka);
    glUniform1f(varList["material.kd"],    mat->kd);
    glUniform1f(varList["material.ks"],    mat->ks);
    glUniform1f(varList["material.alpha"], mat->alpha);
    glUniform1i(varList["material.usaTextura"], mat->usaTextura);
    glUniform1i(varList["material.shiny"], mat->shiny);

    if (mat->usaTextura && mat->textura) {
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, mat->textura->GLId);
    }
    glUniform1i(varList["colorTexture"], 1);
}

void Shader::setCamera(Camera* cam)
{
    glUniform4f(varList["camara.posicion"], cam->pos.x, cam->pos.y, cam->pos.z, cam->pos.w);
}
