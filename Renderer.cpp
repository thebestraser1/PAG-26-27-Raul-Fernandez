#include "Renderer.h"


namespace PAG {
    //Inicialización de la instancia única a nulo
    PAG::Renderer *PAG::Renderer::instancia = nullptr;

    Renderer::Renderer() {
        //Para valores aleatorios:
        std::random_device rd;
        _genRandomPos = std::mt19937(rd());

        //Inicizalización de variables
        _camara = new Camara((float) anchoVentana, (float) altoVentana);

        //Inicialización de variables relativas a las sombras...
        _anchoMS = 1024; // Tamaño de mapas de sombras
        _altoMS = 1024;
    }

    Renderer::~Renderer() {
        //Liberamos punteros
        delete _camara;
        _camara = nullptr;

        if (!_modelos.empty()) {
            for (Modelo *modelo: _modelos) {
                delete modelo;
                modelo = nullptr;
            }
            _modelos.clear();
        }

        if (!_materiales.empty()) {
            for (Material *material: _materiales) {
                delete material;
                material = nullptr;
            }
            _materiales.clear();
        }


        if (!_luces.empty()) {
            for (Luz *luz: _luces) {
                delete luz;
                luz = nullptr;
            }
            _luces.clear();
        }

        if (!_texturas.empty()) {
            for (Textura *textura: _texturas) {
                delete textura;
                textura = nullptr;
            }
            _texturas.clear();
        }

        if (!_mapasNormales.empty()) {
            for (Textura *textura: _mapasNormales) {
                delete textura;
                textura = nullptr;
            }
            _texturas.clear();
        }
    }


    //Métodos

    /**
     * Función para consultar el objeto único de la clase
     * @return La dirección de memoria del objeto
     */
    PAG::Renderer &PAG::Renderer::getInstancia() {
        if (!instancia) {
            // Lazy initialization: si aún no existe, lo crea
            instancia = new Renderer();
        }
        return *instancia;
    }


    /**
     * Función para establecer una referencia a las funciones OpenGL del driver gráfico
     *
     * @var ubicacionFunciones es un puntero a una función genérica. Después se castea a GLADloadproc
     */
    bool Renderer::inicializarGLAD(void *ubicacionFunciones) {
        return gladLoadGLLoader((GLADloadproc) ubicacionFunciones); //Casteo dentro
    }


    /**
     * Mostrar propiedades del contexto gráfico
     */
    void Renderer::mostrarPropiedadesContextoGrafico() {
        std::cout << "Grafica en uso: " << glGetString(GL_RENDERER) << std::endl
                << "Fabricante: " << glGetString(GL_VENDOR) << std::endl
                << "Version de OpenGL: " << glGetString(GL_VERSION) << std::endl
                << "OpenGL Shading Version: " << glGetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;
    }


