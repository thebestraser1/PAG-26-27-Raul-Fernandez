//
// Created by rferr on 30/11/2026.
//

#ifndef PRACTICA1_TEXTURA_H
#define PRACTICA1_TEXTURA_H
#include "lodepng.h"
#include <stdexcept>
#include <string>
#include <vector>


namespace PAG {
    class Textura {
    private:
        std::vector<unsigned char> imagen; // Los píxeles de la imagen
        unsigned ancho;
        unsigned alto;

    public:
        Textura(const std::string& rutaFichero);
        unsigned getAncho() const;
        unsigned getAlto() const;
        std::vector<unsigned char> & getImagen();
        ~Textura() = default;
    };
} // PAG

#endif //PRACTICA1_TEXTURA_H
