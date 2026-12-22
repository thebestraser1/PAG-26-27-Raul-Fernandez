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

        if (_idTexturaMapaSombras != nullptr) {
            glDeleteTextures(1, _idTexturaMapaSombras);
            delete _idTexturaMapaSombras;
            _idTexturaMapaSombras = nullptr;
        }

        if (mVP != nullptr) {
            delete mVP;
            mVP = nullptr;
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
            propiedades_a_aplicar.s = _propiedades.s;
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
        GLint spotFactor_pow_asignar = glGetUniformLocation(sp.id_sp(), "sf");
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

        if (spotFactor_pow_asignar != -1)
            glUniform1f(spotFactor_pow_asignar, p.s);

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
     * Métodos auxiliares para gestionar las sombras de las luces indicadas
     */

    void Luz::crearMapaSombras(GLsizei anchoMS, GLsizei altoMS) {
        _aplicadores[static_cast<int>(_tipoLuz)]->crearMapaSombras(this, anchoMS, altoMS);
    }


    /**
     * Función para crear mapa de sombras de una luz en concreto
     */
    static void crearTexturaMapaSombrasLuz(GLuint *idTextura, GLsizei _anchoMS, GLsizei _altoMS) {

        glGenTextures ( 1, idTextura );

        GLfloat borde[] = { 1.0, 1.0, 1.0, 1.0 };

        glBindTexture(GL_TEXTURE_2D, *idTextura);
        glTexImage2D ( GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32, _anchoMS, _altoMS, 0
         , GL_DEPTH_COMPONENT, GL_UNSIGNED_BYTE, nullptr );
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
        glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borde);
        glTexParameteri ( GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE );
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LESS);
    }


    /**
     * Asignar parámetros (mVP, idTextura) de mapa de sombras de una luz direccional
     * @param luz
     * @param anchoMS
     * @param altoMS
     */
    void LuzDireccional_Aplicador::crearMapaSombras (Luz* luz, GLsizei anchoMS, GLsizei altoMS) {

        //Importante que la dirección esté normalizada para definir las cosas
        glm::vec3 d = glm::normalize(luz->_propiedades.d);

        glm::vec3 up = std::abs(d.y) > 0.999f ? glm::vec3(0, 0, 1) : glm::vec3(0, 1, 0);

        glm::mat4 mV = glm::lookAt ( -5.0f * d, glm::vec3(0.0f), up );
        glm::mat4 mP = glm::ortho ( -3.0f, 3.0f, -3.0f, 3.0f, 0.1f, 10.0f );

        //Reservamos memoria solo la primera vez
        if (!luz->mVP) luz->mVP = new glm::mat4(1.0f);

        *luz->mVP = mP * mV;
        if (!luz->_idTexturaMapaSombras) {        //Solo la primera vez (en este caso no cambio tamaños de mapa)
            luz->_idTexturaMapaSombras = new GLuint(0);
            crearTexturaMapaSombrasLuz(luz->_idTexturaMapaSombras, anchoMS, altoMS);
        }
    }


    /**
     * Asignar parámetros (mVP, idTextura) de mapa de sombras de un foco de luz
     * @param luz
     * @param anchoMS
     * @param altoMS
     */
    void Foco_de_Luz_Aplicador::crearMapaSombras (Luz* luz, GLsizei anchoMS, GLsizei altoMS) {
        glm::vec3 pos = luz->_propiedades.p;

        //Importante que la dirección esté normalizada para definir las cosas
        glm::vec3 d = glm::normalize(luz->_propiedades.d);

        //Gestiono el caso en que sea vertical el foco usando la Z
        glm::vec3 up = std::abs(d.y) > 0.999f ? glm::vec3(0, 0, 1) : glm::vec3(0, 1, 0);

        glm::mat4 mV = glm::lookAt ( pos, pos + d, up );
        GLfloat fovY = glm::radians(2.0f * luz->_propiedades.gamma);
        glm::mat4 mP = glm::perspective ( fovY, static_cast<float>(anchoMS) / static_cast<float>(altoMS), 0.1f, 10.0f );

        if (!luz->mVP) luz->mVP = new glm::mat4(1.0f);

        *luz->mVP = mP * mV;
        if (!luz->_idTexturaMapaSombras) {        //Solo la primera vez (en este caso no cambio tamaños de mapa)
            luz->_idTexturaMapaSombras = new GLuint(0);
            crearTexturaMapaSombrasLuz(luz->_idTexturaMapaSombras, anchoMS, altoMS);
        }
    }

} // PAG