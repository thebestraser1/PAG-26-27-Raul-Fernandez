#include "Textura.h"


namespace PAG {

    /**
     * Constructor de textura a partir de una ruta de ficheros. Aunque el intercambio sea ineficiente,
     * al colgar de Renderer sólo se hace una vez por textura cargada.
     */
    PAG::Textura::Textura(const std::string& rutaFichero) : ancho(0), alto(0) {

        unsigned error = lodepng::decode (imagen, ancho, alto, rutaFichero);

        if (error)
        {
            std::string mensaje = rutaFichero + " no se pudo cargar";
            throw std::runtime_error ( mensaje );
        }


        // La textura se carga del revés, así que vamos a darle la vuelta
        unsigned char *imgPtr = &imagen[0];
        int numeroDeComponentesDeColor = 4;
        int incrementoAncho = ancho * numeroDeComponentesDeColor; // Ancho en bytes
        unsigned char* top = nullptr;
        unsigned char* bot = nullptr;
        unsigned char temp = 0;

        for (int i = 0; i < alto / 2; i++)
        { top = imgPtr + i * incrementoAncho;
            bot = imgPtr + (alto - i - 1) * incrementoAncho;
            for (int j = 0; j < incrementoAncho; j++)
            { temp = *top;
                *top = *bot;
                *bot = temp;
                ++top;
                ++bot;
            }
        }
    }


    /**
     * GETTERS
     */

    unsigned PAG::Textura::getAncho() const {
        return ancho;
    }

    unsigned PAG::Textura::getAlto() const{
        return alto;
    }

    std::vector<unsigned char> & Textura::getImagen() {
        return imagen;
    }
} // PAG