//
// Created by rferr on 11/11/2026.
//

#include "Luz.h"

namespace PAG {

    PAG::Luz::Luz(const std::string &nombre, PropiedadesLuz p_iniciales, TipoLuz t_luz) :
        _nombre(nombre),
        _tipoLuz(t_luz),
        _encendida(true),
        _propiedades(p_iniciales){

        //Creamos el vector con los distintos "tipos de luces que se pueden invocar"
        //El tipo de luz determinará el índice que quiero invocar en este vector

        _aplicadores.push_back(new LuzAmbiental_Aplicador());
        _aplicadores.push_back(new LuzPuntual_Aplicador());
        _aplicadores.push_back(new LuzDireccional_Aplicador());
        _aplicadores.push_back(new Foco_de_Luz_Aplicador());

    }


    /**
     * Destructor de luz
     */
    PAG::Luz::~Luz() {
        if (!_aplicadores.empty()) {
            for (const AplicadorLuz *aplicador: _aplicadores) {
                delete aplicador;
                aplicador = nullptr;
            }
            _aplicadores.clear();
        }
    }


    /**
     * Función para aplicar la luz independientemente de su tipo
     * @param sp
     */
    std::string PAG::Luz::aplicarLuz(ShaderProgram* sp, glm::mat4 matrizV, bool normalMapping) const {

        PropiedadesLuz propiedades_a_aplicar = PropiedadesLuz();
        if (!_encendida) {

            //Apagamos las intensidades
            propiedades_a_aplicar.Ia = glm::vec3(0.0f);
            propiedades_a_aplicar.Id = glm::vec3(0.0f);
            propiedades_a_aplicar.Is = glm::vec3(0.0f);

            //El resto queda igual (no importa vaya)
            propiedades_a_aplicar.p = _propiedades.p;
            propiedades_a_aplicar.d = _propiedades.d;
            propiedades_a_aplicar.gamma = _propiedades.gamma;
        }else {
            propiedades_a_aplicar = _propiedades;
        }

        int indice_tipo_luz = static_cast<int>(_tipoLuz);

        return _aplicadores[indice_tipo_luz]->aplicarLuz(propiedades_a_aplicar, *sp, matrizV, normalMapping);
    }


    /**
     * Función para encender y apagar la luz
     */
    void PAG::Luz::encendida_apagada() {
        _encendida = !_encendida;
    }



    /**
     * Función auxiliar de este CPP para asignar los uniforms de la luz al shader. Tiene en cuenta si está
     * encendida o apagada
     *
     * (no quiero asignar solo los que sean necesarios porque puede dar fallo, asigno todas)
     */
    void asignarPropiedadesAShader(const PropiedadesLuz &p, ShaderProgram &sp, glm::mat4 matrizV) {

        GLint Ia_asignar = glGetUniformLocation(sp.id_sp(), "Ia");
        GLint Id_asignar = glGetUniformLocation(sp.id_sp(), "Id");
        GLint Is_asignar = glGetUniformLocation(sp.id_sp(), "Is");
        GLint lightPosition_asignar = glGetUniformLocation(sp.id_sp(), "lightPosition");
        GLint lightDirection_asignar = glGetUniformLocation(sp.id_sp(), "lightDirection");
        GLint spotAngle_asignar = glGetUniformLocation(sp.id_sp(), "spotAngle");
        GLint lightPosVertexShader_asignar = glGetUniformLocation(sp.id_sp(), "luzPosVertex");
        GLint lightDirVertexShader_asignar = glGetUniformLocation(sp.id_sp(), "luzDirVertex");

        if (Ia_asignar != -1)
            glUniform3fv(Ia_asignar, 1, &p.Ia[0]);

        if (Id_asignar != -1)
            glUniform3fv(Id_asignar, 1, &p.Id[0]);

        if (Is_asignar != -1)
            glUniform3fv(Is_asignar, 1, &p.Is[0]);

        if (lightPosition_asignar != -1)
            //Importante multiplicar por la matriz de visión (se hace aquí porque es un uniform --> una sola vez)
            glUniform3fv(lightPosition_asignar, 1, &glm::vec3(matrizV * glm::vec4(p.p, 1.0f))[0]);

        if (lightDirection_asignar != -1) {
            //Se normaliza la dirección de luz (para no hacerlo repetidamente en el shader --> más eficiente)
            glm::vec3 direccionLuz = glm::normalize(p.d);

            //Importante multiplicar por la matriz de visión (se hace aquí porque es un uniform --> una sola vez)
            glUniform3fv(lightDirection_asignar, 1, &glm::vec3(matrizV * glm::vec4(direccionLuz, 0.0f))[0]);
        }

        if (lightPosVertexShader_asignar != -1) {
            //Importante multiplicar por la matriz de visión (se hace aquí porque es un uniform --> una sola vez)
            glUniform3fv(lightPosVertexShader_asignar, 1, &glm::vec3(matrizV * glm::vec4(p.p, 1.0f))[0]);
        }

        if (lightDirVertexShader_asignar != -1) {
            //Se normaliza la dirección de luz (para no hacerlo repetidamente en el shader --> más eficiente)
            glm::vec3 direccionLuz = glm::normalize(p.d);

            //Importante multiplicar por la matriz de visión (se hace aquí porque es un uniform --> una sola vez)
            glUniform3fv(lightDirVertexShader_asignar, 1, &glm::vec3(matrizV * glm::vec4(direccionLuz, 0.0f))[0]);
        }

        if (spotAngle_asignar != -1)
            glUniform1f(spotAngle_asignar, p.gamma);
    }


