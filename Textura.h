//
// Created by rferr on 30/11/2026.
//

#ifndef PRACTICA1_TEXTURA_H
#define PRACTICA1_TEXTURA_H
#include "glad/glad.h"
#include "lodepng.h"
#include <stdexcept>
#include <iostream>
#include <string>
#include <vector>


namespace PAG {
    class Textura {
    public:
        std::string nombre;
        GLuint _idTextura;
    private:
        std::vector<unsigned char> imagen; // Los píxeles de la imagen
        unsigned ancho;
        unsigned alto;

    public:
        Textura(const std::string& nombre, const std::string &rutaFichero);

        ~Textura();
    };
} // PAG

#endif //PRACTICA1_TEXTURA_H
