#include "Ventanas.h"


namespace PAG {
    /** --------------------------------------------------------
    *  INFO GLOBAL DE LAS VENTANAS (fruto de la clase abstracta)
    *  ---------------------------------------------------------
    */

    //Inicialización de la escala de todas las ventanas
    float PAG::Ventanas::_escalaTexto = 1.0;

    /**
     * Se añade un observador (renderer) para eventos de ventanas
     */
    void Ventanas::addListener(Listener *listener) {
        _renderer_listener = listener;
    }


    /** ---------------------
     *  VENTANA DE MENSAJES
     *  ---------------------
     */

    /**
     * Constructor de ventana de salida de mensajes
     */
    PAG::VentanaMensajes::VentanaMensajes(std::stringstream &textoInicial, float x, float y,
                                          bool minimizada) : _textoSalida(
        textoInicial) {
        this->pos_x = x;
        this->pos_y = y;
        this->minimizada = minimizada;
    }

    /**
     * Dibujar la ventana de salida de mensajes de consola
     */
    void VentanaMensajes::dibujar() {
        //Posicion a dibujar y ventana minimizada
        ImGui::SetNextWindowPos(ImVec2(pos_x, pos_y), ImGuiCond_Once);
        ImGui::SetNextWindowCollapsed(minimizada, ImGuiCond_Once);
        {
            if (ImGui::Begin("Mensajes")) {
                // La ventana está desplegada (aquí no he puesto redimensión automática)

                ImGui::SetWindowFontScale(_escalaTexto); // Escalamos el texto si fuera necesario

                //Pintamos el buffer de texto de salida
                ImGui::TextUnformatted(_textoSalida.str().c_str());
            }

            // Si la ventana no está desplegada, Begin devuelve false
            ImGui::End();
        }
    }


    /** -----------------------------
     *  VENTANA DE SELECCIÓN DE COLOR
     *  -----------------------------
     */

    /**
     * Constructor de ventana de selección de color
     */
    VentanaSelectorColorFondo::VentanaSelectorColorFondo(float x, float y, bool minimizada) {
        this->pos_x = x;
        this->pos_y = y;
        this->minimizada = minimizada;
    }

