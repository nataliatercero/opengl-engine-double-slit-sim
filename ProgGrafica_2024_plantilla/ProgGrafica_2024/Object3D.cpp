#include "Object3D.h"
#include <sstream>
#include <algorithm>

unsigned int Object3D::globalIdCounter = 0;

Object3D::Object3D() {
    objectId = globalIdCounter++;
}

void Object3D::move(double timeStep) {
    updateModelMatrix();
    if (coll) coll->updateCollider(modelMatrix);
}

void Object3D::updateModelMatrix() {
    modelMatrix = make_traslate(position.x, position.y, position.z) *
        make_rotate(rotation.x, rotation.y, rotation.z) *
        make_scale(scale.x, scale.y, scale.z);
}

void Object3D::computeNormals() {
    for (auto& v : vertexList)
        v.normal = { 0, 0, 0, 0 };

    for (size_t i = 0; i + 2 < idList.size(); i += 3) {
        unsigned int v1 = idList[i], v2 = idList[i + 1], v3 = idList[i + 2];
        vector4float arista1 = normalize(vertexList[v2].posicion - vertexList[v1].posicion);
        vector4float arista2 = normalize(vertexList[v3].posicion - vertexList[v1].posicion);
        vector4float normal = cross_product(arista1, arista2);
        vertexList[v1].normal = vertexList[v1].normal + normal;
        vertexList[v2].normal = vertexList[v2].normal + normal;
        vertexList[v3].normal = vertexList[v3].normal + normal;
    }

    for (auto& v : vertexList) {
        if (v.normal.x != 0 || v.normal.y != 0 || v.normal.z != 0)
            v.normal = normalize(v.normal);
    }
}

