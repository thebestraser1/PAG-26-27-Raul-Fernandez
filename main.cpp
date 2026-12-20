#include <iostream>
#include <sstream>

// IMPORTANTE: El include de GLAD (que ahora está en renderer) debe estar siempre ANTES de el de GLFW.
// Así todas las funciones (de nuestra versión de OpenGL) podrán ser usadas
#include "Renderer.h"
#include <GLFW/glfw3.h>             // Gestión de ventana y eventos con OpenGL

//Inclusión de ImGui (con ventanas de GLFW y dibujo de OpenGL)
#include "GUI.h"

//Inclusión de ventanas
#include <vector>

#include "Ventanas.h"


// -----------------------------------------------------
// --------------- VARIABLES GLOBALES ------------------
// -----------------------------------------------------

// Variables de ratón para calcular su movimiento relativo (con botón pulsado)

static bool CLICK_PULSADO = false;
static double POS_X_RATON_INICIO_CLICK = -1;
static double POS_Y_RATON_INICIO_CLICK = -1;





// -----------------------------------------------------
// -------------------- CALLBACKS ----------------------
// -----------------------------------------------------

/**
 * Esta función callback será llamada cuando GLFW produzca algún error
 */
void error_callback(int errno, const char *desc) {
    std::string aux(desc);
    std::cout << "Error de GLFW numero " << errno << ": " << aux << std::endl;
}


/**
 * Esta función callback será llamada cada vez que se cambie el tamaño del área de dibujo OpenGL.
 */
void framebuffer_size_callback(GLFWwindow *window, int width, int height) {
    PAG::Renderer::getInstancia().redimensionar(width, height);
    //std::cout << "Callback de redimension llamado" << std::endl;
}



/**
 * Esta función callback será llamada cada vez que se pulse una tecla dirigida al área de dibujo OpenGL.
 */
void key_callback(GLFWwindow *window, int key, int scancode, int action, int mods) {
    //Cierre de ventana
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
    //std::cout << "Callback de tecla llamado" << std::endl;
}

/**
 * Esta función callback será llamada cada vez que se pulse algún botón del ratón sobre el área de dibujo OpenGL.
 */
void mouse_button_callback(GLFWwindow *window, int button, int action, int mods) {
    if (action == GLFW_PRESS) {
        //std::cout << "Pulsado el boton: " << button << std::endl;

        if (button == 1) {
            glfwGetCursorPos(window, &POS_X_RATON_INICIO_CLICK, &POS_Y_RATON_INICIO_CLICK);
            CLICK_PULSADO = true;
        }

        //Tras procesarlo con GLFW, se pasa el callback a ImGui
        ImGuiIO& io = ImGui::GetIO ();
        io.AddMouseButtonEvent ( button, true );

    } else if (action == GLFW_RELEASE) {
        //std::cout << "Soltado el boton: " << button << std::endl;

        if (button == 1) {
            CLICK_PULSADO = false;
        }

        //Tras procesarlo con GLFW, se pasa el callback a ImGui
        ImGuiIO& io = ImGui::GetIO ();
        io.AddMouseButtonEvent ( button, false );
    }
}


/**
 * Callback que permite conocer la posición actual del ratón. Este callback se dedica a calcular
 * el movimiento relativo del ratón (desde la posición anterior a la actual) para realizar modificaciones
 * en la cámara de Renderer.cpp
 *
 * @param window
 * @param xpos /
 * @param ypos
 */
void callback_pos_raton_camara(GLFWwindow* window, double xpos, double ypos) {

    if (CLICK_PULSADO) {
        //Si se ha hecho click, podemos calcular el movimiento relativo

        double movimiento_relativo_x = POS_X_RATON_INICIO_CLICK - xpos;
        double movimiento_relativo_y = POS_Y_RATON_INICIO_CLICK - ypos;

        PAG::Renderer::getInstancia().hacerMovimientoRaton(movimiento_relativo_x, movimiento_relativo_y);

        POS_X_RATON_INICIO_CLICK = xpos;
        POS_Y_RATON_INICIO_CLICK = ypos;
    }
}






/**
 * Callback de cambio de color con rueda del ratón. Va cambiando entre tonalidades de grises
 */