    /**
     * Dibujar la ventana selección de color
     */
    void VentanaSelectorColorFondo::dibujar() {
        //Posicion a dibujar y ventana minimizada
        ImGui::SetNextWindowPos(ImVec2(pos_x, pos_y), ImGuiCond_Once);
        ImGui::SetNextWindowCollapsed(minimizada, ImGuiCond_Once);
        ImGui::SetNextWindowSize(ImVec2(400, 400), ImGuiCond_Once);

        if (ImGui::Begin("Selector de Color", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            // La ventana está desplegada

            ImGui::SetWindowFontScale(_escalaTexto); // Escalamos el texto si fuera necesario

            //Se coge la variable de color del renderer
            GLfloat colorFondoSeleccionado[4] = {0, 0, 0, 0};

            if (_renderer_listener) {
                _renderer_listener->wakeUp(TipoVentana::V_Selecc_Color_Fondo, true, colorFondoSeleccionado);

                //Variable para comprobar si ha habido un cambio de color (para avisar a observadores)
                bool cambio_color = false;

                ImGui::Text("Selecciona un color:");

                if (ImGui::ColorPicker3("##Color de paleta", (float *) colorFondoSeleccionado,
                                        ImGuiColorEditFlags_PickerHueWheel | ImGuiColorEditFlags_NoSidePreview |
                                        ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoAlpha)) {
                    cambio_color = true;
                }
                ImGui::SameLine(); //Esto hace que aparezcan en la misma línea
                ImGui::BeginGroup(); //Se crea un mismo grupo (para que esto aparezca en la misma línea)
                ImGui::Text("Color Actual");
                ImGui::ColorButton("##ActualColor", *(ImVec4 *) colorFondoSeleccionado, ImGuiColorEditFlags_NoAlpha,
                                   ImVec2(100, 50));
                ImGui::EndGroup();
                if (ImGui::ColorEdit4("HSV como RGB##1", (float *) colorFondoSeleccionado,
                                      ImGuiColorEditFlags_DisplayRGB | ImGuiColorEditFlags_Float)) {
                    cambio_color = true;
                }
                if (ImGui::ColorEdit4("HSV como HSV##1", (float *) colorFondoSeleccionado,
                                      ImGuiColorEditFlags_DisplayHSV | ImGuiColorEditFlags_InputHSV |
                                      ImGuiColorEditFlags_Float)) {
                    cambio_color = true;
                }
                if (ImGui::ColorEdit4("Hexadecimal", (float *) colorFondoSeleccionado,
                                      ImGuiColorEditFlags_DisplayHex | ImGuiColorEditFlags_NoSmallPreview)) {
                    cambio_color = true;
                }

                if (cambio_color) {
                    warn_listeners(colorFondoSeleccionado); //Avisamos a observadores si el color cambió
                }
            }
        }
        // Si la ventana no está desplegada, Begin devuelve false
        ImGui::End();
    }


    /**
     * Avisar a los observadores de un cambio en la ventana de selección de color
     */
    void VentanaSelectorColorFondo::warn_listeners(GLfloat *colorFondoSeleccionado) {
        if (_renderer_listener) {
            _renderer_listener->wakeUp(TipoVentana::V_Selecc_Color_Fondo, false, colorFondoSeleccionado);
        }
    }


    /** -----------------------------
    *  VENTANA DE SELECCIÓN DE ESCALA
    *  -----------------------------
    */

    /**
     * Constructor de ventana de selección de escala
     */
    VentanaSelectorEscala::VentanaSelectorEscala(float x, float y, bool minimizada) {
        this->pos_x = x;
        this->pos_y = y;
        this->minimizada = minimizada;
    }

    /**
     * Dibujar la ventana selección de Escala
     */
    void VentanaSelectorEscala::dibujar() {
        //Posicion a dibujar y ventana minimizada
        ImGui::SetNextWindowPos(ImVec2(pos_x, pos_y), ImGuiCond_Once);
        ImGui::SetNextWindowCollapsed(minimizada, ImGuiCond_Once);
        if (ImGui::Begin("Selector de Escala", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            // La ventana está desplegada

            ImGui::SetWindowFontScale(_escalaTexto); // Escalamos el texto si fuera necesario

            ImGui::Text("Escala de fuente");
            ImGui::SliderFloat("##Escala de fuente", &_escalaTexto, 0.5f, 2.5f);
        }

        // Si la ventana no está desplegada, Begin devuelve false
        ImGui::End();
    }


    /** ------------------------------------------
     *  VENTANA DE SELECCIÓN DE SHADER POR TEXTO
     *  ------------------------------------------
     */

    /**
     * Constructor de ventana de carga de shader
     */
    VentanaCargaModeloYShader::VentanaCargaModeloYShader(float x, float y, bool minimizada) {
        this->pos_x = x;
        this->pos_y = y;
        this->minimizada = minimizada;

        std::string carpetaModelos = "modelos";

        //Buscador de modelos
        _file_browser = ImGui::FileBrowser();
        _file_browser.SetPwd(std::filesystem::current_path() / carpetaModelos);
        _file_browser.SetTitle("Buscador de modelos .obj");
        _file_browser.SetTypeFilters({".obj"});
    }

    /**
     * Dibujar la ventana de carga de shader
     */
    void VentanaCargaModeloYShader::dibujar() {
        //Posicion a dibujar y ventana minimizada
        ImGui::SetNextWindowPos(ImVec2(pos_x, pos_y), ImGuiCond_Once);
        ImGui::SetNextWindowCollapsed(minimizada, ImGuiCond_Once);

        bool _botonCargaPresionado = false;

        if (ImGui::Begin("Cargador de Modelo y Shader", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            // La ventana está desplegada

            ImGui::SetWindowFontScale(_escalaTexto); // Escalamos el texto si fuera necesario

            if (ImGui::Button("Buscar Modelo")) {
                _file_browser.Open();
            }

            if (!_rutaModelo.empty()) {
                ImGui::Text("Nombre de fichero:");
                _nombreModelo = _rutaModelo.substr(_rutaModelo.find_last_of("\\/") + 1);
                ImGui::TextDisabled(_nombreModelo.c_str());
            }

            ImGui::Text("Nombre de fichero de shader:");
            ImGui::InputText("##TextoShader", &_nombreShader, ImGuiInputTextFlags_AutoSelectAll);

            if (!_rutaModelo.empty()) {
                _botonCargaPresionado = ImGui::Button("Cargar");
            }

            if (_rutaModelo.empty()) {
                ImGui::BeginDisabled();
                ImGui::Button("Cargar");
                ImGui::EndDisabled();
            }
        }

        if (_botonCargaPresionado) {
            std::cout << "Modelo a cargar: " << _rutaModelo << std::endl;
            std::cout << "Shader a cargar: " << _nombreShader << std::endl;
            warn_listeners();
        }

        // Si la ventana no está desplegada, Begin devuelve false
        ImGui::End();

        _file_browser.Display();

        if (_file_browser.HasSelected()) {
            _rutaModelo = _file_browser.GetSelected().string();
            _file_browser.ClearSelected();
        }
    }


    /**
     * Avisar a los observadores de un cambio en la ventana de selección de shader
     */
    void VentanaCargaModeloYShader::warn_listeners() const {
        if (_renderer_listener) {
            _renderer_listener->wakeUp(TipoVentana::V_Carga_Modelo_Shaders, false, _nombreModelo.c_str(),
                                       _rutaModelo.c_str(), _nombreShader.c_str());
        }
    }


    /** ------------------------------------------
     *  VENTANA DE MANEJO DE CÁMARA
     *  ------------------------------------------
     */

    const float VentanaCamara::_lim_inf_zoom = 20;
    const float VentanaCamara::_lim_sup_zoom = 120;

    /**
     * Constructor de ventana de manejo de cámara
     */
    VentanaCamara::VentanaCamara(float x, float y, bool minimizada) {
        this->pos_x = x;
        this->pos_y = y;
        this->minimizada = minimizada;
    }

    /**
     * Dibujar la ventana de manejo de cámara
     */
    void VentanaCamara::dibujar() {
        //Posicion a dibujar y ventana minimizada
        ImGui::SetNextWindowPos(ImVec2(pos_x, pos_y), ImGuiCond_Once);
        ImGui::SetNextWindowCollapsed(minimizada, ImGuiCond_Once);
        //Modificadores fijos
        const GLfloat variacion_Pan = 2.0; //Angulo de variación
        const GLfloat variacion_Tilt = 2.0; //Angulo de variación
        const GLfloat traslacion_X = 0.1; //Variación de traslación (X)
        const GLfloat traslacion_Y = 0.1; //Variación de traslación (Y)
        const GLfloat traslacion_Z = 0.1; //Variación de traslación (Z)
        const GLfloat variacion_Orbit = 2.0; //Angulo de variacion


        if (_renderer_listener) {
            //Recuperamos las variables necesarias para las ventanas desde el Rende
            //rer (actualizadas)
            TipoMovimiento *tipo_movimiento_camara = nullptr;
            GLfloat angulo_Zoom = 0.0;

            _renderer_listener->wakeUp(TipoVentana::V_Manejo_Camara, true, &angulo_Zoom, &tipo_movimiento_camara);

            if (ImGui::Begin("Manejador de cámara", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
                // La ventana está desplegada

                ImGui::SetWindowFontScale(_escalaTexto); // Escalamos el texto si fuera necesario

                ImGui::Text("Movimiento");

                //Este vector funciona porque he puesto el mismo orden que en el enum de Camara.h
                //Es para que muestre el nombre de los enumerados
                const char *movimientos[] = {"Zoom", "Pan", "Tilt", "Dolly", "Crane", "Orbit"};

                //Sacamos el índice que ocupa el tipo de movimiento actual en el enumerado gracias a static_cast
                int movimientoActual = static_cast<int>(*tipo_movimiento_camara);

                //La ejecución entra aquí solo cuando se ha cambiado el tipo de movimiento
                if (ImGui::Combo("##Movimiento", &movimientoActual, movimientos, IM_ARRAYSIZE(movimientos))) {
                    //Se puede hacer la operación inversa a lo anterior (sacar un tipo de movimiento desde un índice (int))
                    *tipo_movimiento_camara = static_cast<TipoMovimiento>(movimientoActual);
                }

                switch (*tipo_movimiento_camara) {
                    case TipoMovimiento::Zoom: {
                        ImGui::Text("Ángulo");
                        bool ha_cambiado_angulo = false;
                        ha_cambiado_angulo = ImGui::SliderFloat("##SliderZoom", &angulo_Zoom, _lim_inf_zoom,
                                                                _lim_sup_zoom, "%2.2fº");

                        if (ha_cambiado_angulo) {
                            _renderer_listener->wakeUp(TipoVentana::V_Manejo_Camara, false, &angulo_Zoom);
                        }
                        break;
                    }
                    case TipoMovimiento::Pan: {
                        ImGui::Text("Dirección");
                        if (ImGui::Button("<- Izquierda", ImVec2(100, 0))) {
                            // Acción al pulsar Izquierda
                            _renderer_listener->wakeUp(TipoVentana::V_Manejo_Camara, false, &variacion_Pan);
                        }

                        ImGui::SameLine();

                        if (ImGui::Button("Derecha ->", ImVec2(100, 0))) {
                            // Acción al pulsar Derecha
                            GLfloat variacion_Pan_der = -variacion_Pan;
                            _renderer_listener->wakeUp(TipoVentana::V_Manejo_Camara, false, &variacion_Pan_der);
                        }
                        break;
                    }
                    case TipoMovimiento::Tilt: {
                        ImGui::Text("Dirección");
                        if (ImGui::Button("^ Arriba ^", ImVec2(100, 0))) {
                            // Acción al pulsar Arriba
                            _renderer_listener->wakeUp(TipoVentana::V_Manejo_Camara, false, &variacion_Tilt);
                        }

                        ImGui::SameLine();

                        if (ImGui::Button("v Abajo v", ImVec2(100, 0))) {
                            // Acción al pulsar Abajo
                            GLfloat variacion_Tilt_der = -variacion_Tilt;
                            _renderer_listener->wakeUp(TipoVentana::V_Manejo_Camara, false, &variacion_Tilt_der);
                        }
                        break;
                    }

                    case TipoMovimiento::Dolly: {
                        ImGui::Text("Dirección");
                        if (ImGui::Button("^ Adelante ^", ImVec2(208, 0))) {
                            GLfloat variacion_X_adelante = 0;
                            GLfloat variacion_Z_adelante = -traslacion_Z;
                            _renderer_listener->wakeUp(TipoVentana::V_Manejo_Camara, false, &variacion_X_adelante,
                                                       &variacion_Z_adelante);
                        }


                        if (ImGui::Button("<- Izquierda", ImVec2(100, 0))) {
                            GLfloat variacion_X_izquierda = -traslacion_X;
                            GLfloat variacion_Z_izquierda = 0;
                            _renderer_listener->wakeUp(TipoVentana::V_Manejo_Camara, false, &variacion_X_izquierda,
                                                       &variacion_Z_izquierda);
                        }

                        ImGui::SameLine();

                        if (ImGui::Button("Derecha ->", ImVec2(100, 0))) {
                            GLfloat variacion_X_derecha = traslacion_X;
                            GLfloat variacion_Z_derecha = 0;
                            _renderer_listener->wakeUp(TipoVentana::V_Manejo_Camara, false, &variacion_X_derecha,
                                                       &variacion_Z_derecha);
                        }

                        if (ImGui::Button("v Atrás v", ImVec2(208, 0))) {
                            GLfloat variacion_X_atras = 0;
                            GLfloat variacion_Z_atras = traslacion_Z;
                            _renderer_listener->wakeUp(TipoVentana::V_Manejo_Camara, false, &variacion_X_atras,
                                                       &variacion_Z_atras);
                        }

                        break;
                    }

                    case TipoMovimiento::Crane: {
                        ImGui::Text("Dirección");
                        if (ImGui::Button("^ Arriba ^", ImVec2(100, 0))) {
                            GLfloat variacion_Y_arriba = traslacion_Y;
                            _renderer_listener->wakeUp(TipoVentana::V_Manejo_Camara, false, &variacion_Y_arriba);
                        }

                        ImGui::SameLine();

                        if (ImGui::Button("v Abajo v", ImVec2(100, 0))) {
                            GLfloat variacion_Y_abajo = -traslacion_Y;
                            _renderer_listener->wakeUp(TipoVentana::V_Manejo_Camara, false, &variacion_Y_abajo);
                        }
                        break;
                    }
                    case TipoMovimiento::Orbit: {
                        ImGui::Text("Latitud");
                        if (ImGui::Button("^ Norte ^", ImVec2(100, 0))) {
                            GLfloat variacion_Norte_longitud = 0;
                            GLfloat variacion_Norte_latitud = variacion_Orbit;
                            _renderer_listener->wakeUp(TipoVentana::V_Manejo_Camara, false, &variacion_Norte_longitud,
                                                       &variacion_Norte_latitud);
                        }

                        ImGui::SameLine();

                        if (ImGui::Button("v Sur v", ImVec2(100, 0))) {
                            GLfloat variacion_Sur_longitud = 0;
                            GLfloat variacion_Sur_latitud = -variacion_Orbit;
                            _renderer_listener->wakeUp(TipoVentana::V_Manejo_Camara, false, &variacion_Sur_longitud,
                                                       &variacion_Sur_latitud);
                        }

                        ImGui::Text("Longitud");
                        if (ImGui::Button("^ Oeste ^", ImVec2(100, 0))) {
                            GLfloat variacion_Oeste_longitud = -variacion_Orbit;
                            GLfloat variacion_Oeste_latitud = 0;
                            _renderer_listener->wakeUp(TipoVentana::V_Manejo_Camara, false, &variacion_Oeste_longitud,
                                                       &variacion_Oeste_latitud);
                        }

                        ImGui::SameLine();

                        if (ImGui::Button("v Este v", ImVec2(100, 0))) {
                            GLfloat variacion_Este_longitud = variacion_Orbit;
                            GLfloat variacion_Este_latitud = 0;
                            _renderer_listener->wakeUp(TipoVentana::V_Manejo_Camara, false, &variacion_Este_longitud,
                                                       &variacion_Este_latitud);
                        }
                        break;
                    }

                    default: ;
                }
            }


            // Si la ventana no está desplegada, Begin devuelve false
            ImGui::End();
        }
    }


    /** ------------------------------------------
     *  VENTANA DE TRASFORMACIONES DE MODELOS
     *  ------------------------------------------
     */


    /**
     * Constructor de ventana de manejo de cámara
     */
    VentanaTrasformacionesModelos::VentanaTrasformacionesModelos(float x, float y, bool minimizada) {
        this->pos_x = x;
        this->pos_y = y;
        this->minimizada = minimizada;
    }

    /**
     * Dibujar la ventana de manejo de cámara
     */
    void VentanaTrasformacionesModelos::dibujar() {
        //Posicion a dibujar y ventana minimizada
        ImGui::SetNextWindowPos(ImVec2(pos_x, pos_y), ImGuiCond_Once);
        ImGui::SetNextWindowCollapsed(minimizada, ImGuiCond_Once);
        if (_renderer_listener) {
            //Recuperamos los modelos que tenga el Renderer (solo sus nombres, ya que no van repes)
            std::vector<const char *> nombreModelos;

            _renderer_listener->wakeUp(TipoVentana::V_Trasformaciones_Modelos, true, &nombreModelos);


            //Buscamos si existe el nombre que se tenía
            bool nombreSigueExistiendo = false;

            for (int i = 0; i < nombreModelos.size(); i++) {
                if (nombreModelos[i] == _nombreModeloSeleccionado) {
                    nombreSigueExistiendo = true;
                }
            }

            if (!nombreSigueExistiendo && !nombreModelos.empty()) {
                //Si se tiene referencia a un objeto anterior que ya no existe, apuntamos al primero que haya (si queda alguno)
                _indiceModeloSeleccionado = 0;
                _nombreModeloSeleccionado = nombreModelos[_indiceModeloSeleccionado];
            }


            //Sacamos el índice que ocupa el tipo de acción actual (como hice con la cámara)
            int i_operacionSeleccionada = static_cast<int>(_operacion_a_realizar);
            const char *transformaciones[] = {
                "Traslacion", "Rotacion en X", "Rotacion en Y", "Rotacion en Z", "Escalado"
            }; //No meto aquí borrado (por motivos obvios)

            if (ImGui::Begin("Transformaciones de modelos", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
                // La ventana está desplegada

                ImGui::SetWindowFontScale(_escalaTexto); // Escalamos el texto si fuera necesario

                if (!nombreModelos.empty()) {
                    ImGui::Text("Modelo seleccionado:               ");

                    //La ejecución entra aquí solo cuando se ha cambiado el tipo de movimiento
                    if (ImGui::Combo("##Modelo seleccionado", &_indiceModeloSeleccionado, nombreModelos.data(),
                                     (int) nombreModelos.size())) {
                        //Al hacer click en una de las opciones, su índice hace referencia al nombre de modelo seleccionado
                        _nombreModeloSeleccionado = nombreModelos[_indiceModeloSeleccionado];
                    }

                    if (_indiceModeloSeleccionado != -1) {
                        ImGui::Text("Transformación:               ");

                        if (ImGui::Combo("##Transformacion seleccionada", &i_operacionSeleccionada, transformaciones,
                                         IM_ARRAYSIZE(transformaciones))) {
                            //Se selecciona una transformacion...
                            _operacion_a_realizar = static_cast<TipoAccionModelo>(i_operacionSeleccionada);
                        }

                        /**
                         *  OPERACIONES DE TRASFORMACIÓN DEL MODELO
                         */

                        switch (_operacion_a_realizar) {
                            case TipoAccionModelo::Traslacion_modelo: {
                                ImGui::Text("Traslacion");
                                ImGui::Separator();

                                ImGui::InputFloat("Traslacion X", &trasl_x_relativa, 0.1f, 1.0f, "%.2f");
                                ImGui::InputFloat("Traslacion Y", &trasl_y_relativa, 0.1f, 1.0f, "%.2f");
                                ImGui::InputFloat("Traslacion Z", &trasl_z_relativa, 0.1f, 1.0f, "%.2f");

                                break;
                            }
                            case TipoAccionModelo::RotacionX_modelo: {
                                ImGui::Text("Rotacion en X");
                                ImGui::Separator();

                                ImGui::InputFloat("Angulo X (grados)", &rot_x, 1.0f, 15.0f, "%.2f");

                                break;
                            }

                            case TipoAccionModelo::RotacionY_modelo: {
                                ImGui::Text("Rotacion en Y");
                                ImGui::Separator();

                                ImGui::InputFloat("Angulo Y (grados)", &rot_y, 1.0f, 15.0f, "%.2f");

                                break;
                            }

                            case TipoAccionModelo::RotacionZ_modelo: {
                                ImGui::Text("Rotacion en Z");
                                ImGui::Separator();

                                ImGui::InputFloat("Angulo Z (grados)", &rot_z, 1.0f, 15.0f, "%.2f");

                                break;
                            }

                            case TipoAccionModelo::Escalado_modelo: {
                                ImGui::Text("Escalado uniforme");
                                ImGui::Separator();

                                ImGui::InputFloat("Factor de escala", &escala, 0.1f, 1.0f, "%.2f");

                                break;
                            }
                            default: ;
                        }
                    }


                    if (ImGui::Button("Borrar Modelo")) {
                        PAG::TipoAccionModelo borrado = PAG::TipoAccionModelo::Borrar_modelo;
                        _renderer_listener->wakeUp(TipoVentana::V_Trasformaciones_Modelos, false, &borrado,
                                                   &_nombreModeloSeleccionado);
                    }

                    ImGui::SameLine();

                    if (ImGui::Button("Transformar")) {
                        glm::mat4 m1;

                        switch (_operacion_a_realizar) {
                            case (TipoAccionModelo::Traslacion_modelo): {
                                m1 = glm::translate(glm::vec3(trasl_x_relativa, trasl_y_relativa, trasl_z_relativa));
                                break;
                            }
                            case (TipoAccionModelo::RotacionX_modelo): {
                                m1 = glm::rotate(glm::radians(rot_x), glm::vec3(1, 0, 0));
                                break;
                            }
                            case (TipoAccionModelo::RotacionY_modelo): {
                                m1 = glm::rotate(glm::radians(rot_y), glm::vec3(0, 1, 0));
                                break;
                            }
                            case (TipoAccionModelo::RotacionZ_modelo): {
                                m1 = glm::rotate(glm::radians(rot_z), glm::vec3(0, 0, 1));
                                break;
                            }
                            case (TipoAccionModelo::Escalado_modelo): {
                                //Considero escalado uniforme
                                m1 = glm::scale(glm::vec3(escala, escala, escala));
                                break;
                            }
                            default: ;
                        }

                        _renderer_listener->wakeUp(TipoVentana::V_Trasformaciones_Modelos, false,
                                                   &_operacion_a_realizar, &_nombreModeloSeleccionado, &m1);

                        //Dejo las variables a 0 para que sea más fácil operar con ellas
                        trasl_x_relativa = 0.0;
                        trasl_y_relativa = 0.0;
                        trasl_z_relativa = 0.0;

                        rot_x = 0.0;
                        rot_y = 0.0;
                        rot_z = 0.0;

                        escala = 1.0;
                    }
                } else {
                    ImGui::Text("          Carga algún modelo           ");
                    _indiceModeloSeleccionado = -1;
                    _nombreModeloSeleccionado = "";
                }
            }

            // Si la ventana no está desplegada, Begin devuelve false
            ImGui::End();
        }
    }


    /** -----------------------------
     *  VENTANA DE GESTIÓN DE MATERIALES
     *  -----------------------------
     */

    /**
     * Constructor de ventana
     */
    VentanaGestionMateriales::VentanaGestionMateriales(float x, float y, bool minimizada) {
        this->pos_x = x;
        this->pos_y = y;
        this->minimizada = minimizada;
    }

    /**
     * Dibujar la ventana
     */
    void VentanaGestionMateriales::dibujar() {
        //Posicion a dibujar y ventana minimizada
        ImGui::SetNextWindowPos(ImVec2(pos_x, pos_y), ImGuiCond_Once);
        ImGui::SetNextWindowCollapsed(minimizada, ImGuiCond_Once);

        if (ImGui::Begin("Gestion de materiales", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            if (ImGui::BeginTabBar("Mis_Pestanas")) {
                //--------------------
                // Pestaña para añadir
                //--------------------
                if (ImGui::BeginTabItem("Añadir")) {
                    _accion_actual = TipoAccionMaterial::Anadir_material;

                    ImGui::Text("Nombre del material");
                    ImGui::InputText("##TextoMaterial", &_nombre_material_anadir, ImGuiInputTextFlags_AutoSelectAll);
                    ImGui::Text("Ambiental (Ka)");
                    ImGui::ColorEdit3("##Ambiental (Ka)", &_colorAmbiental_anadir[0]);
                    ImGui::Text("Difusa (Kd)");
                    ImGui::ColorEdit3("##Difusa (Kd)", &_colorDifuso_anadir[0]);
                    ImGui::Text("Especular (Ks)");
                    ImGui::ColorEdit3("##Especular (Ks)", &_colorEspecular_anadir[0]);
                    ImGui::Text("Brillo");
                    ImGui::SliderFloat("##Brillo (shininess)", &_brillo_anadir, 1.0f, 20.0f, "%.1f");

                    if (ImGui::Button("Añadir") && !_nombre_material_anadir.empty()) {
                        _renderer_listener->wakeUp(TipoVentana::V_Gestion_Materiales, false, &_accion_actual,
                                                   _nombre_material_anadir.c_str(), &_colorAmbiental_anadir,
                                                   &_colorDifuso_anadir,
                                                   &_colorEspecular_anadir, &_brillo_anadir);

                        //Devolvemos las variables a 0
                        _nombre_material_anadir = "";

                        _colorAmbiental_anadir = {0, 0, 0};
                        _colorDifuso_anadir = {0, 0, 0};
                        _colorEspecular_anadir = {0, 0, 0};

                        _brillo_anadir = 1.0f;
                    }

                    ImGui::EndTabItem();
                }


                //-------------------------------
                //Pestaña para modificar o borrar
                //-------------------------------
                if (ImGui::BeginTabItem("Modificar")) {
                    //Recuperamos los materiales que tenga el Renderer (por puntero para que las actualizaciones
                    //se hagan en tiempo real en la ventana)
                    std::vector<Material *> materiales;
                    std::vector<const char *> nombreMateriales;
                    bool estoy_pidiendo_materiales = true;

                    _renderer_listener->wakeUp(TipoVentana::V_Gestion_Materiales, true, &estoy_pidiendo_materiales,
                                               &materiales);


                    //Buscamos si existe el nombre que se tenía
                    bool nombreSigueExistiendo = false;

                    for (Material *material: materiales) {
                        if (material->nombre == _nombreMaterialSeleccionado) {
                            nombreSigueExistiendo = true;
                        }

                        //De paso (en este bucle) relleno los nombres que tendrá el combo
                        nombreMateriales.push_back(material->nombre.c_str());
                    }

                    if (!nombreSigueExistiendo && !materiales.empty()) {
                        //Si se tiene referencia a un objeto anterior que ya no existe, apuntamos al primero que haya (si queda alguno)
                        _indiceMaterialSeleccionado = 0;
                        _nombreMaterialSeleccionado = materiales[_indiceMaterialSeleccionado]->nombre;
                    }

                    if (!materiales.empty()) {
                        ImGui::Text("Tus materiales: ");
                        if (ImGui::Combo("##Material seleccionado", &_indiceMaterialSeleccionado,
                                         nombreMateriales.data(),
                                         (int) materiales.size())) {
                            //Al hacer click en una de las opciones, su índice hace referencia al nombre de modelo seleccionado
                            _nombreMaterialSeleccionado = materiales[_indiceMaterialSeleccionado]->nombre;
                        }

                        if (_indiceMaterialSeleccionado != -1) {
                            ImGui::Text("Ambiental (Ka)");
                            ImGui::ColorEdit3("##Ambiental (Ka)", &materiales[_indiceMaterialSeleccionado]->ka[0]);
                            ImGui::Text("Difusa (Kd)");
                            ImGui::ColorEdit3("##Difusa (Kd)", &materiales[_indiceMaterialSeleccionado]->kd[0]);
                            ImGui::Text("Especular (Ks)");
                            ImGui::ColorEdit3("##Especular (Ks)", &materiales[_indiceMaterialSeleccionado]->ks[0]);
                            ImGui::Text("Brillo");
                            ImGui::SliderFloat("##Brillo (shininess)", &materiales[_indiceMaterialSeleccionado]->brillo,
                                               1.0f, 20.0f, "%.1f");

                            if (ImGui::Button("Borrar material")) {
                                TipoAccionMaterial accion_borrar = TipoAccionMaterial::Borrar_material;
                                _renderer_listener->wakeUp(TipoVentana::V_Gestion_Materiales, false, &accion_borrar,
                                                           materiales[_indiceMaterialSeleccionado]->nombre.c_str());
                            }
                        } else {
                            _indiceMaterialSeleccionado = 0; //La primera iteración, que seleccione al menos el primero
                        }
                    } else {
                        ImGui::Text("     Añade algún material     ");
                        _indiceMaterialSeleccionado = -1;
                        _nombreMaterialSeleccionado = "";
                    }


                    ImGui::EndTabItem();
                }


                //---------------------------------------------
                //Pestaña para asignar el material a un modelo
                //---------------------------------------------
                if (ImGui::BeginTabItem("Asignar")) {
                    _accion_actual = TipoAccionMaterial::Asignar_material;


                    //Duplico fragmento de código para el combo de materiales
                    //-------------------------------------------------------

                    //Recuperamos los materiales que tenga el Renderer (por puntero para que las actualizaciones
                    //se hagan en tiempo real en la ventana)
                    std::vector<Material *> materiales;
                    std::vector<const char *> nombreMateriales;
                    bool estoy_pidiendo_materiales = true;

                    _renderer_listener->wakeUp(TipoVentana::V_Gestion_Materiales, true, &estoy_pidiendo_materiales,
                                               &materiales);

                    for (Material *material: materiales) {
                        nombreMateriales.push_back(material->nombre.c_str());
                    }

                    if (!materiales.empty()) {
                        ImGui::Text("Material seleccionado:               ");

                        if (ImGui::Combo("##Material seleccionado", &_indiceMaterialSeleccionado,
                                         nombreMateriales.data(),
                                         (int) materiales.size())) {
                            //Al hacer click en una de las opciones, su índice hace referencia al nombre de modelo seleccionado
                            _nombreMaterialSeleccionado = materiales[_indiceMaterialSeleccionado]->nombre;
                        }
                    } else {
                        ImGui::Text("   No existe ningún material   ");
                    }

                    //Duplico fragmento de código para la lista de modelos
                    //-------------------------------------------------------

                    std::vector<const char *> nombreModelos;
                    estoy_pidiendo_materiales = false;

                    _renderer_listener->wakeUp(TipoVentana::V_Gestion_Materiales, true, &estoy_pidiendo_materiales,
                                               &nombreModelos);

                    //Se mira si sigue existiendo nombre del modelo (podría ser borrado desde otra ventana)
                    bool nombreSigueExistiendo = false;

                    for (int i = 0; i < nombreModelos.size(); i++) {
                        if (nombreModelos[i] == _nombreModeloSeleccionado) {
                            nombreSigueExistiendo = true;
                        }
                    }

                    if (!nombreSigueExistiendo && !nombreModelos.empty()) {
                        //Si se tiene referencia a un objeto anterior que ya no existe, apuntamos al primero que haya (si queda alguno)
                        _indiceModeloSeleccionado = 0;
                        _nombreModeloSeleccionado = nombreModelos[_indiceModeloSeleccionado];
                    }

                    if (!nombreModelos.empty()) {
                        ImGui::Text("Modelo seleccionado:               ");

                        //La ejecución entra aquí solo cuando se ha cambiado el tipo de movimiento
                        if (ImGui::Combo("##Modelo seleccionado", &_indiceModeloSeleccionado, nombreModelos.data(),
                                         (int) nombreModelos.size())) {
                            //Al hacer click en una de las opciones, su índice hace referencia al nombre de modelo seleccionado
                            _nombreModeloSeleccionado = nombreModelos[_indiceModeloSeleccionado];
                        }
                    } else {
                        ImGui::Text("   No existe ningún modelo   ");
                    }

                    if (ImGui::Button("Asignar material") && !nombreMateriales.empty() && !nombreModelos.empty()) {
                        _renderer_listener->wakeUp(TipoVentana::V_Gestion_Materiales, false, &_accion_actual,
                                                   _nombreMaterialSeleccionado.c_str(),
                                                   _nombreModeloSeleccionado.c_str());
                    }


                    ImGui::EndTabItem();
                }

                ImGui::EndTabBar();
            }
        }
        ImGui::End();
    }


    /** -----------------------------
     *   VENTANA DE GESTION DE MODELOS
     *   -----------------------------
     */

    /**
     * Constructor de ventana de selección de escala
     */
    VentanaVisualizModelos::VentanaVisualizModelos(float x, float y, bool minimizada) {
        this->pos_x = x;
        this->pos_y = y;
        this->minimizada = minimizada;
    }

    /**
     * Dibujar la ventana selección de Escala
     */
    void VentanaVisualizModelos::dibujar() {
        //Posicion a dibujar y ventana minimizada
        ImGui::SetNextWindowPos(ImVec2(pos_x, pos_y), ImGuiCond_Once);
        ImGui::SetNextWindowCollapsed(minimizada, ImGuiCond_Once);

        if (ImGui::Begin("Modo de visualización", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            // La ventana está desplegada

            ImGui::SetWindowFontScale(_escalaTexto); // Escalamos el texto si fuera necesario

            int modoVisualizacion = 0; // NM = 3, TEXTURA = 2, RELLENOS = 1, ALAMBRE = 0

            _renderer_listener->wakeUp(TipoVentana::V_Visualizacion_Modelos, true, &modoVisualizacion);

            ImGui::Text("Modo de visualización de los modelos");
            ImGui::Spacing();

            if (ImGui::RadioButton("Alambre", &modoVisualizacion, 0)) {
                _renderer_listener->wakeUp(TipoVentana::V_Visualizacion_Modelos, false, &modoVisualizacion);
            }

            if (ImGui::RadioButton("Solido", &modoVisualizacion, 1)) {
                _renderer_listener->wakeUp(TipoVentana::V_Visualizacion_Modelos, false, &modoVisualizacion);
            }

            if (ImGui::RadioButton("Textura", &modoVisualizacion, 2)) {
                _renderer_listener->wakeUp(TipoVentana::V_Visualizacion_Modelos, false, &modoVisualizacion);
            }

            if (ImGui::RadioButton("Textura + Normal Mapping", &modoVisualizacion, 3)) {
                _renderer_listener->wakeUp(TipoVentana::V_Visualizacion_Modelos, false, &modoVisualizacion);
            }
        }

        // Si la ventana no está desplegada, Begin devuelve false
        ImGui::End();
    }


    /**  -----------------------------
     *   VENTANA DE GESTION DE LUCES
     *   -----------------------------
     */

    /**
     * Constructor de ventana de selección de escala
     */
    VentanaLuces::VentanaLuces(float x, float y, bool minimizada) {
        this->pos_x = x;
        this->pos_y = y;
        this->minimizada = minimizada;
    }

    /**
     * Dibujar la ventana
     */


    void VentanaLuces::dibujar() {
        //Posicion a dibujar y ventana minimizada
        ImGui::SetNextWindowPos(ImVec2(pos_x, pos_y), ImGuiCond_Once);
        ImGui::SetNextWindowCollapsed(minimizada, ImGuiCond_Once);

        if (ImGui::Begin("Gestion de luces", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            if (ImGui::BeginTabBar("Mis_Pestanas_luces")) {
                //--------------------
                // Pestaña para añadir
                //--------------------
                if (ImGui::BeginTabItem("Añadir")) {
                    _accion_actual = TipoAccionLuz::Anadir_luz;

                    //Este vector funciona porque he puesto el mismo orden que en el enum de Luz.h
                    //Es para que muestre el nombre de los enumerados
                    const char *tipo_luz[] = {"Luz Ambiental", "Luz Puntual", "Luz Direccional", "Foco de luz"};

                    //Sacamos el índice que ocupa el tipo de luz actual en el enumerado gracias a static_cast
                    int tipoActual = static_cast<int>(_tipo_luz_nueva);

                    //La ejecución entra aquí solo cuando se ha cambiado el tipo de luz
                    if (ImGui::Combo("##TipoLuz", &tipoActual, tipo_luz, IM_ARRAYSIZE(tipo_luz))) {
                        //Se puede hacer la operación inversa a lo anterior (sacar un tipo de luz desde un índice (int))
                        _tipo_luz_nueva = static_cast<TipoLuz>(tipoActual);
                    }

                    ImGui::Text("Nombre de la luz");
                    ImGui::InputText("##TextoLuz", &_nombre_luz_anadir, ImGuiInputTextFlags_AutoSelectAll);
                    ImGui::Text("Ambiental (Ia)");
                    ImGui::ColorEdit3("##Ambiental (Ia)", &_propiedades_luz_nueva.Ia[0]);
                    ImGui::Text("Difusa (Id)");
                    ImGui::ColorEdit3("##Difusa (Id)", &_propiedades_luz_nueva.Id[0]);
                    ImGui::Text("Especular (Is)");
                    ImGui::ColorEdit3("##Especular (Is)", &_propiedades_luz_nueva.Is[0]);
                    ImGui::Text("Posicion (p)");
                    ImGui::InputFloat3("##Posicion (p)", &_propiedades_luz_nueva.p[0], "%.2f");
                    ImGui::Text("Direccion (d)");
                    ImGui::InputFloat3("##Direccion (d)", &_propiedades_luz_nueva.d[0], "%.2f");
                    ImGui::Text("Gamma (foco)");
                    ImGui::InputFloat("##Gamma (foco)", &_propiedades_luz_nueva.gamma, 0.1f, 1.0f, "%.2f");
                    ImGui::Text("Factor sf");
                    ImGui::InputFloat("##FactorSF", &_propiedades_luz_nueva.s, 0.1f, 1.0f, "%.2f");

                    if (ImGui::Button("Añadir") && !_nombre_luz_anadir.empty()) {
                        //La dirección (d) no puede ser 0 en caso de una luz direccional o un foco
                        if ((abs(_propiedades_luz_nueva.d[0]) <= 0.00001 && abs(_propiedades_luz_nueva.d[1]) <= 0.00001
                             &&
                             abs(_propiedades_luz_nueva.d[2]) <= 0.00001) && (_tipo_luz_nueva == TipoLuz::Foco_de_Luz
                                                                              || _tipo_luz_nueva ==
                                                                              TipoLuz::Luz_Direccional)) {
                            std::cout << "PRECAUCIÓN, la luz " << _nombre_luz_anadir << " es una luz direccional o foco"
                                    " de luz y no se le ha asignado dirección!!!"
                                    << std::endl;
                        }

                        _renderer_listener->wakeUp(TipoVentana::V_Gestion_Luces, false, &_accion_actual,
                                                   &_tipo_luz_nueva, _nombre_luz_anadir.c_str(),
                                                   &_propiedades_luz_nueva);

                        //Devolvemos las variables a 0
                        _nombre_luz_anadir = "";

                        _propiedades_luz_nueva.Ia = {0, 0, 0};
                        _propiedades_luz_nueva.Id = {0, 0, 0};
                        _propiedades_luz_nueva.Is = {0, 0, 0};

                        _propiedades_luz_nueva.p = {0, 0, 0};
                        _propiedades_luz_nueva.d = {0, 0, 0};

                        _propiedades_luz_nueva.gamma = 0.0f;
                    }

                    ImGui::EndTabItem();
                }


                //-------------------------------
                //Pestaña para modificar o borrar
                //-------------------------------
                if (ImGui::BeginTabItem("Modificar")) {
                    //Recuperamos las luces que tenga el Renderer (por puntero para que las actualizaciones
                    //se hagan en tiempo real en la ventana)
                    std::vector<Luz *> luces;
                    std::vector<const char *> nombreLuces;

                    _renderer_listener->wakeUp(TipoVentana::V_Gestion_Luces, true, &luces);

                    //Implementación similar a la pestaña de modificación de los materiales
                    //Buscamos si existe el nombre que se tenía
                    bool nombreSigueExistiendo = false;

                    for (Luz *luz: luces) {
                        if (luz->_nombre == _nombreLuzSeleccionada) {
                            nombreSigueExistiendo = true;
                        }

                        //De paso (en este bucle) relleno los nombres que tendrá el combo
                        nombreLuces.push_back(luz->_nombre.c_str());
                    }

                    if (!nombreSigueExistiendo && !luces.empty()) {
                        //Si se tiene referencia a un objeto anterior que ya no existe, apuntamos al primero que haya (si queda alguno)
                        _indiceLuzSeleccionada = 0;
                        _nombreLuzSeleccionada = luces[_indiceLuzSeleccionada]->_nombre;
                    }

                    if (!luces.empty()) {
                        ImGui::Text("Tus luces: ");
                        if (ImGui::Combo("##Luz seleccionada", &_indiceLuzSeleccionada, nombreLuces.data(),
                                         (int) luces.size())) {
                            //Al hacer click en una de las opciones, su índice hace referencia al nombre de modelo seleccionado
                            _nombreLuzSeleccionada = luces[_indiceLuzSeleccionada]->_nombre;
                        }

                        if (_indiceLuzSeleccionada != -1) {
                            ImGui::Text("Ambiental (Ia)");
                            ImGui::ColorEdit3("##Ambiental (Ia)", &luces[_indiceLuzSeleccionada]->_propiedades.Ia[0]);
                            ImGui::Text("Difusa (Id)");
                            ImGui::ColorEdit3("##Difusa (Id)", &luces[_indiceLuzSeleccionada]->_propiedades.Id[0]);
                            ImGui::Text("Especular (Is)");
                            ImGui::ColorEdit3("##Especular (Is)", &luces[_indiceLuzSeleccionada]->_propiedades.Is[0]);

                            bool cambiaSombra = false;
                            ImGui::Text("Posicion (p)");
                            if (ImGui::DragFloat3("##Posicion (p)", &luces[_indiceLuzSeleccionada]->_propiedades.p[0],
                                              0.05f, 0.0f, 0.0f, "%.2f")) {
                                cambiaSombra = true;
                            }
                            ImGui::Text("Direccion (d)");
                            if (ImGui::DragFloat3("##Direccion (d)", &luces[_indiceLuzSeleccionada]->_propiedades.d[0],
                                                  0.05f, 0.0f, 0.0f, "%.2f")) {
                                cambiaSombra = true;
                            }

                            ImGui::Text("Gamma (foco)");
                            if (ImGui::DragFloat("##Gamma (foco)", &luces[_indiceLuzSeleccionada]->_propiedades.gamma,
                                                 0.05f, 1.0f, 89.0f, "%.2f")) {
                                cambiaSombra = true;
                            }

                            ImGui::Text("Factor sf");
                            ImGui::DragFloat("##FactorSF", &luces[_indiceLuzSeleccionada]->_propiedades.s,
                                             0.05f, 0.0f, 0.0f, "%.2f");

                            //COMBO (lo he puesto abajo porque la interfaz creo que confunde ponerlo arriba
                            ImGui::Text("Tipos de luz: ");
                            const char *tipo_luz[] = {"Luz Ambiental", "Luz Puntual", "Luz Direccional", "Foco de luz"};
                            _tipo_luz_modificada = luces[_indiceLuzSeleccionada]->_tipoLuz;

                            //Sacamos el índice que ocupa el tipo de luz actual en el enumerado gracias a static_cast
                            int tipoActual = static_cast<int>(_tipo_luz_modificada);

                            //La ejecución entra aquí solo cuando se ha cambiado el tipo de luz
                            if (ImGui::Combo("##TipoLuz", &tipoActual, tipo_luz, IM_ARRAYSIZE(tipo_luz))) {
                                //Se puede hacer la operación inversa a lo anterior (sacar un tipo de luz desde un índice (int))
                                _tipo_luz_modificada = static_cast<TipoLuz>(tipoActual);
                                luces[_indiceLuzSeleccionada]->_tipoLuz = _tipo_luz_modificada;
                                cambiaSombra = true;
                            }

                            if (cambiaSombra) {
                                TipoAccionLuz avisarCambioSombra = TipoAccionLuz::Cambio_Sombra;
                                _renderer_listener->wakeUp(TipoVentana::V_Gestion_Luces, false, &avisarCambioSombra);
                            }

                            if (ImGui::Button("Borrar luz")) {
                                TipoAccionLuz accion_borrar = TipoAccionLuz::Borrar_luz;
                                _renderer_listener->wakeUp(TipoVentana::V_Gestion_Luces, false, &accion_borrar,
                                                           luces[_indiceLuzSeleccionada]->_nombre.c_str());
                            }

                            ImGui::SameLine();

                            //La etiqueta muestra si la luz está encendida o apagada
                            std::string etiqueta_boton_encender_apagar = "Luz encendida";
                            if (!luces[_indiceLuzSeleccionada]->_encendida)
                                etiqueta_boton_encender_apagar = "Luz apagada";

                            if (ImGui::Button(etiqueta_boton_encender_apagar.c_str())) {
                                TipoAccionLuz accion_encender_apagar = TipoAccionLuz::Encender_apagar;
                                _renderer_listener->wakeUp(TipoVentana::V_Gestion_Luces, false, &accion_encender_apagar,
                                                           luces[_indiceLuzSeleccionada]->_nombre.c_str());
                            }
                        } else {
                            _indiceLuzSeleccionada = 0; //La primera iteración, que seleccione al menos el primero
                        }
                    } else {
                        ImGui::Text("     Añade alguna luz     ");
                        _indiceLuzSeleccionada = -1;
                        _nombreLuzSeleccionada = "";
                    }


                    ImGui::EndTabItem();
                }

                ImGui::EndTabBar();
            }
        }
        ImGui::End();
    }


    /** -----------------------------
     *  VENTANA DE GESTIÓN DE TEXTURAS
     *  -----------------------------
     */

    /**
     * Constructor de ventana
     */
    VentanaGestionTexturas::VentanaGestionTexturas(float x, float y, bool minimizada) {
        this->pos_x = x;
        this->pos_y = y;
        this->minimizada = minimizada;

        std::string carpetaTexturas = "texturas";

        //Buscador de modelos
        _file_browser = ImGui::FileBrowser();
        _file_browser.SetPwd(std::filesystem::current_path() / carpetaTexturas);
        _file_browser.SetTitle("Buscador de texturas .png");
        _file_browser.SetTypeFilters({".png"});
    }

    /**
     * Dibujar la ventana
     */
    void VentanaGestionTexturas::dibujar() {
        //Posicion a dibujar y ventana minimizada
        ImGui::SetNextWindowPos(ImVec2(pos_x, pos_y), ImGuiCond_Once);
        ImGui::SetNextWindowCollapsed(minimizada, ImGuiCond_Once);
        ImGui::SetNextWindowSize(ImVec2(350, 0));   //Para que sea legible la ventana

        TipoAccionTextura pedirModoVisualizacion = TipoAccionTextura::Comprobar_modo_visualizacion_renderer;
        bool mostrarVentana = true;
        _renderer_listener->wakeUp(TipoVentana::V_Gestion_Texturas, true, &pedirModoVisualizacion, &mostrarVentana);

        if (mostrarVentana) {
            if (ImGui::Begin("Gestion de texturas", nullptr)) {
                if (ImGui::BeginTabBar("Mis_Pestanas")) {

                    //--------------------
                    // Pestaña para añadir
                    //--------------------
                    if (ImGui::BeginTabItem("Añadir")) {
                        _accion_actual = TipoAccionTextura::Anadir_textura;
                        ImGui::SetWindowFontScale(_escalaTexto); // Escalamos el texto si fuera necesario

                        ImGui::Text("Directorio de textura:");

                        if (ImGui::Button("Buscar Textura")) {
                            _file_browser.Open();
                        }

                        if (!_rutaTextura.empty()) {
                            ImGui::Text("Nombre de fichero:");
                            _nombre_textura_anadir = _rutaTextura.substr(_rutaTextura.find_last_of("\\/") + 1);
                            ImGui::TextDisabled(_nombre_textura_anadir.c_str());
                            _botonCargaPresionado = ImGui::Button("Cargar");
                        }

                        if (_rutaTextura.empty()) {
                            ImGui::BeginDisabled();
                            ImGui::Button("Cargar");
                            ImGui::EndDisabled();
                        }

                        if (_botonCargaPresionado) {
                            std::cout << "Textura a cargar: " << _rutaTextura << std::endl;
                            _renderer_listener->wakeUp(TipoVentana::V_Gestion_Texturas, false, &_accion_actual, _nombre_textura_anadir.c_str(), _rutaTextura.c_str());
                            _rutaTextura.clear();
                            _nombre_textura_anadir.clear();
                            _botonCargaPresionado = false;
                        }

                        ImGui::EndTabItem();
                    }

                    //--------------------
                    // Pestaña para borrar
                    //--------------------
                    if (ImGui::BeginTabItem("Borrar")) {
                        _accion_actual = TipoAccionTextura::Borrar_textura;
                        ImGui::SetWindowFontScale(_escalaTexto); // Escalamos el texto si fuera necesario

                        //Duplico fragmento de código para el combo de texturas
                        //-------------------------------------------------------

                        //Recuperamos las texturas que tenga el Renderer (por puntero para que las actualizaciones
                        //se hagan en tiempo real en la ventana)
                        std::vector<Textura *> texturas;
                        std::vector<const char *> nombreTexturas;
                        bool estoy_pidiendo_textura = true;
                        TipoAccionTextura pedirDatos = TipoAccionTextura::Pedir_datos;

                        _renderer_listener->wakeUp(TipoVentana::V_Gestion_Texturas, true, &pedirDatos, &estoy_pidiendo_textura,
                                                   &texturas);

                        //Buscamos si existe el nombre que se tenía
                        bool nombreSigueExistiendo = false;

                        for (Textura *textura: texturas) {
                            if (textura->nombre == _nombreTexturaSeleccionada) {
                                nombreSigueExistiendo = true;
                            }

                            //De paso (en este bucle) relleno los nombres que tendrá el combo
                            nombreTexturas.push_back(textura->nombre.c_str());
                        }

                        if (!nombreSigueExistiendo && !texturas.empty()) {
                            //Si se tiene referencia a un objeto anterior que ya no existe, apuntamos al primero que haya (si queda alguno)
                            _indiceTexturaSeleccionada = 0;
                            _nombreTexturaSeleccionada = texturas[_indiceTexturaSeleccionada]->nombre;
                        }

                        if (!texturas.empty()) {
                            ImGui::Text("Textura a borrar:");

                            if (ImGui::Combo("##Textura seleccionada", &_indiceTexturaSeleccionada,
                                             nombreTexturas.data(),
                                             (int) texturas.size())) {
                                //Al hacer click en una de las opciones, su índice hace referencia al nombre de textura seleccionada
                                _nombreTexturaSeleccionada = texturas[_indiceTexturaSeleccionada]->nombre;
                                             }

                            if (ImGui::Button("Borrar textura")) {
                                _renderer_listener->wakeUp(TipoVentana::V_Gestion_Texturas, false, &_accion_actual,
                                                       _nombreTexturaSeleccionada.c_str());

                            }

                        } else {
                            ImGui::Text("   No existe ninguna textura   ");
                        }

                        ImGui::EndTabItem();
                    }


                    //---------------------------------------------
                    //Pestaña para asignar la textura a un modelo
                    //---------------------------------------------
                    if (ImGui::BeginTabItem("Asignar")) {
                        _accion_actual = TipoAccionTextura::Asignar_textura;


                        //Duplico fragmento de código para el combo de texturas
                        //-------------------------------------------------------

                        //Recuperamos las texturas que tenga el Renderer (por puntero para que las actualizaciones
                        //se hagan en tiempo real en la ventana)
                        std::vector<Textura *> texturas;
                        std::vector<const char *> nombreTexturas;
                        bool estoy_pidiendo_textura = true;
                        TipoAccionTextura pedirDatos = TipoAccionTextura::Pedir_datos;

                        _renderer_listener->wakeUp(TipoVentana::V_Gestion_Texturas, true, &pedirDatos, &estoy_pidiendo_textura,
                                                   &texturas);

                        for (Textura *textura: texturas) {
                            nombreTexturas.push_back(textura->nombre.c_str());
                        }

                        if (!texturas.empty()) {
                            ImGui::Text("Textura seleccionada:               ");

                            if (ImGui::Combo("##Textura seleccionada", &_indiceTexturaSeleccionada,
                                             nombreTexturas.data(),
                                             (int) texturas.size())) {
                                //Al hacer click en una de las opciones, su índice hace referencia al nombre de textura seleccionada
                                _nombreTexturaSeleccionada = texturas[_indiceTexturaSeleccionada]->nombre;
                                             }
                        } else {
                            ImGui::Text("   No existe ninguna textura   ");
                        }

                        //Duplico fragmento de código para la lista de modelos
                        //-------------------------------------------------------

                        std::vector<const char *> nombreModelos;
                        estoy_pidiendo_textura = false;

                        _renderer_listener->wakeUp(TipoVentana::V_Gestion_Texturas, true, &pedirDatos, &estoy_pidiendo_textura,
                                                   &nombreModelos);

                        //Se mira si sigue existiendo nombre del modelo (podría ser borrado desde otra ventana)
                        bool nombreSigueExistiendo = false;

                        for (int i = 0; i < nombreModelos.size(); i++) {
                            if (nombreModelos[i] == _nombreModeloSeleccionado) {
                                nombreSigueExistiendo = true;
                            }
                        }

                        if (!nombreSigueExistiendo && !nombreModelos.empty()) {
                            //Si se tiene referencia a un objeto anterior que ya no existe, apuntamos al primero que haya (si queda alguno)
                            _indiceModeloSeleccionado = 0;
                            _nombreModeloSeleccionado = nombreModelos[_indiceModeloSeleccionado];
                        }

                        if (!nombreModelos.empty()) {
                            ImGui::Text("Modelo seleccionado:               ");

                            //La ejecución entra aquí solo cuando se ha cambiado el tipo de movimiento
                            if (ImGui::Combo("##Modelo seleccionado", &_indiceModeloSeleccionado, nombreModelos.data(),
                                             (int) nombreModelos.size())) {
                                //Al hacer click en una de las opciones, su índice hace referencia al nombre de modelo seleccionado
                                _nombreModeloSeleccionado = nombreModelos[_indiceModeloSeleccionado];
                                             }
                        } else {
                            ImGui::Text("   No existe ningún modelo   ");
                        }

                        if (ImGui::Button("Asignar textura") && !nombreTexturas.empty() && !nombreModelos.empty()) {
                            _renderer_listener->wakeUp(TipoVentana::V_Gestion_Texturas, false, &_accion_actual,
                                                       _nombreTexturaSeleccionada.c_str(),
                                                       _nombreModeloSeleccionado.c_str());
                        }

                        ImGui::EndTabItem();
                    }
                    ImGui::EndTabBar();
                }
            }
            ImGui::End();

            _file_browser.Display();

            if (_file_browser.HasSelected()) {
                _rutaTextura = _file_browser.GetSelected().string();
                _file_browser.ClearSelected();
            }
        }
    }



    /** -----------------------------
     *  VENTANA DE GESTIÓN DE TEXTURAS DE NORMAL MAPPING
     *  -----------------------------
     */

    /**
     * Constructor de ventana
     */
    VentanaGestionTexturasNM::VentanaGestionTexturasNM(float x, float y, bool minimizada) {
        this->pos_x = x;
        this->pos_y = y;
        this->minimizada = minimizada;

        std::string carpetaNM = "mapas_normales";

        //Buscador de modelos
        _file_browser = ImGui::FileBrowser();
        _file_browser.SetPwd(std::filesystem::current_path() / carpetaNM);
        _file_browser.SetTitle("Buscador de texturas .png");
        _file_browser.SetTypeFilters({".png"});
    }

    /**
     * Dibujar la ventana
     */
    void VentanaGestionTexturasNM::dibujar() {
        //Posicion a dibujar y ventana minimizada
        ImGui::SetNextWindowPos(ImVec2(pos_x, pos_y), ImGuiCond_Once);
        ImGui::SetNextWindowCollapsed(minimizada, ImGuiCond_Once);
        ImGui::SetNextWindowSize(ImVec2(350, 0));   //Para que sea legible la ventana

        TipoAccionTextura pedirModoVisualizacion = TipoAccionTextura::Comprobar_modo_visualizacion_renderer;
        bool mostrarVentana = true;
        _renderer_listener->wakeUp(TipoVentana::V_Gestion_NM, true, &pedirModoVisualizacion, &mostrarVentana);

        if (mostrarVentana) {
            if (ImGui::Begin("Gestion de mapas de normales", nullptr)) {
                if (ImGui::BeginTabBar("Mis_Pestanas")) {

                    //--------------------
                    // Pestaña para añadir
                    //--------------------
                    if (ImGui::BeginTabItem("Añadir")) {
                        _accion_actual = TipoAccionTextura::Anadir_textura;
                        ImGui::SetWindowFontScale(_escalaTexto); // Escalamos el texto si fuera necesario

                        ImGui::Text("Directorio de mapa de normales:");

                        if (ImGui::Button("Buscar mapa de normales")) {
                            _file_browser.Open();
                        }

                        if (!_rutaTextura.empty()) {
                            ImGui::Text("Nombre de fichero:");
                            _nombre_textura_anadir = _rutaTextura.substr(_rutaTextura.find_last_of("\\/") + 1);
                            ImGui::TextDisabled(_nombre_textura_anadir.c_str());
                            _botonCargaPresionado = ImGui::Button("Cargar");
                        }

                        if (_rutaTextura.empty()) {
                            ImGui::BeginDisabled();
                            ImGui::Button("Cargar");
                            ImGui::EndDisabled();
                        }

                        if (_botonCargaPresionado) {
                            std::cout << "Mapa de normales a cargar: " << _rutaTextura << std::endl;
                            _renderer_listener->wakeUp(TipoVentana::V_Gestion_NM, false, &_accion_actual, _nombre_textura_anadir.c_str(), _rutaTextura.c_str());
                            _rutaTextura.clear();
                            _nombre_textura_anadir.clear();
                            _botonCargaPresionado = false;
                        }

                        ImGui::EndTabItem();
                    }

                    //--------------------
                    // Pestaña para borrar
                    //--------------------
                    if (ImGui::BeginTabItem("Borrar")) {
                        _accion_actual = TipoAccionTextura::Borrar_textura;
                        ImGui::SetWindowFontScale(_escalaTexto); // Escalamos el texto si fuera necesario

                        //Duplico fragmento de código para el combo de texturas
                        //-------------------------------------------------------

                        //Recuperamos las texturas que tenga el Renderer (por puntero para que las actualizaciones
                        //se hagan en tiempo real en la ventana)
                        std::vector<Textura *> texturas;
                        std::vector<const char *> nombreTexturas;
                        bool estoy_pidiendo_textura = true;
                        TipoAccionTextura pedirDatos = TipoAccionTextura::Pedir_datos;

                        _renderer_listener->wakeUp(TipoVentana::V_Gestion_NM, true, &pedirDatos, &estoy_pidiendo_textura,
                                                   &texturas);

                        //Buscamos si existe el nombre que se tenía
                        bool nombreSigueExistiendo = false;

                        for (Textura *textura: texturas) {
                            if (textura->nombre == _nombreTexturaSeleccionada) {
                                nombreSigueExistiendo = true;
                            }

                            //De paso (en este bucle) relleno los nombres que tendrá el combo
                            nombreTexturas.push_back(textura->nombre.c_str());
                        }

                        if (!nombreSigueExistiendo && !texturas.empty()) {
                            //Si se tiene referencia a un objeto anterior que ya no existe, apuntamos al primero que haya (si queda alguno)
                            _indiceTexturaSeleccionada = 0;
                            _nombreTexturaSeleccionada = texturas[_indiceTexturaSeleccionada]->nombre;
                        }

                        if (!texturas.empty()) {
                            ImGui::Text("Mapa de normales a borrar:");

                            if (ImGui::Combo("##Mapa de normales seleccionado", &_indiceTexturaSeleccionada,
                                             nombreTexturas.data(),
                                             (int) texturas.size())) {
                                //Al hacer click en una de las opciones, su índice hace referencia al nombre de textura seleccionada
                                _nombreTexturaSeleccionada = texturas[_indiceTexturaSeleccionada]->nombre;
                                             }

                            if (ImGui::Button("Borrar mapa de normales")) {
                                _renderer_listener->wakeUp(TipoVentana::V_Gestion_NM, false, &_accion_actual,
                                                       _nombreTexturaSeleccionada.c_str());

                            }

                        } else {
                            ImGui::Text("   No existe ningún mapa de normales   ");
                        }

                        ImGui::EndTabItem();
                    }


                    //---------------------------------------------
                    //Pestaña para asignar la textura a un modelo
                    //---------------------------------------------
                    if (ImGui::BeginTabItem("Asignar")) {
                        _accion_actual = TipoAccionTextura::Asignar_textura;


                        //Duplico fragmento de código para el combo de texturas
                        //-------------------------------------------------------

                        //Recuperamos las texturas que tenga el Renderer (por puntero para que las actualizaciones
                        //se hagan en tiempo real en la ventana)
                        std::vector<Textura *> texturas;
                        std::vector<const char *> nombreTexturas;
                        bool estoy_pidiendo_textura = true;
                        TipoAccionTextura pedirDatos = TipoAccionTextura::Pedir_datos;

                        _renderer_listener->wakeUp(TipoVentana::V_Gestion_NM, true, &pedirDatos, &estoy_pidiendo_textura,
                                                   &texturas);

                        for (Textura *textura: texturas) {
                            nombreTexturas.push_back(textura->nombre.c_str());
                        }

                        if (!texturas.empty()) {
                            ImGui::Text("Mapa de normales seleccionado:            ");

                            if (ImGui::Combo("##Textura seleccionada", &_indiceTexturaSeleccionada,
                                             nombreTexturas.data(),
                                             (int) texturas.size())) {
                                //Al hacer click en una de las opciones, su índice hace referencia al nombre de textura seleccionada
                                _nombreTexturaSeleccionada = texturas[_indiceTexturaSeleccionada]->nombre;
                                             }
                        } else {
                            ImGui::Text("   No existe ningún mapa de normales   ");
                        }

                        //Duplico fragmento de código para la lista de modelos
                        //-------------------------------------------------------

                        std::vector<const char *> nombreModelos;
                        estoy_pidiendo_textura = false;

                        _renderer_listener->wakeUp(TipoVentana::V_Gestion_NM, true, &pedirDatos, &estoy_pidiendo_textura,
                                                   &nombreModelos);

                        //Se mira si sigue existiendo nombre del modelo (podría ser borrado desde otra ventana)
                        bool nombreSigueExistiendo = false;

                        for (int i = 0; i < nombreModelos.size(); i++) {
                            if (nombreModelos[i] == _nombreModeloSeleccionado) {
                                nombreSigueExistiendo = true;
                            }
                        }

                        if (!nombreSigueExistiendo && !nombreModelos.empty()) {
                            //Si se tiene referencia a un objeto anterior que ya no existe, apuntamos al primero que haya (si queda alguno)
                            _indiceModeloSeleccionado = 0;
                            _nombreModeloSeleccionado = nombreModelos[_indiceModeloSeleccionado];
                        }

                        if (!nombreModelos.empty()) {
                            ImGui::Text("Modelo seleccionado:               ");

                            //La ejecución entra aquí solo cuando se ha cambiado el tipo de movimiento
                            if (ImGui::Combo("##Modelo seleccionado", &_indiceModeloSeleccionado, nombreModelos.data(),
                                             (int) nombreModelos.size())) {
                                //Al hacer click en una de las opciones, su índice hace referencia al nombre de modelo seleccionado
                                _nombreModeloSeleccionado = nombreModelos[_indiceModeloSeleccionado];
                                             }
                        } else {
                            ImGui::Text("   No existe ningún modelo   ");
                        }

                        if (ImGui::Button("Asignar textura") && !nombreTexturas.empty() && !nombreModelos.empty()) {
                            _renderer_listener->wakeUp(TipoVentana::V_Gestion_NM, false, &_accion_actual,
                                                       _nombreTexturaSeleccionada.c_str(),
                                                       _nombreModeloSeleccionado.c_str());
                        }

                        ImGui::EndTabItem();
                    }
                    ImGui::EndTabBar();
                }
            }
            ImGui::End();

            _file_browser.Display();

            if (_file_browser.HasSelected()) {
                _rutaTextura = _file_browser.GetSelected().string();
                _file_browser.ClearSelected();
            }
        }
    }
}
