//
// Created by rferr on 11/11/2026.
//

#ifndef PRACTICA1_LUZ_H
#define PRACTICA1_LUZ_H

#include <bits/unique_ptr.h>      //Esto de los punteros inteligentes me ha servido para hacer el vector de aplicadores
#include <glm/vec3.hpp>
#include "ShaderProgram.h"
#include <glm/trigonometric.hpp>
#include <glm/glm.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/matrix_clip_space.hpp>


namespace PAG {
    class Luz;

    //Acciones sobre las luces
    enum TipoAccionLuz {
        Anadir_luz,
        Encender_apagar,
        Borrar_luz,
        Cambio_Sombra
    };

    //Propiedades de las luces
    struct PropiedadesLuz {
        glm::vec3 Ia = glm::vec3(0.0f);
        glm::vec3 Id = glm::vec3(0.0f);
        glm::vec3 Is = glm::vec3(0.0f);
        glm::vec3 p = glm::vec3(0.0f);
        glm::vec3 d = glm::vec3(0.0f, 0.0f, 0.0f);
        float gamma = 0.0f;     //ESTO VA EN GRADOS
        float s = 0.0f;
    };

    //Tipos de luz
    enum TipoLuz {
        Luz_Ambiental,
        Luz_Puntual,
        Luz_Direccional,
        Foco_de_Luz,
    };
    constexpr int NUM_TIPOS_LUZ = 4;


    //Aplicación distinta de las luces según su tipo (patrón estrategia)

    class AplicadorLuz {
    public:
        AplicadorLuz () = default;
        virtual ~AplicadorLuz() = default;
        virtual std::string aplicarLuz(const PropiedadesLuz& p,ShaderProgram& sp, glm::mat4 matrizV, bool normalMapping) = 0;

        //Solo lo van a sustituir las luces direccionales y el foco de luz (el resto no hacen nada cuando vienen aquí)
        virtual void crearMapaSombras(Luz* luz, GLsizei anchoMS, GLsizei altoMS) {}
    };



    class LuzAmbiental_Aplicador : public AplicadorLuz {
    public:
        std::string aplicarLuz(const PropiedadesLuz& p,ShaderProgram& sp, glm::mat4 matrizV, bool normalMapping) override;
    };



    class LuzPuntual_Aplicador : public AplicadorLuz {
    public:
        std::string aplicarLuz(const PropiedadesLuz& p,ShaderProgram& sp, glm::mat4 matrizV, bool normalMapping) override;
    };



    class LuzDireccional_Aplicador : public AplicadorLuz {
    public:
        std::string aplicarLuz(const PropiedadesLuz& p,ShaderProgram& sp, glm::mat4 matrizV, bool normalMapping) override;

        void crearMapaSombras (Luz* luz, GLsizei anchoMS, GLsizei altoMS) override;
    };



    class Foco_de_Luz_Aplicador : public AplicadorLuz {
    public:
        std::string aplicarLuz(const PropiedadesLuz& p,ShaderProgram& sp, glm::mat4 matrizV, bool normalMapping) override;

        void crearMapaSombras (Luz* luz, GLsizei anchoMS, GLsizei altoMS) override;
    };



    // CLASE BASE DE LUZ

    class Luz {
    private:
        std::vector<AplicadorLuz*> _aplicadores;

    public:
        std::string _nombre;
        TipoLuz _tipoLuz;
        PropiedadesLuz _propiedades;
        bool _encendida;

        //Sombras
        GLuint *_idTexturaMapaSombras = nullptr;    //Solo tendrán esto asignado los focos y las direccionales
        glm::mat4* mVP = nullptr;

    public:
        Luz(const std::string &nombre, PropiedadesLuz p_iniciales, TipoLuz t_luz);
        ~Luz();

        std::string aplicarLuz(ShaderProgram *sp, glm::mat4 matrizV, bool normalMapping) const;
        void encendida_apagada();

        void crearMapaSombras(GLsizei anchoMS, GLsizei altoMS);
    };

} // PAG

#endif //PRACTICA1_LUZ_H