void Object3D::loadFromFile(const char* fileName) {
    std::ifstream file(fileName);
    if (!file.is_open()) {
        std::cerr << "ERROR: No se pudo abrir: " << fileName << std::endl;
        return;
    }

    auto trim = [](std::string& s) {
        size_t a = s.find_first_not_of(" \t\"");
        size_t b = s.find_last_not_of(" \t\"");
        if (a == std::string::npos) { s = ""; return; }
        s = s.substr(a, b - a + 1);
    };

    // PRIMERA PASADA: leer configuracion key=value
    std::string shaderVertexFile   = "data/shader.vertex";
    std::string shaderFragmentFile = "data/shader.fragment";
    std::string vertPosName        = "vPos";
    std::string vertColorName      = "vColor";
    std::string mvpName            = "MVP";
    std::string textureFile        = "";
    float kaVal    = 1.0f, kdVal = 1.0f, ksVal = 1.0f;
    int   shinyVal = 200;
    float alphaVal = 1.0f;
    vector4float colorVal = { 1, 1, 1, 1 };

    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = line.substr(0, eq);
        std::string val = line.substr(eq + 1);
        trim(key); trim(val);

        if      (key == "shaderVertex")      shaderVertexFile   = val;
        else if (key == "shaderFragment")    shaderFragmentFile = val;
        else if (key == "attributeVertPos")  vertPosName        = val;
        else if (key == "attributeVertColor")vertColorName      = val;
        else if (key == "uniformMVP")        mvpName            = val;
        else if (key == "textura")           textureFile        = val;
        else if (key == "ka")                kaVal    = std::stof(val);
        else if (key == "kd")                kdVal    = std::stof(val);
        else if (key == "ks")                ksVal    = std::stof(val);
        else if (key == "shiny")             shinyVal = std::stoi(val);
        else if (key == "alpha")             alphaVal = std::stof(val);
        else if (key == "color") {
            std::istringstream ss(val);
            ss >> colorVal.r >> colorVal.g >> colorVal.b >> colorVal.a;
        }
    }

    // SEGUNDA PASADA: leer geometria
    file.clear();
    file.seekg(0);

    auto nextLine = [&](std::string& line) -> bool {
        while (std::getline(file, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty()) continue;
            if ((unsigned char)line[0] == 0xE2) continue;
            if (line.find('=') != std::string::npos) continue;
            size_t first = line.find_first_not_of(" \t");
            if (first == std::string::npos) continue;
            line = line.substr(first);
            return true;
        }
        return false;
    };

    auto parseFloats = [](const std::string& s) -> std::vector<float> {
        std::vector<float> data;
        std::istringstream ss(s);
        while (!ss.eof()) {
            float d = 0;
            ss >> d;
            if (ss.fail()) break;
            data.push_back(d);
        }
        return data;
    };

    vertexList.clear();
    idList.clear();

    // --- Vertices ---
    if (!nextLine(line)) return;
    int numVertices = std::stoi(line);
    vertexList.resize(numVertices);
    for (int i = 0; i < numVertices; i++) {
        if (!nextLine(line)) break;
        std::istringstream ss(line);
        ss >> vertexList[i].posicion.x >> vertexList[i].posicion.y >> vertexList[i].posicion.z;
        vertexList[i].posicion.w = 1.0f;
        vertexList[i].color = { 1, 1, 1, 1 };
    }

    // --- Caras (indices) ---
    if (!nextLine(line)) return;
    int numFaces = std::stoi(line);
    idList.resize(numFaces * 3);
    for (int i = 0; i < numFaces; i++) {
        if (!nextLine(line)) break;
        std::istringstream ss(line);
        ss >> idList[i * 3] >> idList[i * 3 + 1] >> idList[i * 3 + 2];
    }

    // --- Colores ---
    if (!nextLine(line)) return;
    int numColors = std::stoi(line);
    for (int i = 0; i < numColors; i++) {
        if (!nextLine(line)) break;
        auto data = parseFloats(line);
        if ((int)data.size() < 4) continue;
        int numIds = (int)data.size() - 4;
        vector4float col = { data[numIds], data[numIds + 1], data[numIds + 2], data[numIds + 3] };
        for (int j = 0; j < numIds; j++) {
            int idx = (int)data[j];
            if (idx >= 0 && idx < (int)vertexList.size())
                vertexList[idx].color = col;
        }
    }

    // --- Normales ---
    if (!nextLine(line)) return;
    int numNormals = std::stoi(line);
    for (int i = 0; i < numNormals; i++) {
        if (!nextLine(line)) break;
        auto data = parseFloats(line);
        if ((int)data.size() < 4) continue;
        int numIds = (int)data.size() - 4;
        vector4float normal = { data[numIds], data[numIds + 1], data[numIds + 2], data[numIds + 3] };
        for (int j = 0; j < numIds; j++) {
            int idx = (int)data[j];
            if (idx >= 0 && idx < (int)vertexList.size())
                vertexList[idx].normal = normal;
        }
    }

    // --- Coordenadas de textura ---
    if (!nextLine(line)) return;
    int numTC = std::stoi(line);
    for (int i = 0; i < numTC; i++) {
        if (!nextLine(line)) break;
        auto data = parseFloats(line);
        if ((int)data.size() < 3) continue;
        int numIds = (int)data.size() - 2;
        float u = data[numIds], v = data[numIds + 1];
        for (int j = 0; j < numIds; j++) {
            int idx = (int)data[j];
            if (idx >= 0 && idx < (int)vertexList.size()) {
                vertexList[idx].texturaCoords.x = u;
                vertexList[idx].texturaCoords.y = v;
            }
        }
    }

    file.close();

    // Crear y linkar shader
    shader = new Shader();
    shader->addShaderProgram(shaderVertexFile);
    shader->addShaderProgram(shaderFragmentFile);
    shader->linkProgram();
    shader->mvpName       = mvpName;
    shader->vertPosName   = vertPosName;
    shader->vertColorName = vertColorName;

    // Inicializar material
    mat->ka    = kaVal;
    mat->kd    = kdVal;
    mat->ks    = ksVal;
    mat->shiny = shinyVal;
    mat->alpha = alphaVal;
    mat->color = colorVal;
    if (!textureFile.empty()) {
        mat->textura    = new Texture(textureFile);
        mat->usaTextura = true;
    }

    // Crear colisionador de caja a partir de la geometria cargada
    // Una particula por triangulo
    if (!idList.empty()) {
        coll = new BoxCollider();
        for (size_t i = 0; i + 2 < idList.size(); i += 3) {
            const auto& v0 = vertexList[idList[i]].posicion;
            const auto& v1 = vertexList[idList[i + 1]].posicion;
            const auto& v2 = vertexList[idList[i + 2]].posicion;

            particle3D* p = new particle3D;
            p->pos.x = (v0.x + v1.x + v2.x) / 3.0f;
            p->pos.y = (v0.y + v1.y + v2.y) / 3.0f;
            p->pos.z = (v0.z + v1.z + v2.z) / 3.0f;
            p->pos.w = 1.0f;

            float minX = std::min({ v0.x, v1.x, v2.x });
            float maxX = std::max({ v0.x, v1.x, v2.x });
            float minY = std::min({ v0.y, v1.y, v2.y });
            float maxY = std::max({ v0.y, v1.y, v2.y });
            float minZ = std::min({ v0.z, v1.z, v2.z });
            float maxZ = std::max({ v0.z, v1.z, v2.z });
            p->size = { maxX - minX, maxY - minY, maxZ - minZ, 0.0f };

            coll->addParticle(p);
        }
        // Inicializar con la posicion actual del objeto
        updateModelMatrix();
        coll->updateCollider(modelMatrix);
    }
}

void Object3D::buildSphereCollider() {
    if (coll) { delete coll; coll = nullptr; }
    if (idList.empty()) return;

    Sphere* sphere = new Sphere();
    for (size_t i = 0; i + 2 < idList.size(); i += 3) {
        const auto& v0 = vertexList[idList[i]].posicion;
        const auto& v1 = vertexList[idList[i + 1]].posicion;
        const auto& v2 = vertexList[idList[i + 2]].posicion;

        particle3D* p = new particle3D;
        p->pos = { (v0.x + v1.x + v2.x) / 3.0f,
                   (v0.y + v1.y + v2.y) / 3.0f,
                   (v0.z + v1.z + v2.z) / 3.0f, 1.0f };
        p->size = {
            std::max({ v0.x, v1.x, v2.x }) - std::min({ v0.x, v1.x, v2.x }),
            std::max({ v0.y, v1.y, v2.y }) - std::min({ v0.y, v1.y, v2.y }),
            std::max({ v0.z, v1.z, v2.z }) - std::min({ v0.z, v1.z, v2.z }),
            0.0f
        };
        sphere->addParticle(p);
    }
    coll = sphere;
    coll->updateCollider(modelMatrix);
}