    /**
     * FUNCIONES DE APLICACIÓN DE LAS DISTINTAS LUCES
     */

    /**
     * Luz ambiental (aquí no importa el normalMapping)
     */
    std::string LuzAmbiental_Aplicador::aplicarLuz(const PropiedadesLuz &p, ShaderProgram &sp, glm::mat4 matrizV, bool normalMapping) {
        std::string nombreSubrutina = "luzAmbiental";
        asignarPropiedadesAShader(p, sp, matrizV);
        return nombreSubrutina;
    }



    /**
     * Luz puntual
     */
    std::string LuzPuntual_Aplicador::aplicarLuz(const PropiedadesLuz &p, ShaderProgram &sp, glm::mat4 matrizV, bool normalMapping) {
        std::string nombreSubrutina = "luzPuntual";
        if (normalMapping) nombreSubrutina = "luzPuntualNM";
        asignarPropiedadesAShader(p, sp, matrizV);
        return nombreSubrutina;
    }


    /**
     * Luz direccional
     */
    std::string LuzDireccional_Aplicador::aplicarLuz(const PropiedadesLuz &p, ShaderProgram &sp, glm::mat4 matrizV, bool normalMapping) {
        std::string nombreSubrutina = "luzDireccional";
        if (normalMapping) nombreSubrutina = "luzDireccionalNM";
        asignarPropiedadesAShader(p, sp, matrizV);
        return nombreSubrutina;
    }


    /**
     * Foco de luz
     */
    std::string Foco_de_Luz_Aplicador::aplicarLuz(const PropiedadesLuz &p, ShaderProgram &sp, glm::mat4 matrizV, bool normalMapping) {
        std::string nombreSubrutina = "focoLuz";
        if (normalMapping) nombreSubrutina = "focoLuzNM";
        asignarPropiedadesAShader(p, sp, matrizV);
        return nombreSubrutina;
    }


    /**
     * Métodos auxiliares para asignar cámaras virtuales (para sombras) a los shaders
     */

    glm::mat4 PAG::LuzDireccional_Aplicador::getMatCamaraDireccional (glm::vec3 dir) {
        glm::mat4 mV = glm::lookAt ( glm::vec3(5.0) * (-dir), glm::vec3 (0, 0, 0), glm::vec3(0,1,0));
        glm::mat4 mP = glm::ortho ( -3.0, 3.0, -3.0, 3.0, 0.1, 10.0 );

        return mP * mV;
    }

    glm::mat4 PAG::Foco_de_Luz_Aplicador::getMatCamaraFoco (glm::vec3 pos, glm::vec3 dir, GLfloat fovY, GLsizei anchoMS, GLsizei altoMS) {

        //Gestiono el caso en que sea vertical el foco usando la Z
        glm::vec3 up = std::abs(dir.y) > 0.999f ? glm::vec3(0, 0, 1) : glm::vec3(0, 1, 0);

        glm::mat4 mV = glm::lookAt ( pos, pos + dir, glm::vec3(0, 1, 0) );
        glm::mat4 mP = glm::perspective ( fovY, static_cast<float>(anchoMS) / static_cast<float>(altoMS), 0.1f, 10.0f );

        return mP * mV;
    }

} // PAG