//
// Created by rferr on 14/10/2026.
//

#ifndef PRACTICA1_MODELO_H
#define PRACTICA1_MODELO_H

#include <vector>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "Material.h"
#include "Textura.h"
#include "ShaderProgram.h"

namespace PAG {

    enum TipoAccionModelo {
        Traslacion_modelo,
        RotacionX_modelo,
        RotacionY_modelo,
        RotacionZ_modelo,
        Escalado_modelo,
        Borrar_modelo,
    };


    //TEXTURA = 2, RELLENOS = 1, ALAMBRE = 0
    enum ModoVisualizacion {
        MODELOS_ALAMBRE,
        MODELOS_RELLENOS,
        MODELOS_CON_TEXTURA,
        MODELOS_CON_TEXTURA_Y_NM
    };


    class Modelo {

    private:

        GLuint idVAO = 0; // Identificador del vertex array object
        GLuint idVBO_posiciones = 0; // Identificador del vertex buffer object de posiciones
        GLuint idVBO_normales = 0; // Identificador del vertex buffer object de colores
        GLuint idVBO_textura = 0; // Identificador de la textura
        GLuint idVBO_tangentes = 0; // Identificador de las tangentes
        GLuint idVBO_bitangentes = 0; // Identificador de las bitangentes
        GLuint idIBO = 0; // Identificador del index buffer object

        std::vector<glm::vec3> _vertices;
        std::vector<glm::vec3> _normales;
        std::vector<glm::vec2> _coordenadasT;
        std::vector<glm::vec3> _tangentes;
        std::vector<glm::vec3> _bitangentes;
        std::vector<unsigned int> _indices;

        glm::mat4 matrizModelado = glm::mat4(1.0f);     //Identidad

        std::string _directorio;
        ShaderProgram _shader_modelo;
        Material* _material = nullptr;
        Textura* _textura = nullptr;
        Textura* _normalMapping = nullptr;

    public:
        std::string _nombreModelo;

        glm::vec3 _posicion;

        Modelo(const std::string& nombreModelo, const char *rutaOBJ, const std::string &rutaShader, glm::vec3 posicionInicial);
        ~Modelo();

        ShaderProgram* getShaderModelo();
        glm::mat4 getMatrizModelado() const;

        void Dibujar();

        void aplicarTransformacion(TipoAccionModelo tipo_transformacion, const glm::mat4 &transformacion);

        void asignarMaterial(Material* textura);
        Material* obtenerMaterial() const;
        void asignar_uniforms_material() const;
        void eliminarMaterial();

        void asignarTextura(Textura *textura);
        void asignar_uniforms_textura();
        bool tieneTextura();
        Textura *obtenerTextura();
        void eliminarTextura();

        void asignarTexturaNormalMapping(Textura *normalMapping);
        void asignar_uniforms_textura_normal_mapping();
        bool tieneTexturaNormalMapping();
        Textura *obtenerTexturaNormalMapping();
        void eliminarTexturaNormalMapping();

    private:
        bool cargar_shader_program(std::string ruta);
        bool cargar_modelo(std::string ruta);
        void procesarMalla(aiMesh *mesh);
        void creaVAO(std::vector<glm::vec3> vertices, std::vector<glm::vec3> normales, std::vector<unsigned int> indices);




    };
} // PAG

#endif //PRACTICA1_MODELO_H