    /**
     * Función para activar la prueba de profundidad (Z-buffering). Esto
     * determina qué superficies son visibles y cuáles están ocultas
     */
    void Renderer::inicializarOpenGL() {
        _fboSombras = 0;
        glGenFramebuffers ( 1, &_fboSombras );
        glClearColor(_colorFondo[0], _colorFondo[1], _colorFondo[2], _colorFondo[3]);
        glEnable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);
        glEnable(GL_MULTISAMPLE);
    }


    /**
     * Función OpenGL para refrescar la ventana (encapsula la parte de OpenGL)
     */
    void Renderer::refrescar() {

        if (_esNecesarioRecalcularShaderMaps) {

            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);   // Por si está el modo alambre (se haría mal)

            for (Luz* luz : _luces) {
                luz->crearMapaSombras(_anchoMS, _altoMS);
                if (luz->_idTexturaMapaSombras) {   // solo direccionales y focos
                    try {
                        conectarTextura_FBO(luz);
                        renderizarMapaSombrasLuz(luz);
                    } catch (std::exception &e) {
                        std::cout << "EXCEPCIÓN en sombras de '" << luz->_nombre << "': " << e.what() << std::endl;
                    }
                    devolverFrameBuffer();
                }
            }
            _esNecesarioRecalcularShaderMaps = false;
        }

        glClearColor(_colorFondo[0], _colorFondo[1], _colorFondo[2], _colorFondo[3]);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); //Limpia el buffer actual

        if (_modoVisualizacion == ModoVisualizacion::MODELOS_ALAMBRE) {
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        }else{
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        }


        if (!_modelos.empty()) {
            for (Modelo *modelo: _modelos) {
                try {
                    glUseProgram(modelo->getShaderModelo()->id_sp());
                    controlar_uniforms_modelo(modelo);

                    const bool sinLuces = (_modoVisualizacion == ModoVisualizacion::MODELOS_ALAMBRE) || _luces.empty();

                    if (sinLuces || modelo->getShaderModelo()->nombre_shader() == "pag07") {
                        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                        controlar_subrutinas_modelo(modelo);
                        modelo->Dibujar();
                    }else {
                        bool primera = true;
                        for (Luz *luz : _luces) {

                            if (primera) {
                                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                                primera = false;
                            }else {
                                glBlendFunc(GL_SRC_ALPHA, GL_ONE);
                            }

                            if (modelo->getShaderModelo()->nombre_shader() == "pag08" ||
                                modelo->getShaderModelo()->nombre_shader() == "pag09" ||
                                modelo->getShaderModelo()->nombre_shader() == "pag10nm" ||
                                modelo->getShaderModelo()->nombre_shader() == "pag10sh") {

                                controlar_subrutinas_modelo(modelo, luz);
                                gestionarUniformsSombras(modelo, luz);      //Solo para pag10sh
                                }

                            modelo->Dibujar();
                        }
                    }
                }catch (std::exception &e) {
                    std::cout << "--------------------\n" << "EXCEPCIÓN inesperada al dibujar el modelo '"
                            << modelo->_nombreModelo << "': " << e.what()
                            << "\n--------------------\n" << std::endl;

                    //Podría pasar que en mitad de las luces salte la excepción. Hay que dejar esto como estaba
                    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                }

            }
        }
    }


    /**
     * Función encargada de otorgar los uniforms que necesite el shader program de cada práctica en concreto para el modelo
     */
    void Renderer::controlar_uniforms_modelo(Modelo* modelo_usado) const {

        //---------------------------------------------
        //                   PAG 03
        //---------------------------------------------
        if (modelo_usado->getShaderModelo()->nombre_shader() == "pag03") {
            //No tiene uniforms


        //---------------------------------------------
        //   PAG 05, PAG 07, PAG 08, PAG 09, PAG 10NM y PAG10SH
        //---------------------------------------------
        } else if (modelo_usado->getShaderModelo()->nombre_shader() == "pag05"
                   || modelo_usado->getShaderModelo()->nombre_shader() == "pag07"
                   || modelo_usado->getShaderModelo()->nombre_shader() == "pag08"
                   || modelo_usado->getShaderModelo()->nombre_shader() == "pag09"
                   || modelo_usado->getShaderModelo()->nombre_shader() == "pag10nm"
                   || modelo_usado->getShaderModelo()->nombre_shader() == "pag10sh") {
            //Uniforms del vertex_shader

            // En este caso, extraemos las matrices de modelado, visión y proyección
            glm::mat4 matrizM_modelo = modelo_usado->getMatrizModelado();
            glm::mat4 matrizV_camara = _camara->getMatV();
            glm::mat4 matrizP_camara = _camara->getMatP();

            std::string nombreUniformMVP = "matrizMVP";
            GLint matriz_MVP_asignar = glGetUniformLocation(modelo_usado->getShaderModelo()->id_sp(), nombreUniformMVP.c_str());

            std::string nombreUniformMVit = "matrizMVit";
            GLint matriz_MVit_asignar = glGetUniformLocation(modelo_usado->getShaderModelo()->id_sp(), nombreUniformMVit.c_str());

            glm::mat4 matrizMVP = matrizP_camara * matrizV_camara * matrizM_modelo;

            if (matriz_MVP_asignar != -1) {
                // El uniform existe y se ha podido localizar correctamente
                glUniformMatrix4fv(matriz_MVP_asignar, 1, GL_FALSE, &matrizMVP[0][0]);
            }

            if (matriz_MVit_asignar != -1) {
                // El uniform existe y se ha podido localizar correctamente
                glm::mat4 matrizMVit = glm::transpose(glm::inverse(matrizV_camara * matrizM_modelo));
                glUniformMatrix4fv(matriz_MVit_asignar, 1, GL_FALSE, &matrizMVit[0][0]);
            }


            std::string nombreUniformModelView = "mModelView";
            GLint matriz_ModelView_asignar = glGetUniformLocation(modelo_usado->getShaderModelo()->id_sp(), nombreUniformModelView.c_str());

            if (matriz_ModelView_asignar != -1) {
                // El uniform existe y se ha podido localizar correctamente

                glm::mat4 matrizMV = matrizV_camara * matrizM_modelo;

                glUniformMatrix4fv(matriz_ModelView_asignar, 1, GL_FALSE, &matrizMV[0][0]);
            }


            //---------------------------------------------
            //                  PAG 07
            //---------------------------------------------
            if (modelo_usado->getShaderModelo()->nombre_shader() == "pag07") {

                if (_modoVisualizacion != ModoVisualizacion::MODELOS_ALAMBRE) {
                    modelo_usado->asignar_uniforms_material();
                }
            }


            //---------------------------------------------
            //              PAG 08, 09 y 10NM
            //---------------------------------------------
            if (modelo_usado->getShaderModelo()->nombre_shader() == "pag08" ||
                modelo_usado->getShaderModelo()->nombre_shader() == "pag09" ||
                modelo_usado->getShaderModelo()->nombre_shader() == "pag10nm" ||
                modelo_usado->getShaderModelo()->nombre_shader() == "pag10sh") {

                if (!(_modoVisualizacion == ModoVisualizacion::MODELOS_ALAMBRE
                      || (_luces.empty() && _modoVisualizacion != ModoVisualizacion::MODELOS_ALAMBRE))) {
                    // (gestión de material)
                    modelo_usado->asignar_uniforms_material();
                    modelo_usado->asignar_uniforms_textura();

                    if (modelo_usado->getShaderModelo()->nombre_shader() == "pag10nm") {
                        modelo_usado->asignar_uniforms_textura_normal_mapping();
                    }
                }
            }

        } else {
            //Shader desconocido: no se envían uniforms
        }
    }


    /**
     * Función encargada de asignar las subrutinas que necesite el shader program de cada práctica en concreto para el modelo
     *
     * Se pasan las luces de forma opcional según si se van a usar subrutinas de las distintas estrategias
     */
    void Renderer::controlar_subrutinas_modelo(Modelo* modelo_usado, Luz* luz_subrutinaLuz) const {

        //---------------------------------------------
        //                  PAG 07
        //---------------------------------------------
        if (modelo_usado->getShaderModelo()->nombre_shader() == "pag07") {

            std::string nombreSubrutina = "colorMalla";     //Por defecto se escogerá la subrutina de malla

            if (_modoVisualizacion != ModoVisualizacion::MODELOS_ALAMBRE) {
                nombreSubrutina = "colorMaterial";
            }

            //   PAG 07 (subrutina entre malla o material)
            //Uniforms del fragment shader (subrutinas) --> Voy a hacer el proceso completo (aunque no haga falta) para
            //tener el modelo mental

            //Este es el hueco que ocupa la subrutina en el vector que usará glUniformSubroutinesuiv
            GLint subrutinaMalla_O_Difuso  = glGetSubroutineUniformLocation ( modelo_usado->getShaderModelo()->id_sp(), GL_FRAGMENT_SHADER, "colorMallaODifuso" );

            //Este es el índice de la función elegida para la subrutina (que se pondrá en el hueco del vector de antes)
            GLuint id_Malla_O_Difuso = glGetSubroutineIndex ( modelo_usado->getShaderModelo()->id_sp(), GL_FRAGMENT_SHADER, nombreSubrutina.c_str());

            //Ponemos en el hueco de la subrutina el índice de la función que se va a usar
            GLuint indices[1];
            indices[subrutinaMalla_O_Difuso]  = id_Malla_O_Difuso;
            glUniformSubroutinesuiv ( GL_FRAGMENT_SHADER, 1, indices );

        }


        //---------------------------------------------
        //                  PAG 08
        //---------------------------------------------
        if (modelo_usado->getShaderModelo()->nombre_shader() == "pag08") {

            //---------------------------------------------
            //    PAG 08 (gestión de subrutina de color fijo) --> Si no hay luces o está la malla seleccionada
            //---------------------------------------------

            GLint tam = 0;
            glGetProgramStageiv ( modelo_usado->getShaderModelo()->id_sp(), GL_FRAGMENT_SHADER, GL_ACTIVE_SUBROUTINE_UNIFORMS, &tam );
            GLuint indices[tam];
            std::string nombreSubrutina = "colorFijo";

            GLint subrutinaMalla_O_Luz  = glGetSubroutineUniformLocation ( modelo_usado->getShaderModelo()->id_sp(), GL_FRAGMENT_SHADER, "colorMallaOLuz" );

            if (_modoVisualizacion == ModoVisualizacion::MODELOS_ALAMBRE
                || (_luces.empty() && _modoVisualizacion != ModoVisualizacion::MODELOS_ALAMBRE)) {

                if (subrutinaMalla_O_Luz == -1)
                    throw std::runtime_error ("No se ha podido localizar el uniform de la subrutina");
                GLuint id_Malla_O_Luz = glGetSubroutineIndex ( modelo_usado->getShaderModelo()->id_sp(), GL_FRAGMENT_SHADER, nombreSubrutina.c_str());
                if (id_Malla_O_Luz == -1)
                    throw std::runtime_error ("No se ha podido localizar la implementación de la subrutina");

                //Ponemos en el hueco de la subrutina el índice de la función que se va a usar
                indices[subrutinaMalla_O_Luz]  = id_Malla_O_Luz;
                glUniformSubroutinesuiv ( GL_FRAGMENT_SHADER, 1, indices );

            }

            //---------------------------------------------
            //    PAG 08 (gestión de material)
            //---------------------------------------------
            else {
                GLuint id_tipoLuz = glGetSubroutineIndex ( modelo_usado->getShaderModelo()->id_sp(), GL_FRAGMENT_SHADER, luz_subrutinaLuz->aplicarLuz(modelo_usado->getShaderModelo(), _camara->getMatV(), false).c_str());
                if (id_tipoLuz == -1)
                    throw std::runtime_error ("No se ha podido localizar el uniform de la subrutina de luz");

                //Ponemos en el hueco de la subrutina el índice de la función que se va a usar
                indices[subrutinaMalla_O_Luz]  = id_tipoLuz;
                glUniformSubroutinesuiv ( GL_FRAGMENT_SHADER, tam, indices );
            }
        }


        //---------------------------------------------
        //          PAG 09, PAG 10NM y PAG10SH
        //---------------------------------------------
        if (modelo_usado->getShaderModelo()->nombre_shader() == "pag09" ||
            modelo_usado->getShaderModelo()->nombre_shader() == "pag10nm" ||
            modelo_usado->getShaderModelo()->nombre_shader() == "pag10sh") {

            //---------------------------------------------
            //    PAG 09 y 10NM (gestión de subrutina de color fijo y color de textura/material)
            //---------------------------------------------

            std::string nombreSubrutinaMaterial_Textura = "colorDifusoMaterial";
            std::string nombreSubrutinaLuz = "colorFijo";
            bool tenerEnCuentaNormalMapping = false;

            //Solo cuando el modo NM esté seleccionado y el modelo tenga textura, se ve el Normal Mapping en PAG 10NM
            if (_modoVisualizacion == ModoVisualizacion::MODELOS_CON_TEXTURA_Y_NM
                && modelo_usado->getShaderModelo()->nombre_shader() == "pag10nm"
                && modelo_usado->tieneTextura()
                && modelo_usado->tieneTexturaNormalMapping()) {
                tenerEnCuentaNormalMapping = true;
            }

            //Sacamos cuantas subrutinas hay (para preparar el vector)
            GLint tam = 0;
            glGetProgramStageiv ( modelo_usado->getShaderModelo()->id_sp(), GL_FRAGMENT_SHADER, GL_ACTIVE_SUBROUTINE_UNIFORMS, &tam );
            GLuint indices[tam];

            GLint subrutinaMalla_O_Luz  = glGetSubroutineUniformLocation ( modelo_usado->getShaderModelo()->id_sp(), GL_FRAGMENT_SHADER, "colorMallaOLuz" );

            if (_modoVisualizacion == ModoVisualizacion::MODELOS_ALAMBRE
                || (_luces.empty() && _modoVisualizacion != ModoVisualizacion::MODELOS_ALAMBRE)) {

                if (subrutinaMalla_O_Luz == -1)
                    throw std::runtime_error ("No se ha podido localizar el uniform de la subrutina de luz");
                GLuint id_Malla_O_Luz = glGetSubroutineIndex ( modelo_usado->getShaderModelo()->id_sp(), GL_FRAGMENT_SHADER, nombreSubrutinaLuz.c_str());
                if (id_Malla_O_Luz == -1)
                    throw std::runtime_error ("No se ha podido localizar la implementación de la subrutina de luz");

                //Ponemos en el hueco de la subrutina el índice de la función que se va a usar
                indices[subrutinaMalla_O_Luz]  = id_Malla_O_Luz;
                glUniformSubroutinesuiv ( GL_FRAGMENT_SHADER, tam, indices );

            }

            //---------------------------------------------
            //    PAG 09, PAG 10NM y PAG 10SH (gestión de material)    --> Las luces se encargarán de las subrutinas en este caso
            //---------------------------------------------
            else {
                GLuint id_tipoLuz = glGetSubroutineIndex ( modelo_usado->getShaderModelo()->id_sp(), GL_FRAGMENT_SHADER, luz_subrutinaLuz->aplicarLuz(modelo_usado->getShaderModelo(), _camara->getMatV(), tenerEnCuentaNormalMapping).c_str());
                if (id_tipoLuz == -1)
                    throw std::runtime_error ("No se ha podido localizar el uniform de la subrutina de luz");

                //Ponemos en el hueco de la subrutina el índice de la función que se va a usar
                indices[subrutinaMalla_O_Luz]  = id_tipoLuz;
            }


            //En cualquier caso, hay que elegir entre color difuso o ambiental de material o de textura
            if (_modoVisualizacion == ModoVisualizacion::MODELOS_CON_TEXTURA && modelo_usado->tieneTextura()
                || _modoVisualizacion == ModoVisualizacion::MODELOS_CON_TEXTURA_Y_NM && modelo_usado->tieneTextura()) {
                nombreSubrutinaMaterial_Textura = "colorTextura";

            }else if (luz_subrutinaLuz != nullptr && luz_subrutinaLuz->_tipoLuz == TipoLuz::Luz_Ambiental && !modelo_usado->tieneTextura()) {
                nombreSubrutinaMaterial_Textura = "colorAmbientalMaterial";
            }

            GLint subrutinaMaterial_O_Textura  = glGetSubroutineUniformLocation ( modelo_usado->getShaderModelo()->id_sp(), GL_FRAGMENT_SHADER, "uniformEleccionColor" );
            if (subrutinaMaterial_O_Textura == -1)
                throw std::runtime_error ("No se ha podido localizar el uniform de la subrutina de material/textura");
            GLuint idMaterial_O_Textura = glGetSubroutineIndex ( modelo_usado->getShaderModelo()->id_sp(), GL_FRAGMENT_SHADER, nombreSubrutinaMaterial_Textura.c_str());
            if (idMaterial_O_Textura == -1)
                throw std::runtime_error ("No se ha podido localizar la implementación de la subrutina de material/textura");

            indices[subrutinaMaterial_O_Textura]  = idMaterial_O_Textura;
            glUniformSubroutinesuiv ( GL_FRAGMENT_SHADER, tam, indices );
        }
    }


    /**
     * Función con toda la información necesaria para formar la matriz de sombras en el shader 10sh
     * @param modelo_usado
     * @param luz
     */
    void Renderer::gestionarUniformsSombras(Modelo* modelo_usado, Luz* luz) {

        //Solo se aplica si es el shader 10 y si la luz tiene mVP (para eso ha de ser direccional o foco)
        if (modelo_usado->getShaderModelo()->nombre_shader() == "pag10sh" && luz->mVP != nullptr && luz->_idTexturaMapaSombras != nullptr) {

            glm::mat4 matrizSombras = glm::scale ( glm::vec3 ( .5, .5, .5 ) );
            matrizSombras[3][0] = matrizSombras[3][1] = matrizSombras[3][2] = 0.5;
            matrizSombras = matrizSombras * *luz->mVP * modelo_usado->getMatrizModelado();

            std::string nombreMatrizSombras = "matrizSombras";
            GLint matrizSombras_asignar = glGetUniformLocation(modelo_usado->getShaderModelo()->id_sp(), nombreMatrizSombras.c_str());

            GLint muestreadorSombras_asignar = glGetUniformLocation(modelo_usado->getShaderModelo()->id_sp(), "muestreadorSombra");

            if (matrizSombras_asignar != -1) {
                // El uniform existe y se ha podido localizar correctamente
                glUniformMatrix4fv(matrizSombras_asignar, 1, GL_FALSE, &matrizSombras[0][0]);
            }

            if (muestreadorSombras_asignar) {
                // El uniform existe y se ha podido localizar correctamente
                glUniform1i ( muestreadorSombras_asignar, 2 ); //Le dice al muestreador que lea la unidad de textura 1

                glActiveTexture ( GL_TEXTURE2 );
                glBindTexture ( GL_TEXTURE_2D, *luz->_idTexturaMapaSombras );  //Pongo como textura 1, el id de la sombra
            }
        }
    }


    /**
     * Función OpenGL para redimensionar ventana
     */
    void Renderer::redimensionar(int width, int height) {
        //Seteamos las variables globales del namespace
        anchoVentana = width;
        altoVentana = height;

        _camara->redimensionar((float) anchoVentana, (float) altoVentana);

        //Aplicamos el cambio a la ventana
        glViewport(0, 0, anchoVentana, altoVentana);
    }


    /**
     * Función OpenGL que devuelve el color del fondo
     */
    GLfloat *PAG::Renderer::getColorFondo() {
        return &_colorFondo[0];
    }

    /**
     * Función OpenGL que devuelve el color del fondo
     */
    void PAG::Renderer::setColorFondo(GLfloat colorFondo[4]) {
        _colorFondo[0] = colorFondo[0];
        _colorFondo[1] = colorFondo[1];
        _colorFondo[2] = colorFondo[2];
        _colorFondo[3] = colorFondo[3];
    }

    /**
    * Getter del ancho de ventana
    */
    int PAG::Renderer::ancho_ventana() const {
        return anchoVentana;
    }

    /**
     * Getter del alto de ventana
     */
    int PAG::Renderer::alto_ventana() const {
        return altoVentana;
    }


    /**
     * Getter de cámara del Renderer
     * @return Camara
     */
    Camara *PAG::Renderer::getCamara() const {
        return _camara;
    }


    /**
     * Se ejecuta cuando lo hace el callback de ratón (en un futuro se pasará por parámetro el movimiento relativo del ratón)
     */
    void PAG::Renderer::hacerMovimientoRaton(double movimiento_relativo_x, double movimiento_relativo_y) {
        switch (*_camara->getTipoMovimientoActual()) {
            //------------------------------
            case TipoMovimiento::Zoom: {
                //------------------------------

                //Cogemos el ángulo de visión
                GLfloat anguloVision = _camara->getAnguloVision();
                anguloVision = anguloVision + movimiento_relativo_y / 2;

                //Controlo que el ángulo no se escape de los límites (sabiendo los límites que tiene la ventana que lleva esto)
                float lim_sup = VentanaCamara::_lim_sup_zoom;
                float lim_inf = VentanaCamara::_lim_inf_zoom;

                //Si excede los límites deshacemos la transformación que se quiere hacer
                anguloVision = (anguloVision < lim_inf) ? lim_inf : anguloVision;
                anguloVision = (anguloVision > lim_sup) ? lim_sup : anguloVision;

                //Actualizo la cámara
                _camara->mover(TipoMovimiento::Zoom, &anguloVision);
                break;
            }

            //------------------------------
            case TipoMovimiento::Pan: {
                //------------------------------

                //Directamente se mueve la cámara con el movimiento relativo de X
                GLfloat variacion = movimiento_relativo_x / 2;
                _camara->mover(TipoMovimiento::Pan, &variacion);
                break;
            }

            //------------------------------
            case TipoMovimiento::Tilt: {
                //------------------------------

                //Directamente se mueve la cámara con el movimiento relativo de X
                GLfloat variacion = movimiento_relativo_y / 2;
                _camara->mover(TipoMovimiento::Tilt, &variacion);
                break;
            }

            //------------------------------
            case TipoMovimiento::Dolly: {
                //------------------------------

                //Directamente se mueve la cámara con el movimiento relativo de X o Z
                GLfloat variacion_x = -(movimiento_relativo_x / 50);
                GLfloat variacion_z = -(movimiento_relativo_y / 50);
                _camara->mover(TipoMovimiento::Dolly, &variacion_x, &variacion_z);
                break;
            }

            //------------------------------
            case TipoMovimiento::Crane: {
                //------------------------------

                //Directamente se mueve la cámara con el movimiento relativo de X o Z
                GLfloat variacion_y = -(movimiento_relativo_y / 50);
                _camara->mover(TipoMovimiento::Crane, &variacion_y);
                break;
            }

            //------------------------------
            case TipoMovimiento::Orbit: {
                //------------------------------

                //Directamente se mueve la cámara con el movimiento relativo de X o Z
                GLfloat variacion_y = movimiento_relativo_y / 2;
                GLfloat variacion_x = movimiento_relativo_x / 2;
                _camara->mover(TipoMovimiento::Orbit, &variacion_x, &variacion_y);
                break;
            }

            default: ;
        }
    }


    /**
     * --------------------------------------
     *          PATRÓN OBSERVADOR
     * --------------------------------------
     */


    /**
     * Función para reaccionar ante peticiones de datos de las ventanas o cambios en las ventanas
     * @param t
     * @param ...
     */
    void Renderer::wakeUp(TipoVentana t, bool ventana_pidiendo, ...) {
        /**
         * ----------------------------------------------
         *          RENDERER ----> VENTANAS
         * ----------------------------------------------
         */

        if (ventana_pidiendo) {
            //Si la ventana está pidiendo atributos, según la que sea, se le trasfieren los datos necesarios
            //La ventana dará por parámetro los punteros que han de ser actualizados

            //En caso contrario, la ventana solo está avisando al Renderer de que algo cambió

            switch (t) {
                case TipoVentana::V_Selecc_Color_Fondo: {
                    //Pasa el color que tendrá el fondo
                    std::va_list args;
                    va_start(args, ventana_pidiendo);

                    GLfloat *colorFondoVentana = va_arg(args, GLfloat*);

                    colorFondoVentana[0] = _colorFondo[0];
                    colorFondoVentana[1] = _colorFondo[1];
                    colorFondoVentana[2] = _colorFondo[2];
                    colorFondoVentana[3] = _colorFondo[3];

                    va_end(args);

                    break;
                }
                case TipoVentana::V_Manejo_Camara: {
                    std::va_list args;
                    va_start(args, ventana_pidiendo);

                    GLfloat *angulo = va_arg(args, GLfloat*);

                    //Ventana necesita una dirección de memoria por referencia, no un valor (porque luego podrá modificar
                    //el tipo de movimiento de la cámara mediante el desplegable)
                    TipoMovimiento **t_movimiento = va_arg(args, TipoMovimiento**);

                    *angulo = _camara->getAnguloVision();
                    *t_movimiento = _camara->getTipoMovimientoActual();

                    va_end(args);
                    break;
                }
                case TipoVentana::V_Trasformaciones_Modelos: {
                    std::va_list args;
                    va_start(args, ventana_pidiendo);

                    std::vector<const char*>* nombresModelos = va_arg(args, std::vector<const char*>*);

                    nombresModelos->clear();
                    for (Modelo* modelo : _modelos) {
                        nombresModelos->push_back(modelo->_nombreModelo.c_str());
                    }

                    va_end(args);
                    break;
                }

                case TipoVentana::V_Gestion_Materiales: {
                    std::va_list args;
                    va_start(args, ventana_pidiendo);

                    bool* esta_pidiendo_materiales = va_arg(args, bool*);

                    if (*esta_pidiendo_materiales) {
                        std::vector<Material*>* materiales = va_arg(args, std::vector<Material*>*);
                        for (Material* material : _materiales) {
                            materiales->push_back(material);
                        }
                    }else {
                        std::vector<const char*>* nombresModelos = va_arg(args, std::vector<const char*>*);
                        nombresModelos->clear();
                        for (Modelo* modelo : _modelos) {
                            nombresModelos->push_back(modelo->_nombreModelo.c_str());
                        }
                    }

                    va_end(args);
                    break;
                }
                case TipoVentana::V_Visualizacion_Modelos: {
                    std::va_list args;
                    va_start(args, ventana_pidiendo);

                    int* modo_visualizacion = va_arg(args, int*);

                    if (_modoVisualizacion == ModoVisualizacion::MODELOS_CON_TEXTURA_Y_NM) {
                        *modo_visualizacion = 3;
                    }
                    else if (_modoVisualizacion == ModoVisualizacion::MODELOS_CON_TEXTURA) {
                        *modo_visualizacion = 2;
                    }else if (_modoVisualizacion == ModoVisualizacion::MODELOS_RELLENOS){
                        *modo_visualizacion = 1;
                    }
                    else {
                        *modo_visualizacion = 0;
                    }

                    va_end(args);
                    break;
                }
                case TipoVentana::V_Gestion_Luces: {
                    std::va_list args;
                    va_start(args, ventana_pidiendo);

                    std::vector<Luz*>* luces = va_arg(args, std::vector<Luz*>*);
                    for (Luz* luz : _luces) {
                        luces->push_back(luz);
                    }

                    va_end(args);
                    break;
                }

                case TipoVentana::V_Gestion_Texturas: {
                    std::va_list args;
                    va_start(args, ventana_pidiendo);

                    PAG::TipoAccionTextura* tipo_accion = va_arg(args, PAG::TipoAccionTextura*);

                    switch (*tipo_accion) {
                        case (TipoAccionTextura::Pedir_datos): {

                            bool* esta_pidiendo_texturas = va_arg(args, bool*);

                            if (*esta_pidiendo_texturas) {
                                std::vector<Textura*>* texturas = va_arg(args, std::vector<Textura*>*);
                                for (Textura* textura : _texturas) {
                                    texturas->push_back(textura);
                                }
                            }else {
                                std::vector<const char*>* nombresModelos = va_arg(args, std::vector<const char*>*);
                                nombresModelos->clear();
                                for (Modelo* modelo : _modelos) {
                                    nombresModelos->push_back(modelo->_nombreModelo.c_str());
                                }
                            }
                            break;
                        }

                        case (TipoAccionTextura::Comprobar_modo_visualizacion_renderer): {
                            bool* mostrarVentana = va_arg(args, bool*);

                            if (_modoVisualizacion == ModoVisualizacion::MODELOS_CON_TEXTURA || _modoVisualizacion == ModoVisualizacion::MODELOS_CON_TEXTURA_Y_NM) {
                                *mostrarVentana = true;
                            }else {
                                *mostrarVentana = false;
                            }
                            break;
                        }

                        default: ;
                    }

                    va_end(args);
                    break;
                }

                case TipoVentana::V_Gestion_NM: {
                    std::va_list args;
                    va_start(args, ventana_pidiendo);

                    PAG::TipoAccionTextura* tipo_accion = va_arg(args, PAG::TipoAccionTextura*);

                    switch (*tipo_accion) {
                        case (TipoAccionTextura::Pedir_datos): {
                            bool* esta_pidiendo_texturas = va_arg(args, bool*);

                            if (*esta_pidiendo_texturas) {
                                std::vector<Textura*>* mapaNormales = va_arg(args, std::vector<Textura*>*);
                                for (Textura* mapaNormal : _mapasNormales) {
                                    mapaNormales->push_back(mapaNormal);
                                }
                            }else {
                                std::vector<const char*>* nombresModelos = va_arg(args, std::vector<const char*>*);
                                nombresModelos->clear();
                                for (Modelo* modelo : _modelos) {
                                    nombresModelos->push_back(modelo->_nombreModelo.c_str());
                                }
                            }
                            break;
                        }

                        case (TipoAccionTextura::Comprobar_modo_visualizacion_renderer): {
                            bool* mostrarVentana = va_arg(args, bool*);

                            if (_modoVisualizacion == ModoVisualizacion::MODELOS_CON_TEXTURA_Y_NM) {
                                *mostrarVentana = true;
                            }else {
                                *mostrarVentana = false;
                            }
                            break;
                        }

                        default: ;
                    }

                    va_end(args);
                    break;
                }
            }

            /**
             * ----------------------------------------------
             *          VENTANAS ----> RENDERER
             * ----------------------------------------------
             */
        } else {
            switch (t) {
                case TipoVentana::V_Selecc_Color_Fondo: {
                    //Pasa el color que tendrá el fondo
                    std::va_list args;
                    va_start(args, ventana_pidiendo);

                    GLfloat *colorFondoVentana = va_arg(args, GLfloat*);

                    _colorFondo[0] = colorFondoVentana[0];
                    _colorFondo[1] = colorFondoVentana[1];
                    _colorFondo[2] = colorFondoVentana[2];
                    _colorFondo[3] = colorFondoVentana[3];

                    va_end(args);

                    break;
                }
                case TipoVentana::V_Carga_Modelo_Shaders: {
                    //Pasará el nombre de los shaders
                    std::va_list args;
                    va_start(args, ventana_pidiendo);

                    std::string nombreModelo(va_arg(args, char*));
                    std::string rutaModelo(va_arg(args, char*));
                    std::string nombreShader(va_arg(args, char*));

                    if (!nombreShader.empty() && !rutaModelo.empty()) {
                        if (comprobar_modelos_mismo_nombre(nombreModelo)) {
                            try {
                                //Cargamos el modelo en una posición aleatoria (si no hay uno que tenga ya el mismo nombre)
                                // Distribución entre -0.5 y 0.5 para ver las luces
                                std::uniform_real_distribution<float> distribucion(-0.5f, 0.5f);

                                // Generar coordenadas aleatorias
                                float x = distribucion(_genRandomPos);
                                float y = distribucion(_genRandomPos);
                                float z = distribucion(_genRandomPos);

                                Modelo *modelo = new Modelo(nombreModelo, rutaModelo.c_str(), nombreShader, {x,y,z});

                                //Una vez se ha cargado bien, lo añadimos al vector de modelos
                                if (modelo) {
                                    std::cout << "Se ha añadido un nuevo modelo: " << nombreModelo << std::endl;
                                    _modelos.push_back(modelo);
                                    _esNecesarioRecalcularShaderMaps = true;
                                }else {
                                    std::cout << "--------------------\n" << "EXCEPCIÓN: " << "No se pudo cargar el modelo" <<
                                        "\n--------------------\n" << std::endl;
                                }
                            } catch (std::exception &e) {
                                std::cout << "--------------------\n" << "EXCEPCIÓN: " << e.what() <<
                                        "\n--------------------\n" << std::endl;
                            }
                        } else {
                            std::cout << "--------------------\n" << "EXCEPCIÓN: " <<
                                    "Ya hay un modelo con el nombre: " << nombreModelo <<
                                    "\n--------------------\n" << std::endl;
                        }
                    } else {
                        std::cout << "--------------------\n" << "EXCEPCIÓN: " <<
                                "No se ha insertado nombre de shader"
                                "o nombre de modelo" <<
                                "\n--------------------\n" << std::endl;
                    }

                    va_end(args);
                    break;
                }
                case TipoVentana::V_Manejo_Camara: {
                    std::va_list args;
                    va_start(args, ventana_pidiendo);

                    //Se actualizarían los parámetros de la cámara según el tipo
                    switch (*_camara->getTipoMovimientoActual()) {
                        case(TipoMovimiento::Zoom): {
                            GLfloat *angulo = va_arg(args, GLfloat*);
                            _camara->mover(TipoMovimiento::Zoom, angulo);
                            break;
                        }
                        case(TipoMovimiento::Pan): {
                            GLfloat *variacion = va_arg(args, GLfloat*);
                            _camara->mover(TipoMovimiento::Pan, variacion);
                            break;
                        }
                        case(TipoMovimiento::Tilt): {
                            GLfloat *variacion = va_arg(args, GLfloat*);
                            _camara->mover(TipoMovimiento::Tilt, variacion);
                            break;
                        }
                        case(TipoMovimiento::Dolly): {
                            GLfloat *variacion_x = va_arg(args, GLfloat*);
                            GLfloat *variacion_z = va_arg(args, GLfloat*);
                            _camara->mover(TipoMovimiento::Dolly, variacion_x, variacion_z);
                            break;
                        }
                        case(TipoMovimiento::Crane): {
                            GLfloat *variacion_y = va_arg(args, GLfloat*);
                            _camara->mover(TipoMovimiento::Crane, variacion_y);
                            break;
                        }
                        case(TipoMovimiento::Orbit): {
                            GLfloat *variacion_latitud = va_arg(args, GLfloat*);
                            GLfloat *variacion_longitud = va_arg(args, GLfloat*);
                            _camara->mover(TipoMovimiento::Orbit, variacion_latitud, variacion_longitud);
                            break;
                        }
                    }

                    va_end(args);
                    break;
                }
                case TipoVentana::V_Trasformaciones_Modelos: {
                    std::va_list args;
                    va_start(args, ventana_pidiendo);

                    /**
                     *  La ventana pasa (TipoAccion, nombreModelo, y params necesarios)
                     */

                    PAG::TipoAccionModelo* tipo_accion = va_arg(args, PAG::TipoAccionModelo*);
                    std::string * nombreModelo = va_arg(args, std::string*);

                    //Se actualizarían los parámetros de la cámara según el tipo
                    if (*tipo_accion == TipoAccionModelo::Borrar_modelo) {
                        if (borrar_modelo_por_nombre(*nombreModelo)){
                            _esNecesarioRecalcularShaderMaps = true;
                        }

                    }else {
                        //Es una transformación (basta con multiplicar la matriz)
                        glm::mat4* transformacion = va_arg(args, glm::mat4*);
                        obtener_modelo_por_nombre(*nombreModelo)->aplicarTransformacion(*tipo_accion, *transformacion);
                        _esNecesarioRecalcularShaderMaps = true;
                    }
                    break;
                }
                case TipoVentana::V_Gestion_Materiales: {
                    std::va_list args;
                    va_start(args, ventana_pidiendo);

                    PAG::TipoAccionMaterial* tipo_accion = va_arg(args, PAG::TipoAccionMaterial*);

                    switch (*tipo_accion) {
                        case (TipoAccionMaterial::Anadir_material): {
                            //Atributos de material
                            std::string nombreMaterial(va_arg(args, char*));
                            glm::vec3* colorAmbiental = va_arg(args, glm::vec3*);
                            glm::vec3* colorDifuso = va_arg(args, glm::vec3*);
                            glm::vec3* colorEspecular = va_arg(args, glm::vec3*);
                            GLfloat* brillo = va_arg(args, GLfloat*);


                            //Añadimos el material (si el nombre no existe)
                            if (comprobar_materiales_mismo_nombre(nombreMaterial)) {
                                _materiales.push_back(new Material(nombreMaterial, *colorAmbiental, *colorDifuso, *colorEspecular, *brillo));
                                std::cout << "Se ha añadido un nuevo material: " << nombreMaterial << std::endl;
                            }else {
                                std::cout << "--------------------\n" << "EXCEPCIÓN: " <<
                                        "Ya hay un material con el nombre: " << nombreMaterial <<
                                        "\n--------------------\n" << std::endl;
                            }
                            break;
                        }
                        case TipoAccionMaterial::Borrar_material: {

                            std::string nombreMaterial(va_arg(args, char*));

                            desasignarMaterialModelos(nombreMaterial);
                            borrar_material_por_nombre(nombreMaterial);

                            break;
                        }

                        case TipoAccionMaterial::Asignar_material: {

                            std::string nombreMaterial_asignar(va_arg(args, char*));
                            std::string nombreModelo_asignar(va_arg(args, char*));

                            Material* material_asignar = obtener_material_por_nombre(nombreMaterial_asignar);
                            Modelo* modelo_asignar = obtener_modelo_por_nombre(nombreModelo_asignar);

                            if (material_asignar != nullptr && modelo_asignar != nullptr) {
                                modelo_asignar->asignarMaterial(material_asignar);
                            }else {
                                std::cout << "--------------------\n" << "EXCEPCIÓN: " <<
                                        "El nombre del material o del modelo no existen para su asignación. Estos son: "
                                        << nombreMaterial_asignar << " <--> " << nombreModelo_asignar <<
                                        "\n--------------------\n" << std::endl;
                            }

                            break;
                        }
                    }


                    va_end(args);
                    break;
                }

                case TipoVentana::V_Visualizacion_Modelos: {
                    std::va_list args;
                    va_start(args, ventana_pidiendo);

                    int *modoVisualizacion = va_arg(args, int*);

                    if (*modoVisualizacion == 3) {
                        _modoVisualizacion = ModoVisualizacion::MODELOS_CON_TEXTURA_Y_NM;
                    }
                    else if (*modoVisualizacion == 2) {
                        _modoVisualizacion = ModoVisualizacion::MODELOS_CON_TEXTURA;
                    }
                    else if (*modoVisualizacion == 1) {
                        _modoVisualizacion = ModoVisualizacion::MODELOS_RELLENOS;
                    }else {
                        _modoVisualizacion = ModoVisualizacion::MODELOS_ALAMBRE;
                    }

                    va_end(args);
                    break;
                }

                case TipoVentana::V_Gestion_Luces: {
                    std::va_list args;
                    va_start(args, ventana_pidiendo);

                    PAG::TipoAccionLuz* tipo_accion = va_arg(args, PAG::TipoAccionLuz*);

                    switch (*tipo_accion) {
                        case TipoAccionLuz::Anadir_luz: {
                            //Atributos de la luz
                            TipoLuz* tipo_luz = va_arg(args, TipoLuz*);
                            std::string nombreLuz(va_arg(args, char*));
                            PropiedadesLuz* propiedades_luz = va_arg(args, PropiedadesLuz*);

                            //Añadimos la luz (si el nombre no existe)
                            if (comprobar_luces_mismo_nombre(nombreLuz)) {
                                _luces.push_back(new Luz(nombreLuz, *propiedades_luz, *tipo_luz));
                                std::cout << "Se ha añadido una nueva luz: " << nombreLuz << std::endl;
                                _esNecesarioRecalcularShaderMaps = true;
                            }else {
                                std::cout << "--------------------\n" << "EXCEPCIÓN: " <<
                                        "Ya hay una luz con el nombre: " << nombreLuz <<
                                        "\n--------------------\n" << std::endl;
                            }
                            break;
                        }

                        case TipoAccionLuz::Cambio_Sombra: {
                            _esNecesarioRecalcularShaderMaps = true;
                            break;
                        }

                        case TipoAccionLuz::Borrar_luz: {

                            std::string nombreLuz(va_arg(args, char*));

                            std::cout << "Borrando luz: " << nombreLuz<< std::endl;
                            if (borrar_luz_por_nombre(nombreLuz)) {
                                _esNecesarioRecalcularShaderMaps = true;
                            }

                            break;
                        }

                        case TipoAccionLuz::Encender_apagar: {

                            std::string nombreLuz(va_arg(args, char*));

                            Luz* luz_encender_apagar = obtener_luz_por_nombre(nombreLuz);
                            if (luz_encender_apagar != nullptr) {
                                luz_encender_apagar->encendida_apagada();
                            }

                            break;
                        }
                        default:;
                    }
                    va_end(args);
                    break;
                }

                case TipoVentana::V_Gestion_Texturas: {
                    std::va_list args;
                    va_start(args, ventana_pidiendo);

                    PAG::TipoAccionTextura* tipo_accion = va_arg(args, PAG::TipoAccionTextura*);

                    switch (*tipo_accion) {
                        case (TipoAccionTextura::Anadir_textura): {
                            //Atributos de la textura
                            std::string nombreTextura(va_arg(args, char*));
                            std::string rutaTextura(va_arg(args, char*));

                            //Añadimos la textura (si el nombre no existe)
                            if (comprobar_texturas_mismo_nombre(nombreTextura)) {
                                try {
                                    _texturas.push_back(new Textura(nombreTextura, rutaTextura));
                                    std::cout << "Se ha añadido una nueva textura: " << nombreTextura << std::endl;
                                }catch (std::runtime_error e) {
                                    std::cout << "--------------------\n" << "EXCEPCIÓN: " <<
                                        "Error en textura: " << e.what() <<
                                        "\n--------------------\n" << std::endl;
                                }
                            }else {
                                std::cout << "--------------------\n" << "EXCEPCIÓN: " <<
                                        "Ya hay una textura con el nombre: " << nombreTextura <<
                                        "\n--------------------\n" << std::endl;
                            }
                            break;
                        }
                        case TipoAccionTextura::Borrar_textura: {

                            std::string nombreTextura(va_arg(args, char*));

                            desasignarTexturaModelos(nombreTextura);
                            borrar_textura_por_nombre(nombreTextura);

                            break;
                        }

                        case TipoAccionTextura::Asignar_textura: {

                            std::string nombreTextura_asignar(va_arg(args, char*));
                            std::string nombreModelo_asignar(va_arg(args, char*));

                            Textura* textura_asignar = obtener_textura_por_nombre(nombreTextura_asignar);
                            Modelo* modelo_asignar = obtener_modelo_por_nombre(nombreModelo_asignar);

                            if (textura_asignar != nullptr && modelo_asignar != nullptr) {
                                modelo_asignar->asignarTextura(textura_asignar);
                                std::cout << "Se ha asignado la textura: " << nombreTextura_asignar <<
                                            " a el modelo " << nombreModelo_asignar << std::endl;
                            }else {
                                std::cout << "--------------------\n" << "EXCEPCIÓN: " <<
                                        "El nombre de la textura o del modelo no existen para su asignación. Estos son: "
                                        << nombreTextura_asignar << " <--> " << nombreModelo_asignar <<
                                        "\n--------------------\n" << std::endl;
                            }

                            break;
                        }
                    }

                    va_end(args);
                    break;
                }

                case TipoVentana::V_Gestion_NM: {
                    std::va_list args;
                    va_start(args, ventana_pidiendo);

                    PAG::TipoAccionTextura* tipo_accion = va_arg(args, PAG::TipoAccionTextura*);

                    switch (*tipo_accion) {
                        case (TipoAccionTextura::Anadir_textura): {
                            //Atributos de la textura
                            std::string nombreTextura(va_arg(args, char*));
                            std::string rutaTextura(va_arg(args, char*));

                            //Añadimos la textura (si el nombre no existe)
                            if (comprobar_mapaNormales_mismo_nombre(nombreTextura)) {
                                try {
                                    _mapasNormales.push_back(new Textura(nombreTextura, rutaTextura));
                                    std::cout << "Se ha añadido una nueva textura: " << nombreTextura << std::endl;
                                }catch (std::runtime_error e) {
                                    std::cout << "--------------------\n" << "EXCEPCIÓN: " <<
                                        "Error en textura: " << e.what() <<
                                        "\n--------------------\n" << std::endl;
                                }
                            }else {
                                std::cout << "--------------------\n" << "EXCEPCIÓN: " <<
                                        "Ya hay una textura con el nombre: " << nombreTextura <<
                                        "\n--------------------\n" << std::endl;
                            }
                            break;
                        }
                        case TipoAccionTextura::Borrar_textura: {

                            std::string nombreTextura(va_arg(args, char*));

                            desasignarMapaNormalesModelos(nombreTextura);
                            borrar_mapaNormales_por_nombre(nombreTextura);

                            break;
                        }

                        case TipoAccionTextura::Asignar_textura: {

                            std::string nombreTextura_asignar(va_arg(args, char*));
                            std::string nombreModelo_asignar(va_arg(args, char*));

                            Textura* textura_asignar = obtener_mapaNormales_por_nombre(nombreTextura_asignar);
                            Modelo* modelo_asignar = obtener_modelo_por_nombre(nombreModelo_asignar);

                            if (textura_asignar != nullptr && modelo_asignar != nullptr) {
                                modelo_asignar->asignarTexturaNormalMapping(textura_asignar);
                                std::cout << "Se ha asignado la textura: " << nombreTextura_asignar <<
                                            " a el modelo " << nombreModelo_asignar << std::endl;
                            }else {
                                std::cout << "--------------------\n" << "EXCEPCIÓN: " <<
                                        "El nombre de la textura o del modelo no existen para su asignación. Estos son: "
                                        << nombreTextura_asignar << " <--> " << nombreModelo_asignar <<
                                        "\n--------------------\n" << std::endl;
                            }

                            break;
                        }
                    }

                    va_end(args);
                    break;
                }
                default: ;
            }
        }
    }


    /**
     * Función para comprobar si ya hay un modelo con un nombre determinado
     */
    bool Renderer::comprobar_modelos_mismo_nombre(const std::string& nombreModelo) {
        for (Modelo *modelo: _modelos) {
            if (modelo->_nombreModelo == nombreModelo) {
                return false;
            }
        }
        return true;
    }

    /**
     * Función para comprobar si ya hay un modelo con un nombre determinado
     */
    bool Renderer::comprobar_materiales_mismo_nombre(const std::string& nombreModelo) {
        for (Material *material: _materiales) {
            if (material->nombre == nombreModelo) {
                return false;
            }
        }
        return true;
    }

    /**
     * Función para borrar un modelo por nombre
     */
    bool Renderer::borrar_modelo_por_nombre(const std::string& nombreModelo) {
        for (int i=0; i<_modelos.size(); i++) {
            if (_modelos[i]->_nombreModelo == nombreModelo) {

                std::cout << "Se ha borrado " << _modelos[i]->_nombreModelo << std::endl;

                delete _modelos[i];
                _modelos[i] = nullptr;
                _modelos.erase(_modelos.begin() + i);
                return true;
            }
        }
        return false;
    }


    /**
     * Función para obtener un modelo por nombre
     */
    Modelo *Renderer::obtener_modelo_por_nombre(const std::string &nombreModelo) const {
        for (Modelo* _modelo : _modelos) {
            if (_modelo->_nombreModelo == nombreModelo) {
                return _modelo;
            }
        }

        return nullptr;
    }


    /**
     * Función para obtener un material por nombre
     */
    void Renderer::desasignarMaterialModelos(const std::string &nombreMaterial) const {
        for (Modelo* _modelo : _modelos) {
            if (_modelo->obtenerMaterial() != nullptr && _modelo->obtenerMaterial()->nombre == nombreMaterial) {
                _modelo->eliminarMaterial();
            }
        }
    }

    /**
     * Función para borrar un material por nombre
     */
    void Renderer::borrar_material_por_nombre(const std::string &nombreMaterial) {
        for (int i=0; i<_materiales.size(); i++) {
            if (_materiales[i]->nombre == nombreMaterial) {
                delete _materiales[i];
                _materiales[i] = nullptr;
                _materiales.erase(_materiales.begin() + i);

                std::cout << "Se ha borrado el material " << nombreMaterial << std::endl;
                return;
            }
        }
    }

    /**
     * Función para obtener un material por nombre
     */
    Material *Renderer::obtener_material_por_nombre(const std::string &nombreMaterial) const {
        for (Material * _material : _materiales) {
            if (_material->nombre == nombreMaterial) {
                return _material;
            }
        }

        return nullptr;
    }


    /**
     * Función para comprobar si ya hay una luz con un nombre determinado
     */
    bool Renderer::comprobar_luces_mismo_nombre(const std::string& nombreLuz) const {
        for (const Luz *luz: _luces) {
            if (luz->_nombre == nombreLuz) {
                return false;
            }
        }
        return true;
    }


    /**
     * Función para borrar una luz por nombre
     */
    bool Renderer::borrar_luz_por_nombre(const std::string &nombre_luz) {
        for (int i=0; i<_luces.size(); i++) {
            if (_luces[i]->_nombre == nombre_luz) {
                delete _luces[i];
                _luces[i] = nullptr;
                _luces.erase(_luces.begin() + i);

                std::cout << "Se ha borrado la luz " << nombre_luz << std::endl;
                return true;
            }
        }
        return false;
    }


    /**
     * Función para obtener una luz por nombre
     */
    Luz *Renderer::obtener_luz_por_nombre(const std::string &nombreLuz) const {
        for (Luz * _luz : _luces) {
            if (_luz->_nombre == nombreLuz) {
                return _luz;
            }
        }

        return nullptr;
    }



    /**
     * Función para obtener una textura por nombre
     */
    void Renderer::desasignarTexturaModelos(const std::string &nombreTextura) const {
        for (Modelo* _modelo : _modelos) {
            if (_modelo->tieneTextura() && _modelo->obtenerTextura()->nombre == nombreTextura) {
                _modelo->eliminarTextura();
            }
        }
    }

    /**
     * Función para borrar una textura por nombre
     */
    void Renderer::borrar_textura_por_nombre(const std::string &nombreTextura) {
        for (int i=0; i<_texturas.size(); i++) {
            if (_texturas[i]->nombre == nombreTextura) {
                delete _texturas[i];
                _texturas[i] = nullptr;
                _texturas.erase(_texturas.begin() + i);

                std::cout << "Se ha borrado la textura " << nombreTextura << std::endl;
                return;
            }
        }
    }

    /**
     * Función para obtener una textura por nombre
     */
    Textura *Renderer::obtener_textura_por_nombre(const std::string &nombreTextura) const {
        for (Textura * _textura : _texturas) {
            if (_textura->nombre == nombreTextura) {
                return _textura;
            }
        }

        return nullptr;
    }


    /**
     * Función para comprobar si ya hay una textura con un nombre determinado
     */
    bool Renderer::comprobar_texturas_mismo_nombre(const std::string& nombreTextura) {
        for (Textura *textura: _texturas) {
            if (textura->nombre == nombreTextura) {
                return false;
            }
        }
        return true;
    }


    /**
     * Función para obtener un mapa de normales por nombre
     */
    void Renderer::desasignarMapaNormalesModelos(const std::string &nombreMapaNormales) const {
        for (Modelo* _modelo : _modelos) {
            if (_modelo->tieneTexturaNormalMapping() && _modelo->obtenerTexturaNormalMapping()->nombre == nombreMapaNormales) {
                _modelo->eliminarTexturaNormalMapping();
            }
        }
    }

    /**
    * Función para borrar un mapa de normales por nombre
    */
    void Renderer::borrar_mapaNormales_por_nombre(const std::string &nombreMapaNormales) {
        for (size_t i = 0; i < _mapasNormales.size(); i++) {
            if (_mapasNormales[i]->nombre == nombreMapaNormales) {
                delete _mapasNormales[i];
                _mapasNormales.erase(_mapasNormales.begin() + i);

                std::cout << "Se ha borrado el mapa de normales " << nombreMapaNormales << std::endl;
                return;
            }
        }
    }

    /**
     * Función para obtener un mapa de normales por nombre
     */
    Textura *Renderer::obtener_mapaNormales_por_nombre(const std::string &nombreMapaNormales) const {
        for (Textura *mapa : _mapasNormales) {
            if (mapa->nombre == nombreMapaNormales) {
                return mapa;
            }
        }

        return nullptr;
    }

    /**
     * Función para comprobar si ya hay un mapa de normales con un nombre determinado
     * (devuelve true si el nombre está libre, igual que comprobar_texturas_mismo_nombre)
     */
    bool Renderer::comprobar_mapaNormales_mismo_nombre(const std::string &nombreMapaNormales) {
        for (Textura *mapa : _mapasNormales) {
            if (mapa->nombre == nombreMapaNormales) {
                return false;
            }
        }
        return true;
    }



    /**
     * Asociar al FBO la textura de una luz
     */

    void Renderer::conectarTextura_FBO(Luz* luz) const {

        auto idTextura = luz->_idTexturaMapaSombras;

        if (idTextura == nullptr) {
            throw std::runtime_error("No se tiene un id de textura para conectar al FBO");
        }

        glBindFramebuffer(GL_FRAMEBUFFER, _fboSombras);
        glFramebufferTexture2D ( GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, *idTextura, 0);
        glReadBuffer (GL_NONE); // NO necesitamos información de color; sólo la
        glDrawBuffer (GL_NONE); // profundidad
        GLenum estado = glCheckFramebufferStatus (GL_FRAMEBUFFER);
        if ( estado != GL_FRAMEBUFFER_COMPLETE)
        {
            throw std::runtime_error("El FBO no está listo para generar el mapa de sombras.");
        }
    }



    /**
     * Hacer un renderizado del mapa de sombras a partir del shader pag10crearMapaSombra
     * @param luz
     */
    void Renderer::renderizarMapaSombrasLuz(Luz* luz) {

        std::string RUTA_SHADER = "pag10crearMapaSombra";

        if (luz->_idTexturaMapaSombras == nullptr) {
            return;
        }

        //Cargamos el shader program
        try {
            _shaderMapaSombras = ShaderProgram();
            _shaderMapaSombras.creaShaderProgram(RUTA_SHADER);
        } catch (std::exception &e) {
            std::cout << "\n--------------------\n" << "ERROR::SHADER:: " << e.what() <<
                    "\n--------------------\n" << std::endl;
            return;
        }

        glUseProgram(_shaderMapaSombras.id_sp());

        glActiveTexture (GL_TEXTURE0); // Activamos unidad de textura
        glBindTexture (GL_TEXTURE_2D, *luz->_idTexturaMapaSombras); // Asociamos la textura del FBO
        // Sólo borramos profundidad. Ignoramos color
        glClear (GL_DEPTH_BUFFER_BIT);
        // IMPORTANTE: el viewport tiene que tener las dimensiones del mapa de
        // sombras, Y LUEGO HAY QUE DEVOLVERLO A SU TAMAÑO CUANDO SE VAYA A
        // RENDERIZAR LA ESCENA NORMALMENTE
        glViewport(0, 0, _anchoMS, _altoMS);
        // ¡OJO! Cambiamos la función del Z-buffer
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
        // Para evitar el “shadow acne”, eliminamos caras delanteras
        glEnable(GL_CULL_FACE);
        glCullFace(GL_FRONT);

        for (Modelo *modelo: _modelos) {
            {
                glm::mat4 matrizMVP = *luz->mVP * modelo->getMatrizModelado();

                // Aplicar matrizMVP como uniform para el shader program de cálculo de mapas de sombra
                std::string nombreUniformMatrizModVisProy = "matrizModVisProy";
                GLint matrizModVisProy_asignar = glGetUniformLocation(_shaderMapaSombras.id_sp(), nombreUniformMatrizModVisProy.c_str());
                if (matrizModVisProy_asignar != -1) {
                    glUniformMatrix4fv(matrizModVisProy_asignar, 1, GL_FALSE, &matrizMVP[0][0]);
                }

                modelo->Dibujar();
            }
        }
    }

    /**
     * Devolver el framebuffer original
     */
    void Renderer::devolverFrameBuffer() const {
        // IMPORTANTE: Vuelve a activar el frame buffer del sistema de ventanas
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        // IMPORTANTE 2: para renderizar la escena normalmente, hay que volver a
        // cambiar la función del Z-buffer, poniéndola en GL_LEQUAL
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);
        // IMPORTANTE 3: hay que volver a activar el dibujado de las caras
        // delanteras. Esto se puede hacer con...
        glDisable ( GL_CULL_FACE );
        // IMPORTANTE 4: también hay que cambiar las dimensiones del viewport, para
        // para que se ajusten al tamaño real de la ventana
        glViewport(0, 0, anchoVentana, altoVentana);
    }
} // PAG
