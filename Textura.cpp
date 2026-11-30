#include "Textura.h"


namespace PAG {

    /**
     * Constructor de textura a partir de una ruta de ficheros. Aunque el intercambio sea ineficiente,
     * al colgar de Renderer sólo se hace una vez por textura cargada.
     */
    PAG::Textura::Textura(const std::string& nombre, const std::string& rutaFichero) : ancho(0), alto(0), nombre(nombre) {

        /**
         * CARGA DE FICHERO
         */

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


        /**
         * CARGA EN OPENGL
         */

        _idTextura = -1;
        glGenTextures ( 1, &_idTextura );

        glBindTexture ( GL_TEXTURE_2D, _idTextura );

        // Cómo resolver la minificación. En este caso, le decimos que utilice mipmaps, y que aplique interpolación lineal
        glTexParameteri ( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR );
        // Cómo resolver la magnificación. En este caso, le decimos que utilice mipmaps, y que aplique interpolación lineal
        glTexParameteri ( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR_MIPMAP_LINEAR );
        // Cómo pasar de coordenadas de textura a coordenadas en el espacio de la textura en horizontal
        glTexParameteri ( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT );
        // Cómo pasar de coordenadas de textura a coordenadas en el espacio de la textura en vertical
        glTexParameteri ( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT );
        // Transferimos la información de la imagen. En este caso, la imagen está guardada en std::vector _pixels;
        glTexImage2D ( GL_TEXTURE_2D, 0, GL_RGBA, ancho, alto, 0, GL_RGBA, GL_UNSIGNED_BYTE, (GLvoid*) imagen.data() );

        glGenerateMipmap ( GL_TEXTURE_2D );

        std::cout << "Textura " << nombre << " cargada correctamente" << std::endl;
    }


    /**
     * Destructor de textura (también en OpenGL)
     */
    Textura::~Textura() {

        //Si está cargado en OpenGL, tiene id distinto de -1
        if (_idTextura != -1) {
            glDeleteTextures(1, &_idTextura);
            _idTextura = -1;
        }

        std::cout << "Textura " << nombre << " borrada correctamente" << std::endl;
    }
} // PAG