void scroll_color_callback(GLFWwindow *window, double xoffset, double yoffset) {
    GLfloat VARIACION = (GLfloat) yoffset / 10;     //Calculo la variación. En este caso (-0.1 o 0.1)

    //Creamos un vector de 4 para el color actual de la ventana
    GLfloat* color_fondo_renderer = PAG::Renderer::getInstancia().getColorFondo();

    GLfloat rojo = color_fondo_renderer[0] + VARIACION;
    GLfloat verde = color_fondo_renderer[1] + VARIACION;
    GLfloat azul = color_fondo_renderer[2] + VARIACION;

    //Operadores ternarios para hacer una transición de color en bucle
    color_fondo_renderer[0] = (rojo > 1) ? 0 : (rojo < 0) ? 1 : rojo;
    color_fondo_renderer[1] = (verde > 1) ? 0 : (verde < 0) ? 1 : verde;
    color_fondo_renderer[2] = (azul > 1) ? 0 : (azul < 0) ? 1 : azul;

    PAG::Renderer::getInstancia().setColorFondo(color_fondo_renderer);
}








// -----------------------------------------------------
// --------------------   MAIN    ----------------------
// -----------------------------------------------------

int main() {

    //Almacenar el Cout en un buffer
    std::stringstream buffer;
    std::streambuf *original = std::cout.rdbuf(buffer.rdbuf());

    std::cout << "Comenzando aplicacion PAG - Prueba 01" << std::endl;

    // Este callback hay que registrarlo ANTES de llamar a glfwInit
    glfwSetErrorCallback((GLFWerrorfun) error_callback);

    // Inicialización de GLFW. Si no está no hay nada que hacer
    if (glfwInit() != GLFW_TRUE) {
        std::cout << "Fallo al inicializar GLFW" << std::endl;
        return -1;
    }

    // Definimos las características que queremos que tenga el contexto gráfico
    // OpenGL de la ventana que vamos a crear.
    glfwWindowHint(GLFW_SAMPLES, 4); // - Activa antialiasing x4.
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE); // Esta y las 2
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4); // siguientes activan un contexto
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3); // OpenGL Core Profile 4.3.

    // Definimos el puntero para guardar la dirección de la ventana de la aplicación y
    // la creamos
    GLFWwindow *window;

    // Tamaño, título de la ventana, en ventana y no en pantalla completa,
    // El primer nullptr --> Es el monitor donde quiero que se inicialice la ventana en pantalla completa
    // El segundo nullptr --> Sirve para compartir recursos OpenGL con otra ventana
    window = glfwCreateWindow(PAG::Renderer::getInstancia().ancho_ventana(), PAG::Renderer::getInstancia().alto_ventana(), "PAG. Practica 1", nullptr, nullptr);

    // Comprobamos si la creación de la ventana ha tenido éxito.
    if (window == nullptr) {
        std::cout << "Fallo al abrir la ventana de GLFW" << std::endl;
        glfwTerminate(); // - Liberamos los recursos que ocupaba GLFW.
        return -2;
    }

    // Hace que el contexto OpenGL asociado a la ventana que acabamos de crear pase a
    // ser el contexto actual de OpenGL para las siguientes llamadas a la biblioteca
    glfwMakeContextCurrent(window);

    // Inicialización de GLAD.
    if (!PAG::Renderer::getInstancia().inicializarGLAD((void*) glfwGetProcAddress)) {
        std::cout << "Fallo en la inicializacion de GLAD" << std::endl;
        glfwDestroyWindow(window); // Liberamos los recursos que ocupaba GLFW.
        window = nullptr;
        glfwTerminate();
        return -3;
    }

    // Propiedades del contexto 3D construido
    PAG::Renderer::getInstancia().mostrarPropiedadesContextoGrafico();

    //Registramos los callbacks que responderán a los eventos principales
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetKeyCallback(window, key_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetScrollCallback(window, scroll_color_callback);
    glfwSetCursorPosCallback(window, callback_pos_raton_camara);


    //Inicialización de ImGui
    PAG::GUI::getInstancia().inicializacionIMGUI();

    //Para el caso de GLFW y OpenGL, hay que completar la inicialización con las siguientes llamadas:
    ImGui_ImplGlfw_InitForOpenGL ( window, true );
    ImGui_ImplOpenGL3_Init ();
    //Nota: considero que las 2 sentencias de arriba van en main.cpp porque acoplarían GUI si las meto en la clase


    // Inicialización de todas las propiedades que se buscan en OpenGL
    PAG::Renderer::getInstancia().inicializarOpenGL();


    // Inicialización de escena

    //Establecemos las ventanas: una ventana de mensajes, una ventana de selección de color y una se selección de escala de fuente
    auto *ventana_mensajes = new PAG::VentanaMensajes(buffer, 10, 10, true);
    auto *ventana_escala = new PAG::VentanaSelectorEscala(10, 40, true);
    auto *ventana_color = new PAG::VentanaSelectorColorFondo(10,70, true);
    auto *ventana_camara = new PAG::VentanaCamara(10, 100, true);
    auto *ventana_texto_shader = new PAG::VentanaCargaModeloYShader(10, 130, true);
    auto *ventana_trasformaciones_modelos = new PAG::VentanaTrasformacionesModelos(10, 160, true);
    auto *ventana_materiales = new PAG::VentanaGestionMateriales(10,190, true);
    auto *ventana_modo_modelos = new PAG::VentanaVisualizModelos(1000,10, true);
    auto *ventana_gestion_luces = new PAG::VentanaLuces(10,220, true);
    auto *ventana_gestion_texturas = new PAG::VentanaGestionTexturas(10,250, true);
    auto *ventana_gestion_mapaNormales = new PAG::VentanaGestionTexturasNM(10,280, true);

    std::vector<PAG::Ventanas*> ventanas = {
        ventana_mensajes,
        ventana_escala,
        ventana_color,
        ventana_camara,
        ventana_texto_shader,
        ventana_trasformaciones_modelos,
        ventana_materiales,
        ventana_modo_modelos,
        ventana_gestion_luces,
        ventana_gestion_texturas,
        ventana_gestion_mapaNormales
    };

    //Añadimos que el Renderer esté pendiente de los cambios en estas ventanas
    for (PAG::Ventanas* v : ventanas) {
        v->addListener(&PAG::Renderer::getInstancia());
    }

    // Ciclo de eventos de la aplicación. La condición de parada es que la ventana principal deba cerrarse.
    /**
     * Esta función antes era un callback a glfwSetWindowRefreshCallback. Sin embargo, esto actualiza
     * la ventana cuando GLFW lo considera necesario. Por el caracter interactivo de ImGui, lo suyo es
     * incorporar esta función al ciclo de eventos (si no, falla)
     */
    while (!glfwWindowShouldClose(window)) {

        PAG::Renderer::getInstancia().refrescar();

        // DIBUJADO DE VENTANAS
        //---------------------

        PAG::GUI::getInstancia().dibujarVentanas(ventanas);

        //-------------------------------------

        // GLFW usa un doble buffer para que no haya parpadeo. Esta orden
        // intercambia el buffer back (que se ha estado dibujando) por el
        // que se mostraba hasta ahora front. Debe ser la última orden de
        // este callback
        glfwSwapBuffers(window);

        // Obtiene y organiza los eventos pendientes, tales como pulsaciones de
        // teclas o de ratón, etc. Siempre al final de cada iteración del ciclo
        // de eventos y después de glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Una vez terminado el ciclo de eventos, liberar recursos, etc.
    std::cout << "Terminando aplicacion PAG de prueba" << std::endl;

    //Finalizamos ImGui (adaptado a GLFW y OpenGL)
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    //Nota: considero que las 2 sentencias de arriba van en main.cpp porque acoplarían GUI si las meto en la clase

    //Finalización ImGui
    PAG::GUI::getInstancia().finalizacionIMGUI();

    //Borramos todas las ventanas creadas
    for (PAG::Ventanas* ventana : ventanas) {
        delete ventana;
    }

    std::cout.rdbuf(original); //Devolvemos el read/write buffer original (para el cout)
    glfwDestroyWindow(window); // Cerramos y destruimos la ventana de la aplicación.
    window = nullptr;
    glfwTerminate(); // Liberamos los recursos que ocupaba GLFW.
}
