#include "Texture.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

Texture::Texture(int w, int h, pixel_t color) {
    this->w = w;
    this->h = h;
    glGenTextures(1, &GLId);
    rawImage.resize(w * h);
    for (auto& p : rawImage) p = color;
    updateTexture();
}

Texture::Texture(string fileName) {
    this->fileName = fileName;
    glGenTextures(1, &GLId);
    int numChannels = 0;
    unsigned char* pixels = stbi_load(fileName.c_str(), &w, &h, &numChannels, 4);
    if (pixels) {
        rawImage.resize(w * h);
        std::memcpy(rawImage.data(), pixels, sizeof(pixel_t) * w * h);
        stbi_image_free(pixels);
    } else {
        std::cout << "ERROR: No se pudo cargar textura: " << fileName << std::endl;
        w = 1; h = 1;
        rawImage.push_back({0xFF, 0xFF, 0xFF, 0xFF});
    }
    updateTexture();
}

void Texture::updateTexture() {
    glBindTexture(GL_TEXTURE_2D, GLId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rawImage.data());
}
