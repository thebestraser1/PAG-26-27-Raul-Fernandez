# PAG 26-27 Raúl Fernández Rivilla

## Índice

- [Práctica 1: Introducción. Inclusión de un callback para la rueda del ratón y ejercicio de reflexión.](#práctica-1)

- [Práctica 2: Refactorización y desacoplamiento de código. Incorporación de ImGui y patrones **_Singletone_ y Observador**.](#práctica-2)

- [Práctica 3: Implementación de Program Shader y modelo de un triángulo](#práctica-3)

- [Práctica 4: Gestionando shader programs](#práctica-4)

- [Práctica 5: La cámara virtual](#práctica-5)

- [Práctica 6: Gestión de modelos](#práctica-6)

- [Práctica 7: Subrutinas GLSL y materiales](#práctica-7)

- [Práctica 8: Luces](#práctica-8)

- [Práctica 9: Texturas](#práctica-9)

- [Práctica 10 - Parte 1: Normal Mapping](#práctica-10---parte-1-normal-mapping)

- [Práctica 10 - Parte 2: Sombras Proyectadas](#práctica-10---parte-2-sombras-proyectadas)

- [Puesta en marcha de una escena](#puesta-en-marcha-de-una-escena)

## Práctica 1

### Callback de cambio de color mediante "scroll" del ratón

Para la implementación de este callback, se ha optado por hacer que la ventana varíe en su tonalidad de gris conforme
se desplaza la rueda del ratón. Para esta finalidad es importante obtener el color actual de la ventana sobre el que hacer una variación. 
Esto se consigue mediante la constante `GL_COLOR_CLEAR_VALUE`.

Después, es importante que el valor de los colores no exceda de sus rangos. En OpenGL es [0, 1]. Por tanto, se ha de implementar una lógica 
para subsanar esto (ya que el scroll es infinito y nuestra paleta de colores no).

En este caso, se ha optado por hacer un bucle de colores. Por ejemplo, cuando se llega al límite superior del rojo, este vuelve a 0. Esto
ocurre igual con el límite inferior y con el resto de colores. Por tanto, esto resulta en la consecución del negro tras el blanco (subiendo el scroll)
o la consecución del blanco tras el negro (si se baja el scroll).

Cabe recalcar que si se quiere hacer una gestión básica de estos límites, se tiene la función "clamp" vista en teoría que sencillamente redondea o
"scale" que adapta el resto de valores al mayor. Como en este caso concreto `r`, `g` y `b` son iguales, 
sucederia lo mismo que con "clamp".

### Ejercicio de reflexión

#### Planteamiento

En primera instancia, consideré oportuno replicar el fallo para observar el modo en el que representa el fallo el compilador. Al crear la función en la clase `Renderer` 
dentro del espacio de nombres de `PAG` y al añadirla como callback a `glfwSetWindowRefreshCallback` el fallo que se presentaba era el siguiente:

```text
Cannot convert void(PAG::Renderer::*)(GLFWwindow *window) to parameter type GLFWwindowrefreshfun (aka void(*)(GLFWwindow *window))
```

Es decir, el fallo que nos da, es que el "tipo" de función no es correcta. La diferencia la encontramos en el primer paréntesis tras `void`. 
En uno aparece `void(PAG::Renderer::*)(GLFWwindow *window)` mientras que en el otro aparece `void(*)(GLFWwindow *window)`

`void(PAG::Renderer::*)(GLFWwindow *window)` es lo que se denomina **puntero a función miembro**. Esto quiere decir  que hasta que no se instancia un objeto de tipo Renderer, esa función no se encuentra disponible. 

Un puntero a una función miembro dista de un puntero a una función normal en el hecho de que la primera necesita saber qué instancia la está invocando para actuar sobre ella (ya que al declarar la función dentro de la clase de esta forma, se asume que se busca un cambio en el objeto).

Sin embargo, nosotros queremos una función "genérica" y desacoplada que no busca actuar sobre ninguna instancia conreta. De esta forma pude hacerlo funcionar con dos soluciones.

#### Soluciones

Una alternativa podría ser tratar a `Renderer` como un espacio de nombres anidado dentro de `PAG`. A nivel práctico se tendría lo que buscamos aunque a nivel teórico no se tendría
una clase `Renderer`.

Esta solución funciona por el hecho de que se está declarando una función genérica en un espacio de nombres que, por tanto, no está asociada a ningún objeto.

Sin embargo, haciendo esto, me acordé de la sentencia `static` que será la verdadera solución a este problema. La palabra clave **`static`** permite establecer un método dentro de una
clase que es **común a todas las instancias**. Por tanto, no está ligado a ninguna de ellas. 

Al probar esto, la compilación fue correcta y todo funcionó como debería. Además, la inicialización sucede al invocar al propio método o al generar una instancia de la clase. A partir de ahí
da igual cuántas instancias se creen que el método solo existirá una vez en memoria. Así, todos los _callbacks_ que no dependen de un objeto deben ser implementados de esta manera.

```mermaid
classDiagram
    namespace PAG {
        class Renderer {
            <<class>>
            +static void refrescar_ventana(GLFWwindow* window)
        }
    }
```


### Corrección tras la práctica 1

Al pensar que la función ``refrescar_ventana`` tenía el siguiente cuerpo:

```c++
    void Renderer::refrescar() {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);     
        glfwSwapBuffers(window);
        std::cout << "Callback de refresco llamado" << std::endl;
    }
```

pensé que al no depender de ningún objeto podría implementarse directamente como una función estática. Sin embargo,
si se piensa en separar responsabilidades, la primera sentencia es de OpenGL (GLAD) y la segunda, de GLFW.

Por tanto, el método refrescar perteneciente a la clase ``Renderer`` ha de tener (y así es en la práctica 2) la siguiente
forma:

```c++
    void Renderer::refrescar() {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);     
    }
```

Esto ya no puede adjuntarse al _Callback_ (ya que nos faltan sentencias en la función). Por tanto, debemos incorporar esta
responsabilidad (de OpenGL) a un _Callback_ "padre". Esto es:

```c++
    void callback_padre() {
        //Aquí iría la función de refresco OpenGL (de Renderer)    
        glfwSwapBuffers(window);
        std::cout << "Callback de refresco llamado" << std::endl;
    }
```

Así, para incluir la función de refresco de Renderer hay 2 posibilidades:
- Hacerla _static_ (en caso de que la función de refresco **no esté vinculada al estado del objeto ``Renderer``**).
- Implementar el patrón _Singletone_ que **permitiría el acceso de la función al _único objeto_ de tipo ``Renderer``**. La función sería
unívoca al existir tan solo una instancia de esta clase.

En la práctica 2 se ha optado por la segunda solución. Por tanto, entiendo que en algún punto (alguna práctica futura) 
la función de refresco será dependiente de la instancia de ``Renderer``.


## Práctica 2

Esta práctica se ha dividido en 3 etapas detalladas en las siguiente secciones.

### Desacoplamiento de OpenGL (clase Renderer)

En primera instancia se han desacoplado (como se venía anunciando en la práctica 1) las llamadas a funciones de OpenGL
en una nueva clase: ``PAG::Renderer``.

Aquí he desacoplado todo lo competente a GLAD (y por ende, a OpenGL) y he almacenado todas las variables competentes a 
la escena (en este caso, tan solo el **color de fondo**).

Lógicamente, como solo se tiene una escena (un rendering), solo se puede tener **una instancia** de la clase ``Renderer``.
Por tanto, todo este proceso se ha llevado a cabo siguiendo el patrón _Singletone_ que se detalla en el guión.

Para ello, se ha de tener un atibuto estático con la única instancia de la clase y el constructor **ha de ser privado**.

```c++
    class Renderer{
    private:
        static Renderer *instancia;
        GLfloat *_colorFondo;

        Renderer(); //Constructor privado (Singletone)
```

Para acceder a la instancia, se ha de tener el siguiente método en `Renderer.cpp`:

```c++
    PAG::Renderer *PAG::Renderer::instancia = nullptr;

    PAG::Renderer &PAG::Renderer::getInstancia() {
        if (!instancia) {
            // Lazy initialization: si aún no existe, lo crea
            instancia = new Renderer(); //<--- Aquí es donde se llama al constructor privado
        }
        return *instancia;
    }
```


De esta manera, todas las funciones que tenía en ``main.cpp`` han sido modificadas para acceder a esta única instancia y
hacer la llamada a la función OpenGL correspondiente. Un ejemplo:


```c++
  void framebuffer_size_callback(GLFWwindow *window, int width, int height) 
  {
    PAG::Renderer::getInstancia().redimensionar(width, height);
    std::cout << "Callback de redimension llamado" << std::endl;
  }
```

Y en su interior, redimensionar tiene la siguiente implementación:


```c++
    void Renderer::redimensionar(int width, int height) 
    {
        glViewport(0, 0, width, height);
    }
```

### Incorporación de ImGui

Tras instalar la biblioteca ImGui (responsable de la gestión de ventanas en esta práctica) se ha hecho una nueva clase:
`GUI`. Esta, al igual que `Renderer`, implementa el patrón _Singletone_ para operar con la biblioteca. Esta instancia tiene
3 métodos de interés:

```c++
        void inicializacionIMGUI();

        void finalizacionIMGUI();

        void dibujarVentanas(const std::vector<PAG::Ventanas*>& ventanas);
```

Las 2 primeras funciones permiten una gestión generalizada en `main.cpp` de la biblioteca ImGui. Ojo, si nos introducimos
en alguna de estas 2 primeras funciones, se observará que se tienen cuestiones **generales** de inicialización
y finalización de la biblioteca. Pondré como ejemplo la inicialización:

```c++
    void PAG::GUI::inicializacionIMGUI ()
    {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext ();
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    }
```

De esta manera, se separan responsabilidades. `GUI` no sabe si estamos con GLFW o con OpenGL. Es por ello por lo que las 
cuestiones de inicialización específicas se han delegado en `main.cpp`:


```c++
    //Inicialización de ImGui
    PAG::GUI::getInstancia().inicializacionIMGUI();

    //Para el caso de GLFW y OpenGL, hay que completar la inicialización con las siguientes llamadas:
    ImGui_ImplGlfw_InitForOpenGL ( window, true );
    ImGui_ImplOpenGL3_Init ();
```

El tercer método (para dibujar ventanas), es el más interesante de estos tres. La implementación de este método es la 
siguiente:

```c++
    void PAG::GUI::dibujarVentanas (const std::vector<PAG::Ventanas*>& ventanas)
    {
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        // Se dibujan los controles de Dear ImGui

        //Dibujado de cada ventana
        for (PAG::Ventanas* ventana : ventanas) {
            ventana->dibujar();
        }

        // Aquí va el dibujado de la escena con instrucciones OpenGL
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData ( ImGui::GetDrawData() );
    }
```

Se observa que se tienen todas las cuestiones de renderizado de ImGui de ventanas en esta única función. Veamos el funcionamiento
de esto.

En primera instancia, se pasa por parámetro las ventanas. Esto lo hice para que las ventanas las crease el usuario en `main.cpp`
(permite que la implementación sea más intuitiva). Podría ponerse sin problema como atributo de la clase.

Si se observa, en la práctica 2 se pide tener al menos 2 ventanas: una que muestre los **mensajes de consola** y otra para 
**seleccionar el color de fondo**. 

Para gestionar esto, opté por establecer una jerarquía de ventanas (desde una clase abstracta `Ventanas`) para poder almacenar
las distintas ventanas en un vector y llamar a su dibujado de manera equivalente. Por tanto, el método
`dibujar()` debía ser **virtual puro** (para que fuese obligatoriamente implementado por las clases hijas). De esta manera,
la clase abstracta de ventanas tiene la siguiente forma:

```c++
    class Ventanas {
    protected:
        float x = 10;                       //Posiciones x,y de las ventanas
        float y = 10;
        static float _escalaTexto;          //Compartida por todas las ventanas (para mantener consistencia)
    public:
        virtual ~Ventanas() = default;
        virtual void dibujar() = 0;     //Indico que es un virtual puro (se ha de sobre-escribir esta función)
    };
```

Y luego cada una de las ventanas (con sus propios atributos) debían heredar de esta clase abstracta. Por ejemplo, la ventana
de mensajes de consola tiene la siguiente forma:

```c++
    class VentanaMensajes : public Ventanas{
    private:
        std::stringstream &_textoSalida;     //Importante por referencia para que se vaya actualizando
    public:
        VentanaMensajes(std::stringstream &textoInicial, float x, float y);
        void dibujar() override;
    };
```

El método `dibujar()` tiene la siguiente forma:

```c++
    void VentanaMensajes::dibujar() {

        //Posición a dibujar
        ImGui::SetNextWindowPos ( ImVec2 (x, y), ImGuiCond_Once );

        {
            if ( ImGui::Begin ( "Mensajes" ) ){ // La ventana está desplegada

                ImGui::SetWindowFontScale ( _escalaTexto ); // Escalamos el texto si fuera necesario

                //Pintamos el buffer de texto de salida
                ImGui::TextUnformatted(_textoSalida.str().c_str());
            }

            // Si la ventana no está desplegada, Begin devuelve false
            ImGui::End ();
        }
    }
```

Por tanto, en el ciclo de eventos del `main.cpp` basta con definir de forma inicial cada una de las ventanas y, en el
ciclo de eventos, mostrarlas. En esta práctica añadí también una ventana de selección de escala de texto:


```c++
    //Establecenmos una ventana de mensajes, una ventana de selección de color y una se selección de escala de fuente
    auto *ventana_mensajes = new PAG::VentanaMensajes(buffer, 10, 10);
    auto *ventana_color = new PAG::VentanaSelectorColorFondo(PAG::Renderer::getInstancia().getColorFondo(), 280,40);
    auto *ventana_escala = new PAG::VentanaSelectorEscala(100, 400);

    std::vector<PAG::Ventanas*> ventanas = {
        ventana_mensajes,
        ventana_color,
        ventana_escala
    };

    //Ciclo de eventos
    while (!glfwWindowShouldClose(window)) {
        
        PAG::Renderer::getInstancia().refrescar();

        // DIBUJADO DE VENTANAS 
        //---------------------

        PAG::GUI::getInstancia().dibujarVentanas(ventanas);
        
        //----------------------------------------------------------------------------
        
        glfwSwapBuffers(window);
        glfwPollEvents();
    }
```

De esta manera, en un diagrama UML se puede presentar todo lo mencionado de manera intuitiva:

```mermaid
classDiagram
    namespace PAG {

        class Renderer {
            Implementa llamadas de OpenGL
            -GLfloat *_colorFondo
        }

        class GUI { 
            Usa la biblioteca ImGui
        }

        class Ventanas {
            <<abstracta>>
            #float x
            #float y
            #static float _escalaTexto
            +virtual ~Ventanas()
            +virtual void dibujar()*
        }

        class VentanaMensajes {
            -stringstream& _textoSalida
            +VentanaMensajes(stringstream& textoInicial, float x, float y)
            +void dibujar() override
        }

        class VentanaSelectorColorFondoFondo {
            -GLfloat *_colorFondoSeleccionado
            +VentanaSelectorColorFondo(GLfloat* colorFondo, float x, float y)
            +void dibujar() override
        }

        class VentanaSelectorEscala {
            +VentanaSelectorEscala(float x, float y)
            +void dibujar() override
        }
    }

    Ventanas <|-- VentanaMensajes
    Ventanas <|-- VentanaSelectorColorFondoFondo
    Ventanas <|-- VentanaSelectorEscala

    GUI "1" --> "0..*" Ventanas : dibuja
    VentanaSelectorColorFondoFondo --> Renderer : modifica color de fondo

    class main {
        Módulo main.cpp que lleva GLFW
    }

    main --> Renderer : usa getInstancia()
    main --> GUI : usa getInstancia()
```
_NOTA: No he introducido todas las variables y métodos de las clases para hacer un diagrama más comprensible._


### Implementación del patrón observador

Hasta este instante, la clase **Renderer** tan solo tiene un único atributo: **_colorFondo**, que además es un puntero
(por lo que las ventanas pueden modificarlo sin problema). Entonces, tal y como está la práctica ya es completamente funcional.
Es más, el hecho de que el color sea un puntero permite que una ventana de `ImGui` pueda cambiar el color de `Renderer`y que, si `Renderer` 
cambia, cambie la ventana de `ImGui` en consecuencia. Hay comunicación bidireccional. Sin embargo, esto resulta inviable
cuando la aplicación escale con otros atributos donde se necesite esta bidireccionalidad. 
Es aquí donde entra el **Patrón observador**.

Para entender la implementación, se pondrá por caso que las ventanas son los elementos observables y `Renderer` el observador. En cuanto algo cambie en las ventanas, `Renderer`
ejecutará algo. Por ejemplo, en este caso, cada vez que cambie el color, la ventana de selección de color de fondo llamará
a `Renderer` para que ejecute la sentencia de OpenGL acorde. En un futuro, las distintas ventanas "despertarán" a `Renderer`
para que ejecuten las sentencias que se necesiten.

Para la implementación de esto, se ha optado por tener una clase abstracta `Listener` que contendrá un método `wakeUp`. 
Este, se encarga de ejecutar el código necesario según la ventana que despierte al observador.

```c++
    /**
     * Enumerado de tipo de ventanas (de Ventanas.h)
     *
     * Ellas usan este enumerado para avisar de un evento y que el Listener sepa quién lo produjo
     */
    enum TipoVentana {
        V_Mensajes,
        V_Selecc_Color_Fondo,
        V_Selecc_Escala
    };

    class Listener {
    public:
        Listener () = default;
        virtual ~Listener () = default;
        // TipoVentana es un enum para identificar el tipo de ventana
        // de la interfaz que quiere despertarme
        virtual void wakeUp ( TipoVentana t, ... ) = 0;

    };
```

Así, Renderer reimplementará el método `wakeUp`. En este caso, solo tenemos que discernir el caso en el que la ventana de selección
de color haga cambios:

```c++
    void Renderer::wakeUp(TipoVentana t, ...) {     // ... = Lista de argumentos variables según la ventana.
        switch (t) {
            case TipoVentana::V_Selecc_Color_Fondo: {     //Podría pasar un color, pero en realidad ya está cambiando _colorFondo por puntero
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
            default: ;
                // Procesar el resto de tipos de ventana
        }
        // Terminar cualquier otro procesamiento que sea necesario
    }
```

Por tanto, solo se llama cuando es necesario. Lo único que nos queda es que la ventana de color invoque a `wakeUp`. Para ello,
en la clase abstracta Ventanas se ha añadido un vector de `Listeners` que se rellenará con todas las entidades que quieran
escuchar cambios (en este caso solo Renderer):


```c++
    /**
     * Clase abstracta para establecer una jerarquía entre el tipo de ventanas
     */
    class Ventanas {
    protected:
        float x = 10;                     
        float y = 10;
        static float _escalaTexto;         
        std::vector<Listener*> _listeners;  //Observadores que se suscriben a los cambios producidos en las ventanas
    public:
        virtual ~Ventanas() = default;
        void addListener ( Listener *listener );    //Método para añadir observadores
        virtual void dibujar() = 0;   
    };
```

De esta manera, todas las ventanas tienen acceso a los `_listeners`. Ahora, quien quiera puede avisarlos cuando lo crea
conveniente. En el caso de la ventana de selección de color, se hace de la siguiente manera:

```c++
    void VentanaSelectorColorFondo::dibujar() {
        ...
                if (ImGui::ColorPicker3("##Color de paleta", (float*)_colorSeleccionado, ImGuiColorEditFlags_PickerHueWheel | ImGuiColorEditFlags_NoSidePreview | ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoAlpha)) {
                    cambio_color = true;
                }

        ...
                if (cambio_color) {
                    warn_listeners();   //Avisamos a observadores si el color cambió
                }
        ...
    }

    void VentanaSelectorColorFondo::warn_listeners()
    {
        for (Listener* listener : _listeners) {
            listener->wakeUp(TipoVentana::V_Selecc_Color, _colorSeleccionado);  //<---- Anuncia el tipo de ventana y otorga la variable que necesita el observador
        }
    }
```

De esta manera, cuando `Renderer` se refresca, el valor de su propiedad de color se encontrará actualizado respecto a las
ventanas de `ImGui`. El diagrama que nos queda, es el siguiente:


```mermaid
classDiagram
    namespace PAG {

        class Renderer {
            Implementa llamadas de OpenGL
            -GLfloat *_colorFondo
        }

        class GUI { 
            Usa la biblioteca ImGui
        }

        class Ventanas {
            <<abstracta>>
            #float x
            #float y
            #static float _escalaTexto
            +virtual ~Ventanas()
            +virtual void dibujar()*
        }

        class VentanaMensajes {
            -stringstream& _textoSalida
            +VentanaMensajes(stringstream& textoInicial, float x, float y)
            +void dibujar() override
        }

        class VentanaSelectorColorFondo {
            -GLfloat *_colorFondoSeleccionado
            +VentanaSelectorColorFondo(GLfloat* colorFondo, float x, float y)
            +void warn_listeners();
            +void dibujar() override
        }

        class VentanaSelectorEscala {
            +VentanaSelectorEscala(float x, float y)
            +void dibujar() override
        }

        class Listener {
            +virtual void wakeUp ( TipoVentana t, ... ) = 0;
        }
    }

    class main {
        Módulo main.cpp que lleva GLFW
    }

    Ventanas --> "0..*" Listener : almacena

    Ventanas <|-- VentanaMensajes
    Ventanas <|-- VentanaSelectorColorFondo
    Ventanas <|-- VentanaSelectorEscala

    GUI "1" --> "0..*" Ventanas : dibuja
    
    VentanaSelectorColorFondo --> Listener : los despierta ante cambio

    main --> Renderer : usa getInstancia()
    main --> GUI : usa getInstancia()
    Renderer --|> Listener : implementa wakeUp()
```

_NOTA: En prácticas posteriores, se incorporó el cambio de color por scroll del ratón de nuevo. Esto supone un cambio que se produce en 
Renderer y que debe "observarlo" la Ventana de Color. Llegado el momento, se presentará la manera en la que se actualizó
este patrón para soportar comunicación bidireccional._

## Práctica 3

En esta práctica, se busca la incorporación del primer Shader Program para mostrar un triángulo en la escena. Veamos cada
uno de estos pasos.

### Incorporación del Shader Program

En este caso, se ha implementado un Shader Program que incorpora los shaders de vértices y de fragmentos desde ficheros aparte.
Para ello, se ha implementado un método en la clase `Renderer` que lee desde una ruta un fichero para asignarlo a un id de
shader. En caso de fallar esta apertura de fichero, se lanza una excepción indicando el tipo de shader que falló:

```c++
std::string PAG::Renderer::cargarFichero(const std::string &ruta) {
    std::ifstream archivoShader;
    archivoShader.open(ruta);
    if (!archivoShader.is_open()) {
        throw std::invalid_argument("El fichero " + ruta + " no se pudo cargar. Revisa la ruta.");
    }

    std::stringstream streamShader;
    streamShader << archivoShader.rdbuf();
    std::string codigoFuenteShader = streamShader.str();
    archivoShader.close();

    return codigoFuenteShader;
}
```

Así, el método `crearShaderProgram` se encarga de crear el Shader Program capturando todos los errores que pudieran haber
en el proceso. En este ejemplo, se han dejado unas posibles rutas de los ficheros, pero podrían tomar cualquier nombre (
se ha asumido la carpeta del proyecto como directorio de trabajo):

```c++
void PAG::Renderer::creaShaderProgram() {
    try {

        //Cargamos ficheros de shaders (vértices y fragmento)
        std::string miVertexShader = cargarFichero("pag03-vs.glsl");
        std::string miFragmentShader = cargarFichero("pag03-fs.glsl");

        //Creamos y compilamos shaders de vértice
        idVS = glCreateShader(GL_VERTEX_SHADER);
        if (idVS == 0) {throw std::invalid_argument("Falló la sentencia glCreateShader para el shader de vertices");}
        const GLchar *fuenteVS = miVertexShader.c_str();
        glShaderSource(idVS, 1, &fuenteVS, nullptr);
        glCompileShader(idVS);
        revisarFallosCompilacion(idVS, "vertices");

        //Creamos y compilamos shaders de fragmento
        idFS = glCreateShader(GL_FRAGMENT_SHADER);
        if (idFS == 0) {throw std::invalid_argument("Falló la sentencia glCreateShader para el shader de fragmentos");}
        const GLchar *fuenteFS = miFragmentShader.c_str();
        glShaderSource(idFS, 1, &fuenteFS, nullptr);
        glCompileShader(idFS);
        revisarFallosCompilacion(idFS, "fragmentos");

        idSP = glCreateProgram();
        if (idSP == 0) {throw std::invalid_argument("Falló la sentencia glCreateProgram, por lo que no se pudo crear el Shader Program");}
        glAttachShader(idSP, idVS);
        glAttachShader(idSP, idFS);
        glLinkProgram(idSP);
        revisarFallosEnlazadoPrograma(idSP);

    } catch (std::invalid_argument &e) {
        throw std::invalid_argument(
            std::string("No se pudo cargar el Shader Program\nRazon: ") + e.what());
    }
}
```

_NOTA: Esta función escala la excepción a `main.cpp`. Es por ello por lo que se hace un `throw` en el `catch`._

Se puede observar en la función anterior la presencia de funciones comprobadoras tanto de la compilación de shaders como del
enlazado del shader program. Lo único que hacen es lanzar una excepción si el código del fichero del shader es incorrecto o
si no se pudieron enlazar entre sí los shaders en el Shader Program. Sus implementaciones son las siguientes:

**Compilado de shaders**

```c++
void PAG::Renderer::revisarFallosCompilacion (GLuint id, const std::string& tipoShader) {
    //Comprobamos errores
    GLint resultadoCompilacion;
    glGetShaderiv ( id, GL_COMPILE_STATUS, &resultadoCompilacion );

    if ( resultadoCompilacion == GL_FALSE )
    {  /* Ha habido un error en la compilación.
          Para saber qué ha pasado, tenemos que recuperar el mensaje de error de
          OpenGL */
        GLint tamMsj = 0;
        std::string mensaje = "";
        glGetShaderiv ( id, GL_INFO_LOG_LENGTH, &tamMsj );

        if ( tamMsj > 0 )
        {
            GLchar* mensajeFormatoC = new GLchar[tamMsj];
            GLint datosEscritos = 0;
            glGetShaderInfoLog ( id, tamMsj, &datosEscritos, mensajeFormatoC );
            mensaje.assign ( mensajeFormatoC );
            delete[] mensajeFormatoC;
            mensajeFormatoC = nullptr;

            throw std::runtime_error("Fallo de compilación de shader de " + tipoShader + "\nMotivo: " + mensaje);
        }
        throw std::runtime_error("Fallo de compilación del shader");
    }
}
```

**Enlazado del programa**

```c++
void PAG::Renderer::revisarFallosEnlazadoPrograma (GLuint idPrograma) {
    //Comprobamos errores
    GLint resultadoEnlazado = 0;
    glGetProgramiv ( idPrograma, GL_LINK_STATUS, &resultadoEnlazado );

    if ( resultadoEnlazado == GL_FALSE )
    {  /* Ha habido un error en la compilación.
          Para saber qué ha pasado, tenemos que recuperar el mensaje de error de
          OpenGL */
        GLint tamMsj = 0;
        std::string mensaje = "";
        glGetProgramiv ( idPrograma, GL_INFO_LOG_LENGTH, &tamMsj );

        if ( tamMsj > 0 )
        {  GLchar* mensajeFormatoC = new GLchar[tamMsj];
            GLint datosEscritos = 0;
            glGetProgramInfoLog ( idPrograma, tamMsj, &datosEscritos, mensajeFormatoC );
            mensaje.assign ( mensajeFormatoC );
            delete[] mensajeFormatoC;
            mensajeFormatoC = nullptr;

            throw std::runtime_error("Fallo de enlazado del Program Shader\nMotivo: " + mensaje);
        }
        throw std::runtime_error("Fallo de enlazado del Program Shader");
    }
}
```


### Creación del modelo (triángulo)

Para este ejemplo, se ha optado por tener un triángulo en pantalla con 3 colores distintos en sus vértices. Como el 
rasterizador interpola los colores, se obtiene un triángulo con gradiente de colores. Estos colores se han implementado
con VBOs entrelazados y no entrelazados:


**VBOs no entrelazados**

```c++
void PAG::Renderer::creaModelo() {
    GLfloat vertices[] = {  //Creación del VBO de manera ENTRELAZADA (posición, color)
        -.5, -.5, 0, 
        .5, -.5, 0, 
        .0, .5, 0
    };
    GLuint indices[] = {0, 1, 2};

    //Generación y activación del VAO
    glGenVertexArrays(1, &idVAO);
    glBindVertexArray(idVAO);

    //Creación de un ÚNICO VBO de posiciones y color de los vértices
    glGenBuffers(1, &idVBO);
    glBindBuffer(GL_ARRAY_BUFFER, idVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), nullptr);
    glEnableVertexAttribArray(0); //Colocamos posición de vértices como atributo 0


    //Creación del VBO de colores de los vértices de manera NO ENTRELAZADA
    //--------------------------------------------------------------------
    GLfloat colores[] = {
        1.0, 0.4, 0.2,
        0.2, 1.0, 0.4,
        0.4, 0.2, 1.0
    };
    glGenBuffers(1, &idVBO);
    glBindBuffer(GL_ARRAY_BUFFER, idVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(colores), colores, GL_STATIC_DRAW);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), nullptr);
    glEnableVertexAttribArray(1); //Colocamos color de vértices como atributo 1

    glGenBuffers(1, &idIBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, idIBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, 3 * sizeof(GLuint), indices, GL_STATIC_DRAW);
}
```

**VBO entrelazado**

```c++
void PAG::Renderer::creaModelo() {
    GLfloat vertices[] = {  //Creación del VBO de manera ENTRELAZADA (posición, color)
        -.5, -.5, 0, 1.0, 0.4, 0.2,
        .5, -.5, 0, 0.2, 1.0, 0.4,
        .0, .5, 0, 0.4, 0.2, 1.0
    };
    GLuint indices[] = {0, 1, 2};

    //Generación y activación del VAO
    glGenVertexArrays(1, &idVAO);
    glBindVertexArray(idVAO);

    //Creación de un ÚNICO VBO de posiciones y color de los vértices
    glGenBuffers(1, &idVBO);
    glBindBuffer(GL_ARRAY_BUFFER, idVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    //Datos de posiciones (location = 0)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(GLfloat), nullptr);
    glEnableVertexAttribArray(0); //Colocamos posición de vértices como atributo 0

    //Datos de color (location = 1)
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(GLfloat), ((GLfloat *) NULL + (3)));
    glEnableVertexAttribArray(1); //Colocamos color de vértices como atributo 1

    glGenBuffers(1, &idIBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, idIBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, 3 * sizeof(GLuint), indices, GL_STATIC_DRAW);
}
```

### Alteración del triángulo ante redimensión de la ventana

Al redimensionar el viewport sucede una cosa muy curiosa: el triángulo se transforma. Se aplasta o se estira según el 
redimensionamiento que se produce.

El motivo de esto es la proyección en el viewport del volumen de visión canónico. Recordemos que el volumen de visión
canónico tiene sus coordenadas normalizadas. Concretamente (una vez se "elimina" la profundidad Z) van desde el (-1, -1) 
al (1, 1). Estas posteriormente se proyectan en el tamaño del viewport que se tenga. Sucede según las siguientes fórmulas:


$$
x_{vp} = \frac{w(x_w + 1)}{2} \qquad y_{vp} = \frac{h(y_w + 1)}{2}
$$

_En esencia, expresa las coordenadas x e y entre (0, 2) al sumarle 1. Divide entre 2 para que las coordenadas queden
expresadas en el rango (0, 1). Por último, se multiplican esas coordenadas por las dimensiones de la ventana._

Esta transformación de ventana a puerto de visión (viewport) trabaja, por tanto, con **coordenadas relativas** (x_w + 1) / 2
para conseguir **coordenadas absolutas** al multiplicar por $w$ y $h$. Se puede entender como porcentajes. 
Por ejemplo, si un punto ha de estar en el 50% de las dimensiones del viewport, siempre aparecerá en el centro (esto es 
lo que hace la conversión al rango (0, 1) de la fórmula).

Por tanto, al redimensionar el viewport, se está refrescando el `Renderer` y se están volviendo a realizar todos estos
cálculos.

_NOTA: ImGui tiene esto solventado en sus ventanas. Se puede observar que tiene el mismo efecto que el triángulo durante
el arrastre, pero luego las ventanas se adaptan para conseguir mantener sus dimensiones_

Investigando, si quisiéramos mantener las dimensiones del triángulo hay que tocar el shader de vértices. Lo más inteligente 
es expresar una de las coordenadas (pre-proyección, porque estamos antes de transformar al viewport) en función de la otra. 
Si igualamos, tenemos:

$$
\frac{w(x + 1)}{2} = \frac{h(y + 1)}{2}
$$

$$
w(x + 1) = h(y + 1)
$$

$$
w(x) = h(y)
$$

$$
y = \frac{w}{h}x
$$

Por tanto, $\frac{w}{h}$ es la **proporción de aspecto** por la que multiplicar, en este caso, la coordenada x. Por tanto,
el shader podría lucir así:

**Vertex shader**

```plain
#version 410
layout (location = 0) in vec3 posicion;
uniform float aspecto;   // ancho / alto del viewport

void main() {
    gl_Position = vec4(posicion.x / aspecto, posicion.y, posicion.z, 1.0);
}
```


## Práctica 4

En esta práctica se buscaba desacoplar la carga de un Shader Program (mediante una clase destinada a ello) e incorporar
una nueva ventana que permitiera elegir el fichero de shaders que se quiere usar.

### Creación de la clase `ShaderProgram`

Anteriormente se tenía todo lo relativo a carga de shaders y creación del Shader Program en la clase `Renderer`. Sin embargo,
se han desacoplado todos los atributos y métodos necesarios para ello en esta nueva clase. La clase `Renderer` sencillamente
tiene un atributo con una instancia de esta clase. Por tanto, la implementación de la clase `ShaderProgram`luce así:

```c++
    class ShaderProgram {
    private:
        GLuint idVS = 0; // Identificador del vertex shader
        GLuint idFS = 0; // Identificador del fragment shader
        GLuint idSP = 0; // Identificador del shader program

        std::string _nombreShader; //Nombre del shader (permitirá saber sus uniforms)

        static std::string cargarFichero(const std::string &ruta);
        static void revisarFallosCompilacion(GLuint id, const std::string& tipoShader);
        static void revisarFallosEnlazadoPrograma(GLuint idPrograma);
    public:
        ~ShaderProgram();
        void creaShaderProgram(const std::string &nombre_shaders);
        GLuint id_sp() const;
        std::string nombre_shader() const;
    };
```

De aquí, lo más importnate es el hecho de que la clase almacene el **nombre del shader** y el método `creaShaderProgram()`.
En primer lugar, el nombre del shader se decidió almacenarlo para poder cargar uniforms concretos de cada Shader (desde Renderer).

Así, `Renderer` en cada refresco revisa los _uniforms_ del shader (con el método **`controlarUniforms(idSP)`**):


```c++
    void Renderer::refrescar() {
        glClearColor(_colorFondo[0], _colorFondo[1], _colorFondo[2], _colorFondo[3]);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); //Limpia el buffer actual

        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

        //Si no hay shader aún cargado, no cargar ninguno
        int idSP = shader_program.id_sp();

        if (idSP != 0) {
            glUseProgram(shader_program.id_sp());
            controlarUniforms(idSP);                //<--- Método importante
            glBindVertexArray(idVAO);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, idIBO);
            glDrawElements(GL_TRIANGLES, 3, GL_UNSIGNED_INT, nullptr);
        }
    }
```

El método **`controlarUniforms(idSP)`** (incorporando, por ejemplo, los shaders de la cámara, que necesitan de la matriz
de visión y proyección como _uniform_) luce así:


```c++
    void Renderer::controlarUniforms(int idSP) {
        const std::string &nombre = shader_program.nombre_shader();

        if (nombre == "pag03") {
            //No tiene uniforms
        } else if (nombre == "pag05") {

            //Uniforms de cámara
            std::string nombreUniform = "matrizVP";
            GLint posicion = glGetUniformLocation(idSP, nombreUniform.c_str());

            if (posicion != -1) {
                // El uniform existe y se ha podido localizar correctamente
                glm::mat4 matrizVP_camara = _camara->getMatVP();
                glUniformMatrix4fv(posicion, 1, GL_FALSE, &matrizVP_camara[0][0]);
            }
        } else {
            //Shader desconocido: no se envían uniforms
        }
    }
```

_NOTA: No se ha hecho con un switch porque este no soporta los `std::strings`._

Por otro lado, volviendo a la clase `ShaderProgram`, veamos su método clave, `creaShaderProgram()`:

```c++
    void PAG::ShaderProgram::creaShaderProgram(const std::string &nombre_shaders) {
        try {

            //Cargamos ficheros de shaders (vértices y fragmento)
            std::string carpetaProyecto = "shaders/";

            std::cout << "Cargando fichero " << nombre_shaders << "-vs.glsl" << std::endl;
            std::string miVertexShader = cargarFichero(carpetaProyecto + nombre_shaders + "-vs.glsl");
            std::cout << "Cargando fichero " << nombre_shaders << "-fs.glsl" << std::endl;
            std::string miFragmentShader = cargarFichero(carpetaProyecto + nombre_shaders + "-fs.glsl");

            //Creamos y compilamos shaders de vértice
            idVS = glCreateShader(GL_VERTEX_SHADER);
            if (idVS == 0) {throw std::invalid_argument("Falló la sentencia glCreateShader para el shader de vertices");}
            const GLchar *fuenteVS = miVertexShader.c_str();
            glShaderSource(idVS, 1, &fuenteVS, nullptr);
            glCompileShader(idVS);
            revisarFallosCompilacion(idVS, "vertices");

            //Creamos y compilamos shaders de fragmento
            idFS = glCreateShader(GL_FRAGMENT_SHADER);
            if (idFS == 0) {throw std::invalid_argument("Falló la sentencia glCreateShader para el shader de fragmentos");}
            const GLchar *fuenteFS = miFragmentShader.c_str();
            glShaderSource(idFS, 1, &fuenteFS, nullptr);
            glCompileShader(idFS);
            revisarFallosCompilacion(idFS, "fragmentos");

            idSP = glCreateProgram();
            if (idSP == 0) {throw std::invalid_argument("Falló la sentencia glCreateProgram, por lo que no se pudo crear el Shader Program");}
            glAttachShader(idSP, idVS);
            glAttachShader(idSP, idFS);
            glLinkProgram(idSP);
            revisarFallosEnlazadoPrograma(idSP);

            //En este punto, la carga del shader ha ido bien. Ponemos el nombre del shader:
            _nombreShader = nombre_shaders;

        } catch (std::invalid_argument &e) {
            throw std::invalid_argument(
                std::string("No se pudo cargar el Shader Program\nRazon: ") + e.what());
        }
    }
```

Se tiene la misma implementación que se tenía en la clase `Renderer`. Por mencionar algunos detalles, se ha creado una 
carpeta `shaders/` donde almacenar los distintos shaders que se tendrán en las prácticas. Además, se considera que 
los nombres de los shaders son iguales (añadiendo el sufijo adecuado). 

Luego, se crea el shader de vértice y de fragmento (compilando cada uno de ellos) para, finalmente, crear el Shader 
Program. Este, deberá enlazarse y deberán comprobarse los fallos de enlazado que se pudieran producir. Si todo ha ido
bien, entonces nos quedamos con el nombre del shader (por el motivo previamente mencionado).

Una vez se han desacoplado los métodos relativos a la carga de shaders, ¿quién llama a estos métodos?

### Ventana de carga de shaders

Esta ventana se encargará de cargar ficheros de shaders según el nombre que se le pase en su campo de texto. La implementación
de esta nueva ventana es la siguiente:

```c++
    void VentanaTextoShader::dibujar() {
        //Posición a dibujar
        ImGui::SetNextWindowPos(ImVec2(pos_x, pos_y), ImGuiCond_Once);

        bool _buttonPressed = false;

        if (ImGui::Begin("Selector de Shader", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            // La ventana está desplegada

            ImVec2 posActual = ImGui::GetWindowPos();

            ImGui::SetWindowFontScale(_escalaTexto); // Escalamos el texto si fuera necesario

            ImGui::Text("Nombre de fichero:");
            ImGui::InputText("##", &_nombre, ImGuiInputTextFlags_AutoSelectAll);
            _buttonPressed = ImGui::Button("Cargar");
        }

        if (_buttonPressed) {
            std::cout << "Shader a cargar: " << _nombre << std::endl;
            warn_listeners();
        }

        // Si la ventana no está desplegada, Begin devuelve false
        ImGui::End();
    }


    void VentanaTextoShader::warn_listeners() const {
        for (Listener* listener : _listeners) {
            listener->wakeUp(TipoVentana::V_Texto_Shaders, false, _nombre.c_str());
        }
    }
```

Se puede observar que, cuando se pulsa el botón de carga de shader, se llama al patrón observador para que actúe el `Renderer`.
La sección de código que reacciona a esta llamada en la clase `Renderer` es la siguiente:

```c++
    void Renderer::wakeUp(TipoVentana t, bool ventana_pidiendo, ...) {
        
        switch (t) {
            
            ...    
            
            case TipoVentana::V_Texto_Shaders: {
                //Pasará el nombre de los shaders
                std::va_list args;
                va_start(args, ventana_pidiendo);
        
                std::string nombreShader(va_arg(args, char*));
        
                if (!nombreShader.empty()) {
                    try {
                        shader_program.creaShaderProgram(nombreShader);
                    } catch (std::exception &e) {
                        std::cout << "\n--------------------\n" << "EXCEPCIÓN: " << e.what() <<
                                "\n--------------------\n" << std::endl;
                    }
                }
        
                va_end(args);
                break;
            }
            
            ...
            
        }
    }
```

De esta manera, si actualizamos el diagrama de clases, tenemos una nueva clase (`ShaderProgram`) y tipo de ventana 
(`VentanaTextoShader`):


```mermaid
classDiagram
    namespace PAG {

        class Renderer {
            Implementa llamadas de OpenGL
            -GLfloat *_colorFondo
        }

        class GUI { 
            Usa la biblioteca ImGui
        }

        class Ventanas {
            <<abstracta>>
            #float x
            #float y
            #static float _escalaTexto
            +virtual ~Ventanas()
            +virtual void dibujar()*
        }

        class VentanaMensajes {

        }

        class VentanaSelectorColorFondo {

        }

        class VentanaSelectorEscala {

        }

        class VentanaTextoShader {
            +VentanaSelectorEscala(float x, float y)
            +void dibujar() override
            +void warn_listeners();
        }

        class Listener {
            +virtual void wakeUp ( TipoVentana t, ... ) = 0;
        }
        
        class ShaderProgram{

            -GLuint idVS = 0; 
            -GLuint idFS = 0; 
            -GLuint idSP = 0; 

            -std::string _nombreShader; 

            ...
            
            +void creaShaderProgram(const std::string &nombre_shaders);
            +GLuint id_sp() const;
            +std::string nombre_shader() const;
        }
    }

    class main {
        Módulo main.cpp que lleva GLFW
    }

    Ventanas --> "0..*" Listener : almacena

    Ventanas <|-- VentanaMensajes
    Ventanas <|-- VentanaSelectorColorFondo
    Ventanas <|-- VentanaSelectorEscala
    Ventanas <|-- VentanaTextoShader

    GUI "1" --> "0..*" Ventanas : dibuja
    
    VentanaSelectorColorFondo --> Listener : los despierta ante cambio
    VentanaTextoShader --> Listener : los despierta ante cambio

    main --> Renderer : usa getInstancia()
    main --> GUI : usa getInstancia()
    Renderer --> ShaderProgram
    Renderer --|> Listener : implementa wakeUp()
```

_NOTA: Se ha simplificado el diagrama con lo relevante para hacerlo más comprensible._


## Práctica 5

En esta práctica hay 4 elementos fundamentales con los que se ha desarrollado:

- Actualización en el patrón observador (comunicación bidireccional)
- Implementación de cámara.
- Implementación de los movimientos de cámara por ventana.
- Implementación de movimientos de cámara por ratón.

### Actualización del patrón observador (comunicación bidireccional)

En primera instancia (y para la implementación a posteriori de los movimientos de cámara) explicaré cómo se ha modificado el
patrón observador implementado hasta ahora para permitir la comunicación bidireccional entre `Renderer` y `Ventanas`.

Hasta ahora, si algo cambiaba en una ventana, se le notificaba el cambio al `Renderer` y este lanzaba su método `wakeUp()`.
Sin embargo, si hay cambios desde otra fuente al `Renderer`, la ventana se quedaría desactualizada.

Por ejemplo, supongamos el caso del color visto hasta ahora. Si re-implementamos el método de _scroll_ del ratón (que cambiaba
el fondo de `Renderer), la ventana de selección de color de fondo se queda "desactualizada", pues no recibe el cambio.

La solución por la que se ha optado (para aquellas ventanas que necesitan datos actualizados) es por establecer en el método
**`wakeUp`** de `Renderer` un _booleano_ que indique si la Ventana "envía" o "pide" información. Así, cada vez que la ventana
quiera pintarse (en cada FPS) "pedirá" información, y cada vez que se produzca un cambio "enviará" información.

```c++
    void Renderer::wakeUp(TipoVentana t, bool ventana_pidiendo, ...) {
        /**
         * ----------------------------------------------
         *          RENDERER ----> VENTANAS
         * ----------------------------------------------
         */

        if (ventana_pidiendo) {
            
            //Se otorgan datos a la ventana por referencia. Para la ventana de color sería así:
            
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
                
                ...
            
        /**
         * ----------------------------------------------
         *          VENTANAS ----> RENDERER
         * ----------------------------------------------
         */
        } else {
            
            //Implementación actual de wakeUp. Con la ventana de color sería así:
            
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
```

De esta manera, el método `dibujar()` de la ventanas que necesiten datos actualizados, exige realizar una llamada a este
método para pedir todos los datos que se necesiten:

```c++
    void VentanaSelectorColorFondo::dibujar() {
        ...

        if (ImGui::Begin("Selector de Color", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            // La ventana está desplegada

            ...

            //Se coge la variable de color del renderer
            GLfloat colorFondoSeleccionado[4] = {0,0,0,0};

            if (_renderer_listener) {
                _renderer_listener->wakeUp(TipoVentana::V_Selecc_Color_Fondo, true, colorFondoSeleccionado);
                
                //Pintado de la ventana usando colorFondoSeleccionado
                
                ...
            }
            ...
        }
    }
```

Un detalle que se puede percibir en esta implementación es la presencia de un solo _listener_ (`_renderer_listener`). 
En prácticas anteriores se tenían varios _listeners_. Sin embargo, esta bidireccionalidad exige unicidad. Si la ventana
quiere pedir datos, debe pedirlos a **una entidad**. No puede tener varias fuentes que pudieran o no existir en la lista
de _listeners_ (sería un lío).

Por eso, otro cambio es ese. Ahora las ventanas no tienen un vector de _listeners_, sino que solo se tiene uno (perteneciente
a la instancia única de `Renderer`).

De esta manera, la implementación de las ventanas relativas a la cámara será mucho más general, haciendo que la incorporación
de cambios no sea tan tediosa.


### Implementación de cámara

Para la implementación de la cámara se ha optado por una nueva clase que almacene todos los atributos necesarios para la cámara.
De esta manera, la clase `Camara` luce así:

```c++
    class Camara {
    private:
        //Inicialización de la cámara por defecto. Todos los parámetros podrán tocarse con ventanas (salvo el aspect)

        //Parámetros de la cámara (visión)
        glm::vec3 position = glm::vec3(0, 0, 2);
        glm::vec3 lookAt = glm::vec3(0, 0, 0);
        glm::vec3 up = glm::vec3(0, 1, 0);

        //Parámetros de la cámara (proyección)
        GLfloat fovY = 0.785;       //Unos 45º verticales o 72º horizontales
        GLfloat aspect;             //Se inicializa en constructor (según dimensiones de pantalla)
        GLfloat zNear = 0.0001;
        GLfloat zFar = 500;

        //Tipo de movimiento de cámara seleccionado
        TipoMovimiento _tipoMovimientoSeleccionado = Zoom;

    public:
        Camara(float anchoVentana, float altoVentana);

        glm::mat4 getMatVP ();                          //Matriz que se pasará como Uniform al shader que permite la cámara

        void redimensionar(float ancho, float alto);    //Para que la proyección sea proporcional a las dimensiones de ventana 

        GLfloat getAnguloVision() const;                //Permite modificar en tiempo real el ángulo de Zoom en la ventana correspondiente

        TipoMovimiento* getTipoMovimientoActual ();     //Para que Renderer y Ventanas sepan el tipo de movimiento en el que están

        void mover(TipoMovimiento tipo, ...);           //Método principal para mover la cámara

    private:
        //Funciones auxiliares de cálculo
        glm::vec3 obtener_vector_n();
        glm::vec3 obtener_vector_u();
        glm::vec3 obtener_vector_v();

        //Funciones de movimiento auxiliares
        void hacerZoom(GLfloat fovX);
        void hacerPan(GLfloat angulo);
        void hacerTilt(GLfloat angulo);
        void traslacionX(GLfloat variacion);
        void traslacionY(GLfloat variacion);
        void traslacionZ(GLfloat variacion);
        void hacer_orbit_longitud(GLfloat variacion);
        void hacer_orbit_latitud(GLfloat variacion);
    };
```

En esta clase, se establecen los atributos por defecto de la cámara (que podrán modificarse en su mayoría con los movimientos
de cámara). Estos definirán (con el método `getMatVP`) la matriz de visión y proyección que debe pasarse como _uniform_ al 
Shader Program correspondiente.

```c++
    glm::mat4 PAG::Camara::getMatVP () {

        glm::mat4 v, p;

        v = glm::lookAt(position, lookAt, up);
        p = glm::perspective(fovY, aspect, zNear, zFar);

        glm::mat4 devolver = p*v;
        return devolver;
    }
```

De esta manera, con el método para incorporar _uniforms_ a los shaders observado en la práctica 4, se integra esta matriz en el
shader de vértices para ser multiplicada por cada uno de los vértices (`posicion`) de los modelos:

```GLSL
#version 410

/* Entradas */
layout (location = 0) in vec3 posicion;
layout (location = 1) in vec3 color;

/* Uniforms */
/* Matriz de transformación que combina visión y proyección de cámara */
uniform mat4 matrizVP;

/* Salidas */
/* Color (RGB) de cada vértice */
out vec3 color_vertex;

void main ()
{
    color_vertex = color;
    gl_Position = matrizVP * vec4 ( posicion, 1 );
}
```

Por otro lado (antes de pasar con los diferentes movimientos), se pueden tener diferentes métodos para obtener el sistema
de coordenadas de la cámara (vectores `n`, `u` y `v`). Estos, se consiguen (como se vió en teoría) a partir de los atributos 
de la cámara (concretamente de su `posicion`, del `lookAt` y del vector vertical `up`):

```c++
    /**
     * Obtener el vector n de las coordenadas de la cámara
     */
    glm::vec3 PAG::Camara::obtener_vector_n() {
        return glm::normalize(position - lookAt);
    }

    /**
     * Obtener el vector u de las coordenadas de la cámara
     */
    glm::vec3 PAG::Camara::obtener_vector_u() {
        glm::vec3 n = obtener_vector_n();

        //Con el producto vectorial con el vector vertical (v) sale u
        return glm::normalize(glm::cross(up, n));
    }

    /**
     * Obtener el vector v de las coordenadas de la cámara
     */
    glm::vec3 PAG::Camara::obtener_vector_v() {
        glm::vec3 n = obtener_vector_n();
        glm::vec3 u = obtener_vector_u();   //Optimizable para no llamar a n 2 veces (pero mejor comprensión del proceso)

        return glm::normalize(glm::cross(n, u));
    }
```


### Implementación de movimientos de cámara por ventana

Para la implementación de los movimientos, se ha hecho un enumerado (en `Camara.h`) que permita definirlos. En concreto
serán seis:

```c++
    enum TipoMovimiento {
        Zoom,
        Pan,
        Tilt,
        Dolly,
        Crane,
        Orbit
    };
```

En base al tipo de movimiento que esté seleccionado en la cámara (que tiene un atributo para ello), el método `mover()` se
comporta de maneras diferentes. De hecho, recibe una lista de parámetros variables. Este método luce así:

```c++
    void Camara::mover(TipoMovimiento movimiento, ...) {
        switch (movimiento) {
            case (TipoMovimiento::Zoom): {
                std::va_list args;
                va_start(args, movimiento);

                GLfloat* angulo = va_arg(args, GLfloat*);
                hacerZoom(glm::radians(*angulo));

                va_end(args);
                break;
            }
            case (TipoMovimiento::Pan): {
                std::va_list args;
                va_start(args, movimiento);

                GLfloat* variacion = va_arg(args, GLfloat*);
                hacerPan(glm::radians(*variacion));

                va_end(args);
                break;
            }
            case (TipoMovimiento::Tilt): {
                std::va_list args;
                va_start(args, movimiento);

                GLfloat* variacion = va_arg(args, GLfloat*);
                hacerTilt(glm::radians(*variacion));

                va_end(args);
                break;
            }

            case (TipoMovimiento::Dolly): {
                std::va_list args;
                va_start(args, movimiento);

                GLfloat* variacion_x = va_arg(args, GLfloat*);
                GLfloat* variacion_z = va_arg(args, GLfloat*);

                //Dolly puede ser en X o en Z
                traslacionX(*variacion_x);
                traslacionZ(*variacion_z);

                va_end(args);
                break;
            }

            case (TipoMovimiento::Crane): {
                std::va_list args;
                va_start(args, movimiento);

                GLfloat* variacion_y = va_arg(args, GLfloat*);

                //Crane es en Y
                traslacionY(*variacion_y);

                va_end(args);
                break;
            }

            case (TipoMovimiento::Orbit): {
                std::va_list args;
                va_start(args, movimiento);

                GLfloat* variacion_longitud = va_arg(args, GLfloat*);
                GLfloat* variacion_latitud = va_arg(args, GLfloat*);

                //Dolly puede ser en X o en Z
                hacer_orbit_longitud(glm::radians(*variacion_longitud));
                hacer_orbit_latitud(glm::radians(*variacion_latitud));

                va_end(args);
                break;
            }
            default:;
        }
    }
```

Las implementaciones de cada uno de los movimientos se verá a lo largo de las siguientes secciones.

#### Movimiento Zoom

Se trata de un movimiento que varía el ángulo (`fovY`) de la cámara. La operación en sí no es complicada. Sin embargo, la 
convención que se suele usar para este tipo de movimiento es usar el campo de visión horizontal (`fovX`) expresado en 
grados sexagesimales. 

Es por ello, que la función `hacerZoom` (a la que se le debe pasar el ángulo en radianes), realiza esta conversión (desde 
la fórmula que se presentó en teoría):

$$
fovY = 2 \cdot \arctan(\frac{\tan(fovX/2)}{aspect})
$$

```c++
    void PAG::Camara::hacerZoom(GLfloat angulo) {
        fovY = 2.0f * atanf(tanf(angulo * 0.5f) / aspect);
    }
```

Su implementación en la ventana correspondiente para ello consta de un _Slider_ que permite seleccionar el `fovX` en grados
que se quiere (limitado por defecto entre 20 - 120º). Este _Slider_ solo se muestra si en el desplegable de la ventana
se tiene seleccionado el movimiento de Zoom. Si se tiene otro movimiento, aparecerán los controles correspondientes.

Con este caso, se verá de forma detallada cómo se produce la actualización de las variables y cómo se encuentra implementada
la nueva ventana (con la clase `VentanaCamara`), ya que el resto de movimientos funcionan igual y conviene centrarse más
en explicar el propio movimiento (ya que son algo más complejos).

En primera instancia, la clase `VentanaCamara` luce así:

```c++
    class VentanaCamara : public Ventanas{
    public:
        static const float _lim_inf_zoom;
        static const float _lim_sup_zoom;

        VentanaCamara(float x, float y);
        void dibujar() override;
        void warn_listeners(TipoMovimiento t_movimiento, GLfloat zoom) const;

    };
```

Los límites del zoom pueden observarse en el exterior de la clase porque convendrá que `Renderer` los sepa (para que, al
hacer la modificación por ratón, se respeten los límites). Será la única trasformación que tenga los límites impuestos
por la ventana, ya que la cámara como tal no tiene límite de zoom.

Lo interesante estará en el método `dibujar()`:

```c++
    void VentanaCamara::dibujar() {
        ...

        //Modificadores fijos
        const GLfloat variacion_Pan = 2.0;  //Angulo de variación
        const GLfloat variacion_Tilt = 2.0;  //Angulo de variación
        const GLfloat traslacion_X = 0.1;  //Variación de traslación (X)
        const GLfloat traslacion_Y = 0.1;  //Variación de traslación (Y)
        const GLfloat traslacion_Z = 0.1;  //Variación de traslación (Z)
        const GLfloat variacion_Orbit = 2.0; //Angulo de variacion


        if (_renderer_listener) {
            
            //Recuperamos las variables necesarias para las ventanas desde el Renderer (actualizadas)
            TipoMovimiento *tipo_movimiento_camara = nullptr;
            GLfloat angulo_Zoom = 0.0;
            _renderer_listener->wakeUp(TipoVentana::V_Manejo_Camara, true, &angulo_Zoom, &tipo_movimiento_camara);

            if (ImGui::Begin("Manejador de cámara", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
                
                ...

                ImGui::Text("Movimiento");

                //Este vector funciona porque he puesto el mismo orden que en el enum de Camara.h
                //Es para que muestre el nombre de los enumerados
                const char* movimientos[] = { "Zoom", "Pan", "Tilt", "Dolly", "Crane", "Orbit"};

                //Sacamos el índice que ocupa el tipo de movimiento actual en el enumerado gracias a static_cast
                int movimientoActual = static_cast<int>(*tipo_movimiento_camara);

                //La ejecución entra aquí solo cuando se ha cambiado el tipo de movimiento en el desplegable
                if (ImGui::Combo("##Movimiento", &movimientoActual, movimientos, IM_ARRAYSIZE(movimientos))) {

                    //Se puede hacer la operación inversa a lo anterior (sacar un tipo de movimiento desde un índice (int))
                    *tipo_movimiento_camara = static_cast<TipoMovimiento>(movimientoActual);
                }

                switch (*tipo_movimiento_camara) {
                    case TipoMovimiento::Zoom: {
                        ImGui::Text("Ángulo");
                        bool ha_cambiado_angulo = false;
                        ha_cambiado_angulo = ImGui::SliderFloat("##SliderZoom", &angulo_Zoom, _lim_inf_zoom, _lim_sup_zoom, "%2.2fº");

                        if (ha_cambiado_angulo) {
                            _renderer_listener->wakeUp(TipoVentana::V_Manejo_Camara, false, &angulo_Zoom);
                        }
                        break;
                    }
                    
                    //Resto de movimientos ...
                }
            }
           
            ImGui::End();
        }
    }
```

Se observa como al comienzo se recuperan todas las variables de `Renderer` que esta ventana necesita tener actualizadas.
Se hace lo mismo que se presentó en la sección anterior, pasando por referencia las variables:

```c++
    void Renderer::wakeUp(TipoVentana t, bool ventana_pidiendo, ...) {
        /**
         * ----------------------------------------------
         *          RENDERER ----> VENTANAS
         * ----------------------------------------------
         */

        if (ventana_pidiendo) {

            switch (t) {
                ...
                case TipoVentana::V_Manejo_Camara: {
                    std::va_list args;
                    va_start(args, ventana_pidiendo);

                    GLfloat *angulo = va_arg(args, GLfloat*);

                    //Ventana necesita una dirección de memoria por referencia, no un valor (porque luego podrá modificar
                    //el tipo de movimiento de la cámara mediante el desplegable)
                    TipoMovimiento** t_movimiento = va_arg(args, TipoMovimiento**);

                    *angulo = _camara->getAnguloVision();
                    *t_movimiento = _camara->getTipoMovimientoActual();

                    va_end(args);
                    break;
                }
                default: ;
            }
```
_NOTA: El tipo de movimiento es un doble puntero porque interesa quedarse con la dirección de memoria del tipo de movimiento
que tiene la cámara (de cara a que la ventana pueda modificar el tipo de movimiento seleccionado desde su desplegable). Por 
tanto, se selecciona algo en el desplegable y se actualiza el tipo de movimiento de la cámara automáticamente._

De esta manera, cuando cambia el ángulo de la cámara en la ventana para hacer zoom, es el `Renderer` quien debe notificarlo
a la cámara. Esto sucede de la siguiente manera:

```c++
    void Renderer::wakeUp(TipoVentana t, bool ventana_pidiendo, ...) {
        /**
         * ----------------------------------------------
         *          RENDERER ----> VENTANAS
         * ----------------------------------------------
         */

        if (ventana_pidiendo) {
            ...

        /**
         * ----------------------------------------------
         *          VENTANAS ----> RENDERER
         * ----------------------------------------------
         */
        } else {
            switch (t) {
                ...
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
                    
                        //Otros movimientos
                    }
                }
            }
        }
```

Así, el método `mover()` de la cámara, sabiendo el tipo de movimiento que se tiene seleccionado, actúa como debería. Una vez
se ha entendido el mecanismo para que la ventana tenga actualizadas sus variables y esta sea capaz de avisar a la cámara
en último lugar, se presentarán el resto de movimientos (solo con el método `mover()`).

#### Movimiento Pan

Este movimiento consiste en la rotación de la cámara de forma horizontal. Para ello, se rota el punto _lookAt_ (desde el origen
de coordenadas de la cámara). Por tanto, debe colocarse a la cámara en el origen de coordenadas de la escena. Esta colocación
hará que se "traslade" el _lookAt_ y que, al rotar, lo haga respecto el origen de coordenadas de mundo (escena).

```c++
    void Camara::mover(TipoMovimiento movimiento, ...) {
        switch (movimiento) {
            ...
            case (TipoMovimiento::Pan): {
                std::va_list args;
                va_start(args, movimiento);

                GLfloat* variacion = va_arg(args, GLfloat*);
                hacerPan(glm::radians(*variacion));

                va_end(args);
                break;
            }
            ...
        }
    }

    void PAG::Camara::hacerPan(GLfloat angulo) {

        glm::mat4 m = glm::translate(position)
                    * glm::rotate(angulo, obtener_vector_v())
                    * glm::translate(-position);

        glm::vec4 lookAt_aux = m * glm::vec4(lookAt, 1.0f);             

        lookAt = glm::vec3(lookAt_aux);
    }
```

Lo que se está haciendo son 3 transformaciones. De atrás hacia delante, trasladamos la cámara hacia el origen de coordenadas
con _T(-position)_, luego rotamos respecto a **v** (ya que la rotación es horizontal) y luego devolvemos la cámara donde estaba.

Así, en última instancia, se aplica la transformación al punto lookAt (multiplicando por la matriz de trasformación).

#### Movimiento Tilt

Es igual que el movimiento anterior salvo por el hecho de que se hace en **vertical**. Esto causa más problemas (por vectores
colineales, en concreto `v` y `up`, que rompen la definición de parámetros de la cámara de forma brusca). Veamos la implementación.

```c++
    void Camara::mover(TipoMovimiento movimiento, ...) {
        switch (movimiento) {
            ...
            case (TipoMovimiento::Tilt): {
                std::va_list args;
                va_start(args, movimiento);

                GLfloat* variacion = va_arg(args, GLfloat*);
                hacerTilt(glm::radians(*variacion));

                va_end(args);
                break;
            }
            ...
        }
    }

    void PAG::Camara::hacerTilt(GLfloat angulo) {

        glm::vec3 v_actual = obtener_vector_v();

        glm::mat4 m = glm::translate(position)
            * glm::rotate(angulo, obtener_vector_u())
            * glm::translate(-position);

        glm::vec3 lookAt_nuevo = glm::vec3(m * glm::vec4(lookAt, 1.0f));

        //Antes de efectuar comprobamos la EXCEPCIÓN de la vertical de la cámara
        //Para ello, voy a ver si el vector v es radicalmente distinto con la trasformación que se plantea
        //(es decir, si se ha pasado al "otro lado")
        glm::vec3 nuevo_n = glm::normalize(position - lookAt_nuevo);
        glm::vec3 nueva_u = glm::normalize(glm::cross(up, nuevo_n));
        glm::vec3 nueva_v = glm::cross(nuevo_n, nueva_u);

        //Si las v son muy distintas (una mira casi al lado contrario de la anterior) el coseno es negativo
        if (glm::dot(v_actual, nueva_v) >= 0.0f) {
            lookAt = glm::vec3(lookAt_nuevo);
        }
    }
```

Para gestionar los problemas derivados de que los vectores `v` y `up` sean colineales, se optó por establecer un límite
en este movimiento (-90º a 90º). Así, lo que ocurría cuando se pasaba de este límite es que la cámara "se volteaba".

Por tanto, la comprobación que realicé fue ver si entre el sistema de coordenadas actual de la cámara y el nuevo que se
quería imponer había grandes diferencias (en concreto respecto a la orientación de `v`). Como `v` (cuando se produce el
"bug" apunta de manera contraria a la anterior `v`, es fácil ver si el coseno que forman está cerca de -1). Para hacer esto
robusto, se estableció que el coseno entre la anterior v y la nueva ha de ser positivo.


#### Movimiento Dolly y Crane

El movimiento Dolly, traslada la cámara en el eje U y N de la cámara (es decir, en el X y Z del sistema de coordenadas
local a la cámara). El movimiento Crane, traslada la cámara en el eje V (es decir, en el Y según el sistema de coordenadas
de la cámara). Por tanto, basta con sumarle a `position` y a `lookAt` una variación en los ejes `u`, `n` y `v` según
corresponda.


```c++
    void Camara::mover(TipoMovimiento movimiento, ...) {
        switch (movimiento) {
            ...
            case (TipoMovimiento::Dolly): {
                std::va_list args;
                va_start(args, movimiento);

                GLfloat* variacion_x = va_arg(args, GLfloat*);
                GLfloat* variacion_z = va_arg(args, GLfloat*);

                //Dolly puede ser en X o en Z
                traslacionX(*variacion_x);
                traslacionZ(*variacion_z);

                va_end(args);
                break;
            }

            case (TipoMovimiento::Crane): {
                std::va_list args;
                va_start(args, movimiento);

                GLfloat* variacion_y = va_arg(args, GLfloat*);

                //Crane es en Y
                traslacionY(*variacion_y);

                va_end(args);
                break;
            }
            ...
        }
    }

    void PAG::Camara::traslacionX(GLfloat variacion) {
        position = glm::vec3(position + (obtener_vector_u() * variacion));
        lookAt = glm::vec3(lookAt + (obtener_vector_u() * variacion));
    }

    void PAG::Camara::traslacionY(GLfloat variacion) {
        position = glm::vec3(position + (obtener_vector_v() * variacion));
        lookAt = glm::vec3(lookAt + (obtener_vector_v() * variacion));
    }

    void PAG::Camara::traslacionZ(GLfloat variacion) {
        position = glm::vec3(position + (obtener_vector_n() * variacion));
        lookAt = glm::vec3(lookAt + (obtener_vector_n() * variacion));
    }
```

Estos movimientos no plantean más problemas.

#### Movimiento Orbit

El movimiento Orbit hace que la cámara "orbite" de manera longitudinal o vertical (con una latitud). Se parece a los movimientos
Pan y Tilt en términos de rotación y excepciones aunque su gestión será distinta. En este caso, lo que se rota es el punto 
`position` de la cámara respecto a `lookAt`. Por tanto, esta vez se deberá centrar `lookAt` en el origen de coordenadas
de la escena y rotar `position` (respecto al eje que corresponda). Se agrupa todo en uno, quedando la siguiente implementación:


```c++
    void Camara::mover(TipoMovimiento movimiento, ...) {
        switch (movimiento) {
            ...
            case (TipoMovimiento::Orbit): {
                std::va_list args;
                va_start(args, movimiento);

                GLfloat* variacion_longitud = va_arg(args, GLfloat*);
                GLfloat* variacion_latitud = va_arg(args, GLfloat*);

                //Dolly puede ser en X o en Z
                hacer_orbit_longitud(glm::radians(*variacion_longitud));
                hacer_orbit_latitud(glm::radians(*variacion_latitud));

                va_end(args);
                break;
            }
            ...
        }
    }

    void PAG::Camara::hacer_orbit_longitud(GLfloat angulo) {
        glm::mat4 m = glm::translate(lookAt)
            * glm::rotate(angulo, obtener_vector_v())
            * glm::translate(-lookAt);

        //Aquí no hay problema con las verticales
        position = glm::vec3(m * glm::vec4(position, 1.0));

    }

    void PAG::Camara::hacer_orbit_latitud(GLfloat angulo) {

        glm::mat4 m = glm::translate(lookAt)
            * glm::rotate(angulo, obtener_vector_u())
            * glm::translate(-lookAt);

        //Aquí hay que gestionar las verticales
        glm::vec3 nueva_position = glm::vec3(m * glm::vec4(position, 1.0));

        glm::vec3 nuevo_n = glm::normalize(nueva_position - lookAt);
        glm::vec3 nueva_u = glm::normalize(glm::cross(up, nuevo_n));
        glm::vec3 nueva_v = glm::cross(nuevo_n, nueva_u);

        glm::bvec3 son_colineales = glm::epsilonEqual(abs(nuevo_n), up, glm::epsilon<float>());

        if (glm::all(son_colineales)) {
            //Si son colineales, según la teoría, si son del mismo sentido es Zxn y si no, -Zxn
            //Vemos si son del mismo sentido con el producto escalar
            if (glm::dot(up, nuevo_n) >= 0) {
                up = glm::vec3(0,0,1);
            }else {
                up = glm::vec3(0,0,-1);
            }
        }
        
        position = nueva_position;
    }

```

Se observa que la implementación longitudinal es bastante similar al movimiento Pan, solo que ahora las matrices de traslación
actúan con el punto _lookAt_ y el cambio se aplica a la posición de la cámara.

Sin embargo, la implementación del Orbit en vertical gestiona los vectores colineales de otra manera. Aquí se ha optado por
hacer que cambie el vector de referencia para montar el sistema de coordenadas de cámara si se ve que se va a producir el 
conflicto entre `v` y `up` (en un rango determinado por epsilon) ya sea cuando apuntan en el mismo sentido o en el opuesto.

De esta manera, cuando `v` y `up`son colineales, se toma al vector Z (o -Z si apuntan en sentidos contrarios) como referencia 
(con el que también se puede sacar `u` en esa circunstancia). Cuando dejan de ser colineales, se deja el vector up como estaba.

### Implementación de movimientos de cámara por ratón

Para implementar estos movimientos por ratón, basta con calcular la posición relativa de este. Para que el control sea compatible
con el resto de funciones definidas hasta el momento, se ha optado por tener en cuenta el movimiento del ratón solo si
se pulsa el **click izquierdo** (botón 1).

Así, se ha optado por tener variables globales (en `main.cpp`) que estén pendientes de una pulsación de este click y de 
la posición que tiene el cursor en la ventana:

```c++

static bool CLICK_PULSADO = false;
static double POS_X_RATON_INICIO_CLICK = -1;
static double POS_Y_RATON_INICIO_CLICK = -1;

...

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
```


Así, sustituyendo el callback de posición de ratón, podemos calcular el movimiento relativo del mismo de la siguiente manera:

```c++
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

int main() {
    
    ...
    
    glfwSetCursorPosCallback(window, callback_pos_raton_camara);    //Solo una vez antes del ciclo de ejecución
    
    ...
}
```

El método `hacerMovimientoRaton()` hace algo similar a lo que ya veíamos con `wakeUp`, actualizando la cámara según el
movimiento relativo (en x o en y) del ratón.

_Ojo, las ventanas serán conscientes de esta modificación porque cuando van a pintarse piden al `Renderer` estas variables
(como se veía anteriormente)_

De esta manera, el método encargado de hacer los movimientos de ratón es el siguiente:

```c++
    void PAG::Renderer::hacerMovimientoRaton(double movimiento_relativo_x, double movimiento_relativo_y) {
        switch (*_camara->getTipoMovimientoActual()) {

            //------------------------------
            case TipoMovimiento::Zoom: {
            //------------------------------

                //Cogemos el ángulo de visión
                GLfloat anguloVision = _camara->getAnguloVision();
                anguloVision = anguloVision + movimiento_relativo_y/2;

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
                GLfloat variacion = movimiento_relativo_x/2;
                _camara->mover(TipoMovimiento::Pan, &variacion);
                break;
            }

            //------------------------------
            case TipoMovimiento::Tilt: {
            //------------------------------

                //Directamente se mueve la cámara con el movimiento relativo de X
                GLfloat variacion = movimiento_relativo_y/2;
                _camara->mover(TipoMovimiento::Tilt, &variacion);
                break;
            }

            //------------------------------
            case TipoMovimiento::Dolly: {
            //------------------------------

                //Directamente se mueve la cámara con el movimiento relativo de X o Z
                GLfloat variacion_x = -(movimiento_relativo_x/50);
                GLfloat variacion_z = -(movimiento_relativo_y/50);
                _camara->mover(TipoMovimiento::Dolly, &variacion_x, &variacion_z);
                break;
            }

            //------------------------------
            case TipoMovimiento::Crane: {
            //------------------------------

                //Directamente se mueve la cámara con el movimiento relativo de X o Z
                GLfloat variacion_y = -(movimiento_relativo_y/50);
                _camara->mover(TipoMovimiento::Crane, &variacion_y);
                break;
            }

            //------------------------------
            case TipoMovimiento::Orbit: {
            //------------------------------

                //Directamente se mueve la cámara con el movimiento relativo de X o Z
                GLfloat variacion_y = movimiento_relativo_y/2;
                GLfloat variacion_x = movimiento_relativo_x/2;
                _camara->mover(TipoMovimiento::Orbit, &variacion_x, &variacion_y);
                break;
            }

            default: ;
        }
    }
```


#### Diagrama de clases tras implementar la cámara

```mermaid
classDiagram
    namespace PAG {

        class Renderer {
            Implementa llamadas de OpenGL
        }

        class GUI { 
            Usa la biblioteca ImGui
        }

        class Ventanas {
            <<abstracta>>
        }

        class VentanaMensajes {

        }

        class VentanaSelectorColorFondo {

        }

        class VentanaSelectorEscala {

        }

        class VentanaTextoShader {

        }

        class VentanaCamara{

        }

        class Listener {
            +virtual void wakeUp ( TipoVentana t, bool ventana_pidiendo ... ) = 0;
        }
        
        class ShaderProgram{
            
        }

        class Camara{

            glm::vec3 position;
            glm::vec3 lookAt;
            glm::vec3 up;


            GLfloat fovY;
            GLfloat aspect;
            GLfloat zNear;
            GLfloat zFar;

            TipoMovimiento _tipoMovimientoSeleccionado;

            Camara(float anchoVentana, float altoVentana);
            glm::mat4 getMatVP ();
            void redimensionar(float ancho, float alto);
            GLfloat getAnguloVision() const;
            TipoMovimiento* getTipoMovimientoActual ();
            void mover(TipoMovimiento tipo, ...);
        }
    }

    class main {
        Módulo main.cpp que lleva GLFW
    }

    Ventanas --> "0..1" Listener : almacena

    Ventanas <|-- VentanaMensajes
    Ventanas <|-- VentanaSelectorColorFondo
    Ventanas <|-- VentanaSelectorEscala
    Ventanas <|-- VentanaTextoShader
    Ventanas <|-- VentanaCamara

    GUI "1" --> "0..*" Ventanas : dibuja
    
    VentanaSelectorColorFondo --> Listener : comunicacion bidireccional
    VentanaTextoShader --> Listener : comunicacion bidireccional
    VentanaCamara --> Listener : comunicacion bidireccional

    main --> Renderer : usa getInstancia()
    main --> GUI : usa getInstancia()
    Renderer --> ShaderProgram
    Renderer --> Camara
    Renderer --|> Listener : implementa wakeUp()
```

## Práctica 6

### Importación de modelos OBJ desde una ruta

Para la importación de modelos OBJ (desde la ruta `/modelos` del proyecto), se ha optado por la librería `Assimp` y la 
incorporación de una nueva clase `Modelo` que permita procesar estos ficheros.

Esta clase almacena todas las estructuras necesarias para pintar el modelo, concretamente las siguientes:

```c++
        GLuint idVAO = 0; // Identificador del vertex array object
        GLuint idVBO_posiciones = 0; // Identificador del vertex buffer object de posiciones
        GLuint idVBO_colores = 0; // Identificador del vertex buffer object de colores
        GLuint idIBO = 0; // Identificador del index buffer object

        std::vector<glm::vec3> _vertices;
        std::vector<glm::vec3> _normales;
        std::vector<unsigned int> _indices;

        std::string _directorio;
        ShaderProgram _shader_modelo;
```
_NOTA: Se optó por tener 2 VBOs separados (por ahora) para tener una mejor gestión (a nivel de eliminación) de los mismos._

Las responsabilidades de la clase `Modelo` son las siguientes:

- Cargar el `ShaderProgram` que va a usar el modelo.
- Cargar su fichero `.obj`.
- Aplicar las transformaciones (traslación, rotación, escalado) a cada modelo.

Las primeras 2 se verán aquí, mientras que la incorporación de transformaciones será objeto de una sección posterior
(para analizarlo junto a la ventana que permite estas transformaciones).

#### Cargar el ShaderProgram del modelo

Para esto, se ha desacoplado la llamada de carga del ShaderProgram (de `Renderer`) a esta clase. Esto es así porque la 
ventana que se tenía para cargar los shaders ahora permite **cargar modelos** y **cargar shaders**. Por tanto, en esencia
lo que "notificará" la ventana a `Renderer` es la **creación de un modelo** (que, como he mostrado, encapsula esas utilidades).

Así, la implementación es realmente sencilla:

```c++
    bool PAG::Modelo::cargar_shader_program(std::string ruta) {
        try {
            _shader_modelo = ShaderProgram();
            _shader_modelo.creaShaderProgram(ruta);
            return true;
        } catch (std::exception &e) {
            std::cout << "\n--------------------\n" << "ERROR::SHADER:: " << e.what() <<
                    "\n--------------------\n" << std::endl;
            return false;
        }
    }
```

_NOTA: Esta función, es una función privada de la clase modelo ya que se utilizará en el constructor_


#### Cargar el fichero OBJ del modelo

Este proceso se ha dividido en varias etapas (separadas cada una en su función). Primero, la librería `Assimp` accede a 
la ruta de fichero que se le pase y rellena su **estructura** para el modelo que se busca representar. Si rellena
satisfactoriamente sus estructuras, es porque la ruta existe y el fichero OBJ está correctamente conformado.

Por tanto, al igual que en la carga del ShaderProgram, se lanzará una excepción si hay algún problema con la ruta o el 
fichero:

```c++
    bool PAG::Modelo::cargar_modelo(std::string ruta)
    {
        //Cargamos ficheros de shaders (vértices y fragmento)
        Assimp::Importer importador;
        const aiScene *escena = importador.ReadFile(ruta, aiProcess_JoinIdenticalVertices | aiProcess_Triangulate | aiProcess_GenSmoothNormals);

        if(!escena || escena->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !escena->mRootNode)
        {
            std::cout << "ERROR::ASSIMP::" << importador.GetErrorString() << std::endl;
            return false;
        }
        _directorio = ruta.substr(0, ruta.find_last_of('/'));

        procesarMalla(*escena->mMeshes);
        return true;
    }
```

_NOTA: Este y los siguientes métodos serán privados ya que se integrarán en el constructor o mediante otros métodos públicos._

De esta forma, el método de carga de modelo llama al siguiente paso, el procesado de la malla (con la estructura que nos
ha proporcionado la librería `Assimp`). Este método se encarga de rellenar los vértices, índices y normales del modelo
a partir de la estructura de la malla de `Assimp`. Su implementación es la siguiente:

```c++
    void PAG::Modelo::procesarMalla(aiMesh *mesh)
    {

        //Procesar los vértices y normales
        for(unsigned int i = 0; i < mesh->mNumVertices; i++)
        {
            //Hay que tener en cuenta la posición inicial del modelo
            _vertices.emplace_back(mesh->mVertices[i].x + _posicion[0], mesh->mVertices[i].y + _posicion[1], mesh->mVertices[i].z + _posicion[2]);

            _colorVertice.emplace_back(mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z);
        }

        //Procesamos los índices
        for(unsigned int i = 0; i < mesh->mNumFaces; i++)
        {
            for(unsigned int j = 0; j < mesh->mFaces[i].mNumIndices; j++)
            {
                _indices.push_back(mesh->mFaces[i].mIndices[j]);
            }
        }

        //OJO: usaré las normales como color del objeto...
        creaVAO(_vertices, _normales, _indices);
    }
```

Obsérvese que se está asignando como color las normales del modelo. Esto es una cosa propia de esta práctica para poder observar
el modelo de forma distinguible. 

Posteriormente, deben introducirse estas estructuras (vértices y colores) en un VAO (estructura de OpenGL para la VRAM de la GPU). Esto, que 
antes estaba integrado en la clase `Renderer` se ha desacoplado e incorporado en esta clase. El relleno de estos elementos
se produce de la misma manera que ya se tenía (ahora con datos sobre el color):

```c++
    void PAG::Modelo::creaVAO(std::vector<glm::vec3> vertices, std::vector<glm::vec3> color, std::vector<unsigned int> indices) {

        //Generación y activación del VAO
        glGenVertexArrays(1, &idVAO);
        glBindVertexArray(idVAO);

        //Datos de posiciones (location = 0)
        glGenBuffers(1, &idVBO_posiciones);
        glBindBuffer(GL_ARRAY_BUFFER, idVBO_posiciones);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(glm::vec3), vertices.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
        glEnableVertexAttribArray(0); //Colocamos posición de vértices como atributo 0

        //Datos de color (location = 1)
        glGenBuffers(1, &idVBO_colores);
        glBindBuffer(GL_ARRAY_BUFFER, idVBO_colores);
        glBufferData(GL_ARRAY_BUFFER, color.size() * sizeof(glm::vec3), color.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
        glEnableVertexAttribArray(1); //Colocamos color de vértices como atributo 1

        //Procesamiento de índices (IBOs)
        glGenBuffers(1, &idIBO);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, idIBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
    }
```
_NOTA: los tamaños de las estructuras se han cambiado al usar el `glm:vec3` que ya integra 3 datos por cada instancia._

Todo este proceso se lanza nada más crear el objeto de la clase `Modelo`. Recuérdese que es posible que se lancen excepciones
en algunos métodos por lo que se ha de gestionar adecuadamente (no creando el modelo). Por tanto, el constructor tiene el siguiente aspecto:

```c++
    PAG::Modelo::Modelo(const std::string& nombreModelo, const char *rutaOBJ, const std::string &rutaShader, glm::vec3 posicion)
        : _posicion(posicion), _nombreModelo(nombreModelo){
        
        if (!cargar_shader_program(rutaShader)) {
            throw std::runtime_error("No se pudo cargar el shader: " + rutaShader);
        }
        if (!cargar_modelo(rutaOBJ)) {
            throw std::runtime_error(std::string("No se pudo cargar el modelo: ") + rutaOBJ);
        }
    }
```

Posteriormente, el modelo tendrá un método para ser dibujado cuando el `Renderer` "pinte un nuevo frame": `Dibujar()`. Este método
llamará (como ya hacía `Renderer`) a los métodos de OpenGL que permiten el dibujado del modelo con el VAO y los
índices del mismo.

```c++
    void Modelo::Dibujar() {
        glBindVertexArray(idVAO);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, idIBO);
        glDrawElements(GL_TRIANGLES, _indices.size(), GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);
    }
```

De esta forma, la clase `Renderer` llamará a este método (y obtendrá datos de los `ShaderProgram`) por cada modelo que +
tenga en su vector de modelos cargados:

```c++
    void Renderer::refrescar() {
        glClearColor(_colorFondo[0], _colorFondo[1], _colorFondo[2], _colorFondo[3]);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); //Limpia el buffer actual

        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

        if (!_modelos.empty()) {
            for (Modelo *modelo: _modelos) {
                glUseProgram(modelo->getShaderModelo()->id_sp());
                controlar_uniforms(modelo);

                modelo->Dibujar();
            }
        }
    }
```

Posteriormente, es importante el destructor de la clase `Modelo`, que debe liberar las estructuras creadas cuando se elimina
el modelo del `Renderer`:


```c++
    Modelo::~Modelo() {
        //Liberamos recursos del modelo
        if (idVBO_posiciones != 0) {
            glDeleteBuffers(1, &idVBO_posiciones);
        }
        if (idVBO_colores != 0) {
            glDeleteBuffers(1, &idVBO_colores);
        }
        if (idIBO != 0) {
            glDeleteBuffers(1, &idIBO);
        }
        if (idVAO != 0) {
            glDeleteVertexArrays(1, &idVAO);
        }
    }
```
_En este caso se liberan las estructuras de VRAM relativas a los VBO de posición y color del objeto, así como los índices 
y el VAO correspondiente._

### Selector de ficheros

Para facilitar la importación de modelos, se ha integrado el proyecto [imgui-filebrowser](https://github.com/AirGuanZ/imgui-filebrowser/tree/master)
en cuyo `README.me` se detalla cómo se implementa.

Así, la ventana que se tenía para la carga de `ShaderPrograms`, ahora se dedicará a la selección de modelos y de su shader 
asociado. Entonces, su declaración pasa a ser la siguiente:

```c++
    class VentanaCargaModeloYShader : public Ventanas{
    private:
        ImGui::FileBrowser _file_browser;
        std::string _nombreModelo;
        std::string _rutaModelo;
        std::string _nombreShader;
    public:
        VentanaCargaModeloYShader(float x, float y);
        void dibujar() override;

        void warn_listeners() const;
    };
```

El objeto `FileBrowser` para buscar ficheros, se inicializa en el constructor introduciendo algunos parámetros relativos
a su apariencia, ruta de trabajo y tipos de ficheros que se buscan (en este caso .obj):

```c++
    VentanaCargaModeloYShader::VentanaCargaModeloYShader(float x, float y) {
        this->pos_x = x;
        this->pos_y = y;

        std::string carpetaModelos = "modelos";
        
        //Buscador de modelos
        _file_browser = ImGui::FileBrowser();
        _file_browser.SetPwd(std::filesystem::current_path() / carpetaModelos);
        _file_browser.SetTitle("Buscador de modelos .obj");
        _file_browser.SetTypeFilters({".obj"});
    }
```


Una vez se ha iniciado, se ha implementado un botón que abre esta ventana. Esto llama al método `Open()` que ya nos permite
seleccionar el fichero.

Según la implementación presente en el repositorio, tras terminarse el dibujado de la ventana, puede extraerse la ruta que 
del fichero que haya elegido el usuario. Así, se rellenan las variables `_nombreModelo` y `_rutaModelo`.

```c++
    void VentanaCargaModeloYShader::dibujar() {
        ...
        
        bool _botonCargaPresionado = false;

        if (ImGui::Begin("Cargador de Modelo y Shader", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ...

            if (ImGui::Button("Buscar Modelo")) {
                _file_browser.Open();       //<----- Apertura de ventana
            }

            if (!_rutaModelo.empty()) {
                ImGui::Text("Ruta de fichero:");
                _nombreModelo = _rutaModelo.substr(_rutaModelo.find_last_of("\\/") + 1);
                ImGui::TextDisabled(_nombreModelo.c_str());
            }

            ImGui::Text("Nombre de fichero de shader:");
            ImGui::InputText("##TextoShader", &_nombreShader, ImGuiInputTextFlags_AutoSelectAll);
            _botonCargaPresionado = ImGui::Button("Cargar");
        }

        if (_botonCargaPresionado) {
            ...
            warn_listeners();
        }

        // Si la ventana no está desplegada, Begin devuelve false
        ImGui::End();

        //Gestión de ruta devuelta por la selección del usuario en la ventana (extraído del repositorio)
        _file_browser.Display();

        if(_file_browser.HasSelected())
        {
            _rutaModelo = _file_browser.GetSelected().string();
            _file_browser.ClearSelected();
        }
    }
```

Aquí, se llamará a la clase `Renderer` cuando se pulse el botón "Cargar". Se le enviará la ruta del modelo, su nombre y 
la ruta del `ShaderProgram`:

- Su **ruta** permitirá cargarlo.
- Su **nombre** permitirá rellenar el menú de transformaciones de la ventana correspondiente.
  - En este punto, es importante destacar que no se permiten nombres repetidos.
- **Ruta del `ShaderProgram`** a cargar.

```c++
    void VentanaCargaModeloYShader::warn_listeners() const {
        if (_renderer_listener) {
            _renderer_listener->wakeUp(TipoVentana::V_Texto_Shaders, false, _nombreModelo.c_str(), _rutaModelo.c_str(), _nombreShader.c_str());
        }
    }
```

Así, la clase `Renderer` gestiona la notificación de esta manera:

```c++
    void Renderer::wakeUp(TipoVentana t, bool ventana_pidiendo, ...) {
        if (ventana_pidiendo) {
            ...
        } else {
            switch (t) {
                ...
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
                            //Cargamos el modelo
                            Modelo *modelo = new Modelo(nombreModelo, rutaModelo.c_str(), nombreShader, {0,0,0});

                            //Una vez se ha cargado bien, lo añadimos al vector de modelos
                            _modelos.push_back(modelo);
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
            ...
        }
    }
```

Así, se añade al vector un modelo que podrá eliminarse del vector mediante otra ventana (la de transformaciones, que 
se verá en la siguiente sección).


### Transformaciones de modelos (translación, rotación, escalado)

Para las transformaciones se ha optado por implementar todas en una ventana que permite seleccionar un modelo del vector
de `Renderer`, aplicar transformaciones y borrar ese modelo de la escena (y, por tanto, del vector de `Renderer`).

Primero, comenzaré con la interfaz (en forma de método público) implementada para realizar transformaciones sobre modelos.
He aquí su implementación:

```c++
    void Modelo::aplicarTransformacion(TipoAccion tipo_transformacion, const glm::mat4 &transformacion) {

        //TRANSFORMACIÓN GENERAL DEL MODELO

        // Se acumulan las transformaciones en la matriz de modelado del modelo (hago lo de la posición para que las
        // rotaciones se hagan sobre sí mismas
        matrizModelado = matrizModelado * glm::translate(glm::mat4(1.0f), _posicion) * transformacion * glm::translate(glm::mat4(1.0f), -_posicion);
```

Se puede observar cómo la matriz de modelado nos permite aplicar las transformaciones sobre el **centroide del modelo**. Para
lograrlo, se traslada el modelo al origen de la escena, se transforma y se devuelve a su lugar. Esa transformación se 
aplica a sus vértices. No hace falta actualizar el atributo de posición del modelo ya que todas las traslaciones, rotaciones
y escalados se quedan ya almacenados en la matriz de modelado. Por tanto, simplemente debemos asegurarnos de que a la 
transformación se le "reste" la posición original desde la que parte el modelo.

Posteriormente, es importante observar la implementación de la ventana y los parámetros que esta necesita para saber qué
modelos se encuentran en `Renderer` (a fin de poder seleccionarlos). Es por ello que considero conveniente presentar
esta implementación a trozos. Primero veamos su declaración en el `.h`:


```c++
    class VentanaTrasformacionesModelos : public Ventanas{
        std::string _nombreModeloSeleccionado;
        int _indiceModeloSeleccionado = -1;   //Indice equivalente al vector de modelos de Renderer.cpp

        //--------------------------
        //Operaciones con el modelo
        //--------------------------
        PAG::TipoAccion _operacion_a_realizar = PAG::TipoAccion::Traslacion;

        //Traslación
        GLfloat trasl_x_relativa = 0.0;
        GLfloat trasl_y_relativa = 0.0;
        GLfloat trasl_z_relativa = 0.0;

        //Rotación
        GLfloat rot_x = 0.0;
        GLfloat rot_y = 0.0;
        GLfloat rot_z = 0.0;

        //Escalado
        GLfloat escala = 1.0;

    public:
        VentanaTrasformacionesModelos(float x, float y);
        void dibujar() override;
    };
```

La ventana escogerá un modelo (por su nombre unívoco) y guardará el tipo de transformación a realizar junto con los 
parámetros relativos a dicha transformación. Así, cuando se presione "Transformar", esos parámetros se enviarán
a `Renderer` (que buscará por nombre el modelo al que se le aplica la transformación para realizarla).

Veamos la implementación del método `dibujar()`:

```c++
    void VentanaTrasformacionesModelos::dibujar() {
        //Posición a dibujar
        ImGui::SetNextWindowPos(ImVec2(pos_x, pos_y), ImGuiCond_Once);

        if (_renderer_listener) {
            //Recuperamos los modelos que tenga el Renderer (solo sus nombres, ya que no van repes)
            std::vector<const char*> nombreModelos;
            _renderer_listener->wakeUp(TipoVentana::V_Trasformaciones_Modelos, true, &nombreModelos);

            ...

            //Sacamos el índice que ocupa el tipo de acción actual (como hice con la cámara)
            int i_operacionSeleccionada = static_cast<int>(_operacion_a_realizar);
            const char* transformaciones[] = {"Traslacion", "Rotacion en X", "Rotacion en Y", "Rotacion en Z", "Escalado"};  
            
            if (ImGui::Begin("Transformaciones de modelos", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
                
                ...

                if (!nombreModelos.empty()) {
                    ImGui::Text("Modelo seleccionado:               ");

                    //La ejecución entra aquí solo cuando se ha cambiado el tipo de movimiento
                    if (ImGui::Combo("##Modelo seleccionado", &_indiceModeloSeleccionado, nombreModelos.data(), (int)nombreModelos.size())) {

                        //Al hacer click en una de las opciones, su índice hace referencia al nombre de modelo seleccionado
                        _nombreModeloSeleccionado = nombreModelos[_indiceModeloSeleccionado];
                    }

                    if (_indiceModeloSeleccionado != -1) {
                        ImGui::Text("Transformación:               ");

                        if (ImGui::Combo("##Transformacion seleccionada", &i_operacionSeleccionada, transformaciones, IM_ARRAYSIZE(transformaciones))) {
                            //Se selecciona una transformacion...
                            _operacion_a_realizar = static_cast<TipoAccion>(i_operacionSeleccionada);
                        }

                        /**
                         *  SLIDERS PARA TRANSFORMAR EL MODELO....
                         */
                        ...
                    }
                
                    if (ImGui::Button("Borrar Modelo")) {
                        PAG::TipoAccion borrado = PAG::TipoAccion::Borrar;
                        _renderer_listener->wakeUp(TipoVentana::V_Trasformaciones_Modelos, false, &borrado, &_nombreModeloSeleccionado);
                    }

                    ImGui::SameLine();

                    if (ImGui::Button("Transformar")) {

                        glm::mat4 m1;

                        switch (_operacion_a_realizar) {
                            case (TipoAccion::Traslacion): {
                                m1 = glm::translate(glm::vec3(trasl_x_relativa, trasl_y_relativa, trasl_z_relativa));
                                break;
                            }
                            case (TipoAccion::RotacionX): {
                                glm::mat4 m = glm::rotate(glm::radians(rot_x), glm::vec3(1,0,0));
                                break;
                            }
                            case (TipoAccion::RotacionY): {
                                glm::mat4 m = glm::rotate(glm::radians(rot_y), glm::vec3(0,1,0));
                                break;
                            }
                            case (TipoAccion::RotacionZ): {
                                glm::mat4 m = glm::rotate(glm::radians(rot_z), glm::vec3(0,0,1));
                                break;
                            }
                            case (TipoAccion::Escalado): {
                                //Considero escalado uniforme
                                m1 = glm::scale(glm::vec3(escala, escala, escala));
                                break;
                            }
                            default:;
                        }

                        _renderer_listener->wakeUp(TipoVentana::V_Trasformaciones_Modelos, false, &_operacion_a_realizar, &_nombreModeloSeleccionado, &m1);

                        //Dejo las variables a 0 para que sea más fácil operar con ellas
                        trasl_x_relativa = 0.0;
                        trasl_y_relativa = 0.0;
                        trasl_z_relativa = 0.0;

                        rot_x = 0.0;
                        rot_y = 0.0;
                        rot_z = 0.0;

                        escala = 1.0;

                    }
                }else {
                    ImGui::Text("          Carga algún modelo           ");
                    _indiceModeloSeleccionado = -1;
                }

            }

            // Si la ventana no está desplegada, Begin devuelve false
            ImGui::End();
        
            }
        }
    }
```

Se puede observar cómo se envía al `Renderer` la señal de eliminar un modelo o de transformarlo (adjuntando en este caso
un tipo de transformación y la matriz asociada).

En este código aparentemente intuitivo hay un problema. El `Combo` de las transformaciones es fácil de gestionar
(ya que tenemos una cantidad fija de transformaciones predefinidas que nunca cambia). Es como el `Combo` que se veía
con el tipo de transformaciones de cámara. Se tiene un índice que hace referencia al elemento (del enum) pulsado y 
viceversa sin mayor problema (gracias al `static_cast`).

Sin embargo, el primer `Combo` que permite elegir los modelos es más problemático con esto. Es posible añadir
y eliminar modelos de esta lista. Por tanto el índice y el vector pueden no estar correlacionados entre refrescos.

Añadir no es problemático, ya que si el índice estaba apuntando a un _item_ concreto, este sigue existiendo. El problema
surge con la eliminación. Es posible que el índice se quede apuntando a un _item_ que ya no existe. Por tanto, hay
que poner solución a esto con la siguiente implementación (antes de que la ventana se inicie):

```c++
           //Recuperamos los modelos que tenga el Renderer (solo sus nombres, ya que no van repes)
            std::vector<const char*> nombreModelos;

            _renderer_listener->wakeUp(TipoVentana::V_Trasformaciones_Modelos, true, &nombreModelos);

            //Buscamos si existe el nombre que se tenía
            bool nombreSigueExistiendo = false;
            
            for (int i=0; i<nombreModelos.size(); i++) {
                if (nombreModelos[i] == _nombreModeloSeleccionado) {
                    nombreSigueExistiendo = true;
                }
            }

            if (!nombreSigueExistiendo && !nombreModelos.empty()) {
                //Si se tiene referencia a un objeto anterior que ya no existe, apuntamos al primero que haya (si queda alguno)
                _indiceModeloSeleccionado = 0;
                _nombreModeloSeleccionado = nombreModelos[_indiceModeloSeleccionado];
            }
```

Si el modelo deja de existir, la solución propuesta escoge el primer elemento que haya en el vector. En caso de no
haber elementos en el vector, se salta este condicional y la ventana muestra "Carga algún modelo" (para no acceder a 
índices inexistentes).

Habiendo gestionado esto, ya solo queda ver cómo el `Renderer` transmite el mensaje de borrado o de transformación a los
modelos:

```c++
    void Renderer::wakeUp(TipoVentana t, bool ventana_pidiendo, ...) {
        if (ventana_pidiendo) {
            ...
        } else {
            switch (t) {
                ...
                }
            case TipoVentana::V_Trasformaciones_Modelos: {
                std::va_list args;
                va_start(args, ventana_pidiendo);

                /**
                 *  La ventana pasa (TipoAccion, nombreModelo, y params necesarios)
                 */

                PAG::TipoAccion* tipo_accion = va_arg(args, PAG::TipoAccion*);
                std::string * nombreModelo = va_arg(args, std::string*);

                //Se actualizarían los parámetros de la cámara según el tipo
                if (*tipo_accion == TipoAccion::Borrar) {
                    borrar_modelo_por_nombre(*nombreModelo);
                }else {
                    //Es una transformación (basta con multiplicar la matriz)
                    glm::mat4* transformacion = va_arg(args, glm::mat4*);
                    transformar_modelo_por_nombre(*nombreModelo, *tipo_accion, *transformacion);
                }
                break;
            }
        }
    }
```

Los métodos auxiliares mostrados (de borrado o transformación por nombre) solo recorren el vector y aplican la operación 
que definen. Quizá el más llamativo sea el de borrar modelos:


```c++
    void Renderer::borrar_modelo_por_nombre(const std::string& nombreModelo) {
        for (int i=0; i<_modelos.size(); i++) {
            if (_modelos[i]->_nombreModelo == nombreModelo) {

                std::cout << "Se ha borrado " << _modelos[i]->_nombreModelo << std::endl;

                delete _modelos[i];
                _modelos[i] = nullptr;
                _modelos.erase(_modelos.begin() + i);
                return;
            }
        }
    }
```
_Se borra el puntero y, posteriormente, se borra la "celda" del vector (para que en el selector de la ventana no aparezcan
elementos vacíos)._


### Posicionamiento aleatorio

Al importar una gran cantidad de modelos, todos aparecían en el mismo lugar de la escena (solapándose). Para gestionar esto
se ha optado por establecer una posición aleatoria en un rango determinado.

Para ello, basta con iniciar una semilla (en mi caso, en el constructor del `Renderer`) y producri esa aleatoriedad
a la hora de crear cada uno de los modelos (cuando notifique la carga de un modelo la ventana correspondiente). Es por 
ello por lo que la posición inicial es un parámetro a pasar al constructor del `Modelo`. Quedará así:

```c++
    void Renderer::wakeUp(TipoVentana t, bool ventana_pidiendo, ...) {
        if (ventana_pidiendo) {
            ...
        } else {
            switch (t) {
                ...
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
                              // Distribución entre -2 y 2
                              std::uniform_real_distribution<float> distribucion(-2.0f, 2.0f);

                              // Generar coordenadas aleatorias
                              float x = distribucion(_genRandomPos);
                              float y = distribucion(_genRandomPos);
                              float z = distribucion(_genRandomPos);

                              Modelo *modelo = new Modelo(nombreModelo, rutaModelo.c_str(), nombreShader, {x,y,z});

                            //Una vez se ha cargado bien, lo añadimos al vector de modelos
                            _modelos.push_back(modelo);
                        } catch (std::exception &e) {
                            //Excepción
                        }
                    } else {
                        //Excepción
                    }
                } else {
                    //Excepción
                }

                va_end(args);
                break;
            }
            ...
        }
    }
```
_NOTA: la librería usada para esto ha sido `<random>`._


### Diagrama de clases UML

```mermaid
classDiagram
    namespace PAG {

        class Renderer {
            Implementa llamadas de OpenGL
        }

        class GUI { 
            Usa la biblioteca ImGui
        }

        class Ventanas {
            <<abstracta>>
        }

        class VentanaMensajes {

        }

        class VentanaSelectorColorFondo {

        }

        class VentanaSelectorEscala {

        }

        class VentanaCargaModeloYShader {

        }
        
        class FileBrowser {
            Selector visual de ficheros 
        }

        class VentanaTrasformacionesModelos {
  
        }

        class VentanaCamara{

        }

        class Listener {
            +virtual void wakeUp ( TipoVentana t, bool ventana_pidiendo ... ) = 0;
        }
        
        class ShaderProgram{
            Gestiona la carga de Shaders
        }

        class Camara{
            Gestiona la matriz de visión y proyección
        }
        
        class Modelo{
          GLuint idVAO = 0; 
          GLuint idVBO_posiciones = 0; 
          GLuint idVBO_colores = 0; 
          GLuint idIBO = 0; 

          std::vector<glm::vec3> _vertices;
          std::vector<glm::vec3> _colorVertice;
          std::vector<unsigned int> _indices;

          std::string _directorio;
          ShaderProgram _shader_modelo;

          std::string _nombreModelo;

          glm::vec3 _posicion;

          Modelo(const string& nombre, const char *rutaOBJ, const string &r_Shader, glm::vec3 pos_ini);
          ~Modelo();
          ShaderProgram* getShaderModelo();
          void Dibujar();
          void aplicarTransformacion(TipoAccion tipo_transformacion, const glm::mat4 &transformacion);

          bool cargar_shader_program(std::string ruta);
          bool cargar_modelo(std::string ruta);
          void procesarMalla(aiMesh *mesh);
          void creaVAO(std::vector<glm::vec3> vertices, std::vector<glm::vec3> color, std::vector<unsigned int> indices);
        }
    }

    class main {
        Módulo main.cpp que lleva GLFW
    }

    Ventanas --> "0..1" Listener : almacena

    Ventanas <|-- VentanaMensajes
    Ventanas <|-- VentanaSelectorColorFondo
    Ventanas <|-- VentanaSelectorEscala
    Ventanas <|-- VentanaCargaModeloYShader
    Ventanas <|-- VentanaTrasformacionesModelos
    Ventanas <|-- VentanaCamara
    
    VentanaCargaModeloYShader --> FileBrowser

    GUI "1" --> "0..*" Ventanas : dibuja

    main --> Renderer : usa getInstancia()
    main --> GUI : usa getInstancia()
    Modelo --> ShaderProgram
    Renderer --> Camara
    Renderer "1" --> "0..*" Modelo
    Renderer --|> Listener : implementa wakeUp()
```

_NOTA: Se han eliminado las relaciones explícitas de las ventanas con el Listener para simplificar el diagrama (en las
anteriores secciones era simplemente visual para entender el mecanismo del patrón observador). Además, se ha detallado
solo la implementación de la clase `Modelo` para que el diagrama no se complique (ya que la de FileBrowser es grande).
La implementación de la clase `FileBrowser` puede observarse en el repositorio anteriormente mencionado ([imgui-filebrowser](https://github.com/AirGuanZ/imgui-filebrowser/tree/master))._


## Práctica 7

### Adición de materiales a los modelos

En esta práctica se ha añadido la clase básica `Material`, con todos los atributos que influirán en la posterior iluminación
de un modelo. La clase es básica. Luce así:


```c++
    class Material {

    public:
        std::string nombre;

        glm::vec3 ka;
        glm::vec3 kd;
        glm::vec3 ks;

        GLfloat brillo;

        Material(const std::string& nombre, const glm::vec3 &ka, const glm::vec3 &kd, const glm::vec3 &ks, GLfloat brillo)
            : nombre(nombre),
              ka(ka),
              kd(kd),
              ks(ks),
              brillo(brillo) {
        }

        ~Material() = default;
    };
```

Esta clase (con atributos públicos para una mayor manejabilidad por el resto de ficheros) ha permitido asignar materiales
a cada uno de los objetos. La gestión de los materiales en realidad la lleva a cabo el `Renderer`, que almacena un vector
de punteros a materiales. Estos punteros (con el uso de una ventana que posteriormente se presentará) se asignan a cada 
modelo según se quiera.

Se ha elegido esta opción para independizar la gestión de materiales de los modelos. Así, el usuario puede crear más de 
un material e ir asignando cómodamente estos a los modelos (pudiendo asignar un mismo material a muchos modelos de forma
más cómoda).

```c++
    class Renderer : public Listener {
    private:
        ...

       //Modelos
       std::vector<Modelo*> _modelos;
       std::vector<Material*> _materiales;
        
        ...
    }
```

```c++
    class Modelo {
    private:

        ...
        
        Material* _material = nullptr;
        
        ...
    }
```


### Ventana para gestionar materiales

Se ha añadido una ventana que tienen 3 objetivos a la hora gestionar los materiales:

- Añadir materiales nuevos.
- Modificar o borrar materiales existentes.
- Asignar materiales a modelos.

Estos 3 objetivos se han introducido en pestañas de ImGui (se hace con `BeginTabBar` y `BeginTabItem`).
Además, se ha creado un enumerado llamado `TipoAccionMaterial` que permitirá discernir la acción que se está desarrollando
(según la pestaña). Analicemos cada una de las ventanas y el efecto que provocan en `Renderer`.

Esta ventana tiene una gran variedad de atributos por cada pestaña. Por ello, conviene revisarlos según la siguiente
implementación:

```c++
    class VentanaGestionMateriales : public Ventanas{

        TipoAccionMaterial _accion_actual = TipoAccionMaterial::Anadir_material;

        //Atributos al añadir material nuevo
        std::string _nombre_material_anadir;

        glm::vec3 _colorAmbiental_anadir = glm::vec3(0.0f,0.0f, 0.0f);
        glm::vec3 _colorDifuso_anadir = glm::vec3(0.0f,0.0f, 0.0f);
        glm::vec3 _colorEspecular_anadir = glm::vec3(0.0f,0.0f, 0.0f);

        GLfloat _brillo_anadir = 1.0f;

        //Atributos para modificar material
        std::string _nombreMaterialSeleccionado;
        int _indiceMaterialSeleccionado = -1;   //Indice equivalente al vector de materiales de Renderer.cpp

        //Atributos para asignar a un modelo
        std::string _nombreModeloSeleccionado;
        int _indiceModeloSeleccionado = -1;   //Indice equivalente al vector de modelos de Renderer.cpp

        public:
            VentanaGestionMateriales(float x, float y, bool minimizada);
            void dibujar() override;
    };
```


#### Añadir materiales nuevos

Para añadir un material, se otorgan los controles que permiten modificar las variables de la clase `Material` presentada
anteriormente:

```c++
      ...

       _accion_actual = TipoAccionMaterial::Anadir_material;

      ImGui::Text("Nombre del material");
      ImGui::InputText("##TextoShader", &_nombre_material_anadir, ImGuiInputTextFlags_AutoSelectAll);
      ImGui::Text("Ambiental (Ka)");
      ImGui::ColorEdit3("##Ambiental (Ka)", &_colorAmbiental_anadir[0]);   //Primera dirección de memoria del vector
      ImGui::Text("Difusa (Kd)");
      ImGui::ColorEdit3("##Difusa (Kd)", &_colorDifuso_anadir[0]);
      ImGui::Text("Especular (Ks)");
      ImGui::ColorEdit3("##Especular (Ks)", &_colorEspecular_anadir[0]);
      ImGui::Text("Brillo");
      ImGui::SliderFloat("##Brillo (shininess)", &_brillo_anadir,1.0f,20.0f,"%.1f");

      if (ImGui::Button("Añadir") && !_nombre_material_anadir.empty()) {
          _renderer_listener->wakeUp(TipoVentana::V_Gestion_Materiales, false, &_accion_actual,
                                     _nombre_material_anadir.c_str(), &_colorAmbiental_anadir, &_colorDifuso_anadir,
                                     &_colorEspecular_anadir, &_brillo_anadir);

          //Devolvemos las variables a 0 (así da la impresión de que mi acción ha tenido efecto)
          _nombre_material_anadir = "";

          _colorAmbiental_anadir = {0,0,0};
          _colorDifuso_anadir = {0,0,0};
          _colorEspecular_anadir = {0,0,0};

          _brillo_anadir = 1.0f;
      }

      ... 
```

Esto, provoca una llamada en `Renderer` que permite añadir el material al vector siempre y cuando no se tenga ya el 
mismo nombre (que será clave para identificar y asignar el material):

```c++
     void Renderer::wakeUp(TipoVentana t, bool ventana_pidiendo, ...) {

         if (ventana_pidiendo) {
                ...
         } else {
             switch (t) {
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
                     }
                 }
             }
         }
     }
```


#### Modificar y borrar materiales

La siguiente pestaña tiene unos controles similares a los que nos permiten añadir un material. Sin embargo, tiene
la diferencia de que ahora en lugar de un `TextInput` para el nombre del material, se tiene un `Combo` que nos permite
seleccionar el material por nombre. Además, se ha integrado un botón para poder borrar el material desde aquí si se 
desea.

```c++

          ...

          //Recuperamos los materiales que tenga el Renderer (por puntero para que las actualizaciones
          //se hagan en tiempo real en la ventana)
          std::vector<Material*> materiales;
          std::vector<const char *> nombreMateriales;
          bool estoy_pidiendo_materiales = true;

          _renderer_listener->wakeUp(TipoVentana::V_Gestion_Materiales, true, estoy_pidiendo_materiales, &materiales);


          //Buscamos si existe el nombre que se tenía
          bool nombreSigueExistiendo = false;

          for (Material* material : materiales) {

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

              if (ImGui::Combo("##Material seleccionado", &_indiceMaterialSeleccionado, nombreMateriales.data(),
                           (int) materiales.size())) {

                  //Al hacer click en una de las opciones, su índice hace referencia al nombre de modelo seleccionado
                  _nombreMaterialSeleccionado = materiales[_indiceMaterialSeleccionado]->nombre;
              }

              if (_indiceMaterialSeleccionado != -1 ) {
                  ImGui::Text("Ambiental (Ka)");
                  ImGui::ColorEdit3("##Ambiental (Ka)", &materiales[_indiceMaterialSeleccionado]->ka[0]);  
                  ImGui::Text("Difusa (Kd)");
                  ImGui::ColorEdit3("##Difusa (Kd)", &materiales[_indiceMaterialSeleccionado]->kd[0]);
                  ImGui::Text("Especular (Ks)");
                  ImGui::ColorEdit3("##Especular (Ks)", &materiales[_indiceMaterialSeleccionado]->ks[0]);
                  ImGui::Text("Brillo");
                  ImGui::SliderFloat("##Brillo (shininess)", &materiales[_indiceMaterialSeleccionado]->brillo,1.0f,20.0f,"%.1f");

                  if (ImGui::Button("Borrar material")) {
                      TipoAccionMaterial accion_borrar = TipoAccionMaterial::Borrar_material;
                      _renderer_listener->wakeUp(TipoVentana::V_Gestion_Materiales, false, &accion_borrar,
                                                 materiales[_indiceMaterialSeleccionado]->nombre.c_str());
                  }
              }else{
                  _indiceMaterialSeleccionado = 0;    //La primera iteración, que seleccione al menos el primero
              }

          }else {
              ImGui::Text("     Añade algún material     ");
          }


          ImGui::EndTabItem();

          ...
```

_NOTA: Se puede ver una gestión similar a la que se tenía con los modelos a la hora de modificar el vector de contenido._

Puede observarse que aquí no se ha optado por el patrón observador (de vuelta al `Renderer`) para modificar el material.
Se intentó implementar así, pero los cambios no se ven en tiempo real. Deberían estar tras un botón llamado "modificar
material" o algo por el estilo. Para dar interactividad al selector de color y al efecto que genera sobre el modelo,
se ha aprovechado que los materiales son un puntero. De esta manera, **se modifican en tiempo real** incluso sobre el (o
los) modelos donde se ha aplicado.

Para el borrado, sí se ha optado por el patrón observador (es una acción única). De esta forma, el `Renderer` gestiona
la notificación de esta forma:


```c++
     void Renderer::wakeUp(TipoVentana t, bool ventana_pidiendo, ...) {

         if (ventana_pidiendo) {
                ...
         } else {
             switch (t) {
                 case TipoVentana::V_Gestion_Materiales: {
                     std::va_list args;
                     va_start(args, ventana_pidiendo);

                     PAG::TipoAccionMaterial* tipo_accion = va_arg(args, PAG::TipoAccionMaterial*);

                     switch (*tipo_accion) {
                        case TipoAccionMaterial::Borrar_material: {

                            std::string nombreMaterial(va_arg(args, char*));

                            desasignarMaterialModelos(nombreMaterial);
                            borrar_material_por_nombre(nombreMaterial);

                            break;
                        }
                     }
                 }
             }
         }
     }
```

Lo que hace desasignar, es asegurar de que el material del modelo vuelve a `nullptr`. De esa forma, cuando el Renderer
refresque (esto se presentará después), al no tener un material el modelo, se le aplicará uno por defecto (que es negro).

Posteriormente, ya se puede eliminar de manera efectiva en el vector del `Renderer` (con sus respectivos deletes y gestiones
adjuntas).


#### Asignar materiales a modelos

Aquí hay que tener especial cuidado. Se ha realizado la asignación por nombres de material y de modelo respectivamente.
Para ello, se otorgan 2 `Combos` que permiten elegirlos. El del material es similar a lo que ya teniamos para modificar.
Sin embargo, el de modelos debe gestionarse.

Resulta extremadamente importante pedir también el vector de modelos al `Renderer` (porque podría pasar que en otra
ventana, se elimine el modelo y deje de estar disponible). Por tanto, se obtiene el vector de modelos, se examina
si sigue existiendo los valores que tiene la ventana en el `Combo` y, de no ser así, se apunta a la primera posición
del vector de modelos del `Renderer`. Si no quedara ninguno, se muestra un texto para cargar un modelo.

Por tanto la ventana solo está formada por 2 combos (gestionados como ya se ha presentado en secciones anteriores) y un
botón para asignar material y modelo:


```c++

          ...

          _accion_actual = TipoAccionMaterial::Asignar_material;


          //Duplico fragmento de código para el combo de materiales
          //-------------------------------------------------------

          //Recuperamos los materiales que tenga el Renderer (por puntero para que las actualizaciones
          //se hagan en tiempo real en la ventana)
          std::vector<Material*> materiales;
          std::vector<const char *> nombreMateriales;
          bool estoy_pidiendo_materiales = true;

          _renderer_listener->wakeUp(TipoVentana::V_Gestion_Materiales, true, estoy_pidiendo_materiales, &materiales);

          for (Material* material : materiales) {
              nombreMateriales.push_back(material->nombre.c_str());
          }

          if (!materiales.empty()) {
              ImGui::Text("Material seleccionado:               ");

              if (ImGui::Combo("##Material seleccionado", &_indiceMaterialSeleccionado, nombreMateriales.data(),
                           (int) materiales.size())) {

                  //Al hacer click en una de las opciones, su índice hace referencia al nombre de modelo seleccionado
                  _nombreMaterialSeleccionado = materiales[_indiceMaterialSeleccionado]->nombre;
              }
          }else {
              ImGui::Text("   No existe ningún material   ");
          }

          //Duplico fragmento de código para la lista de modelos
          //-------------------------------------------------------

          std::vector<const char *> nombreModelos;
          estoy_pidiendo_materiales = false;

          _renderer_listener->wakeUp(TipoVentana::V_Gestion_Materiales, true, estoy_pidiendo_materiales, &nombreModelos);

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
          }else {
              ImGui::Text("   No existe ningún modelo   ");
          }

          if (ImGui::Button("Asignar material") && !nombreMateriales.empty() && !nombreModelos.empty()) {
              _renderer_listener->wakeUp(TipoVentana::V_Gestion_Materiales, false, &_accion_actual,
                                         _nombreMaterialSeleccionado.c_str(), _nombreModeloSeleccionado.c_str());
          }


          ImGui::EndTabItem();

          ...
```

Esto, como ya es común, hace que el `Renderer` asigne el material que corresponde al modelo (en forma de puntero). Lo 
hace a partir del nombre del modelo y del material, buscándolos. 

Si la búsqueda no tiene éxito, se lanza un mensaje para ver qué es lo que falla en la asignación:


```c++
     void Renderer::wakeUp(TipoVentana t, bool ventana_pidiendo, ...) {

         if (ventana_pidiendo) {
                ...
         } else {
             switch (t) {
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
         }
     }
```


### Shaders y uso de subrutinas

En primer lugar, antes de asignar el material, cabe recalcar que en esta práctica se tienen **2 modos de visualización** 
de modelos. Con un material o con un color fijo en forma de malla. Para este propósito se ha establecido una ventana que 
elige entre "Malla" o "Alambre" (esta no tiene mator complicación, sencillamente asigna en el `Renderer` con el patrón 
observador `ModoVisualizacion _modoVisualizacion = MODELOS_RELLENOS` en caso de seleccionar "Malla" y `MODELOS_ALAMBRE` 
si se selecciona "Alambre"). Esto influirá en la subrutina elegida (tal y como se explicará con posterioridad).

Una vez explicado esto y teniendo materiales para los modelos asignados, es hora de usarlos. Para ello, se ha de pasar los elementos de
este material a los `uniforms` que pudiera tener el shader. Es por ello que lo que ha evolucionado, ha sido el método
`controlar_uniforms` de `Renderer`. Presentaré el método completo para explicarlo poco a poco:


```c++
    void Renderer::controlar_uniforms(Modelo* modelo_usado) const {

        //---------------------------------------------
        //                   PAG 03
        //---------------------------------------------
        if (modelo_usado->getShaderModelo()->nombre_shader() == "pag03") {
            //No tiene uniforms


        //---------------------------------------------
        //               PAG 05 y PAG 07
        //---------------------------------------------
        } else if (modelo_usado->getShaderModelo()->nombre_shader() == "pag05"
                   || modelo_usado->getShaderModelo()->nombre_shader() == "pag07") {

            //Uniforms del vertex_shader

            // En este caso, extraemos las matrices de modelado, visión y proyección
            glm::mat4 matrizM_modelo = modelo_usado->getMatrizModelado();
            glm::mat4 matrizV_camara = _camara->getMatV();
            glm::mat4 matrizP_camara = _camara->getMatP();

            std::string nombreUniformMVP = "matrizMVP";
            GLint matriz_MVP_asignar = glGetUniformLocation(modelo_usado->getShaderModelo()->id_sp(), nombreUniformMVP.c_str());

            if (matriz_MVP_asignar != -1) {
                // El uniform existe y se ha podido localizar correctamente

                glm::mat4 matrizMVP = matrizP_camara * matrizV_camara * matrizM_modelo;

                glUniformMatrix4fv(matriz_MVP_asignar, 1, GL_FALSE, &matrizMVP[0][0]);
            }


            std::string nombreUniformModelView = "mModelView";
            GLint matriz_ModelView_asignar = glGetUniformLocation(modelo_usado->getShaderModelo()->id_sp(), nombreUniformModelView.c_str());

            if (matriz_ModelView_asignar != -1) {
                // El uniform existe y se ha podido localizar correctamente

                glm::mat4 matrizMV = matrizV_camara * matrizM_modelo;

                glUniformMatrix4fv(matriz_ModelView_asignar, 1, GL_FALSE, &matrizMV[0][0]);
            }


            //---------------------------------------------
            //               PAG 07 (materiales)
            //---------------------------------------------
            if (modelo_usado->getShaderModelo()->nombre_shader() == "pag07") {

                bool hayQueBorrarMaterial = false;
                Material* materialModelo = nullptr;
                std::string nombreSubrutina = "colorMalla";     //Por defecto se escogerá la subrutina de malla

                if (_modoVisualizacion == ModoVisualizacion::MODELOS_RELLENOS) {

                    materialModelo = modelo_usado->obtenerMaterial();
                    nombreSubrutina = "colorMaterial";

                    if (materialModelo == nullptr) {
                        hayQueBorrarMaterial = true;
                        materialModelo = new Material("default", {0,0,0}, {0,0,0}, {0,0,0}, 1);
                    }

                    GLint Ka_asignar = glGetUniformLocation(modelo_usado->getShaderModelo()->id_sp(), "Ka");
                    GLint Kd_asignar = glGetUniformLocation(modelo_usado->getShaderModelo()->id_sp(), "Kd");
                    GLint Ks_asignar = glGetUniformLocation(modelo_usado->getShaderModelo()->id_sp(), "Ks");
                    GLint brillo_asignar = glGetUniformLocation(modelo_usado->getShaderModelo()->id_sp(), "brillo");

                    if (Ka_asignar != -1 ) {
                        glUniform3fv(Ka_asignar, 1, &materialModelo->ka[0]);
                    }

                    if (Kd_asignar != -1 ) {
                        glUniform3fv(Kd_asignar, 1, &materialModelo->kd[0]);
                    }

                    if (Ks_asignar != -1) {
                        glUniform3fv(Ks_asignar, 1, &materialModelo->ks[0]);
                    }

                    if (brillo_asignar != -1) {
                        glUniform1f(brillo_asignar, materialModelo->brillo);
                    }
                }


                //Uniforms del vertex shader (subrutinas) --> Voy a hacer el proceso completo (aunque no haga falta) para
                //tener el modelo mental

                //Este es el hueco que ocupa la subrutina en el vector que usará glUniformSubroutinesuiv
                GLint subrutinaMalla_O_Difuso  = glGetSubroutineUniformLocation ( modelo_usado->getShaderModelo()->id_sp(), GL_FRAGMENT_SHADER, "colorMallaODifuso" );

                //Este es el índice de la función elegida para la subrutina (que se pondrá en el hueco del vector de antes)
                GLuint id_Malla_O_Difuso = glGetSubroutineIndex ( modelo_usado->getShaderModelo()->id_sp(), GL_FRAGMENT_SHADER, nombreSubrutina.c_str());

                //Ponemos en el hueco de la subrutina el índice de la función que se va a usar
                GLuint indices[1];
                indices[subrutinaMalla_O_Difuso]  = id_Malla_O_Difuso;
                glUniformSubroutinesuiv ( GL_FRAGMENT_SHADER, 1, indices );

                if (hayQueBorrarMaterial) {
                    delete materialModelo;
                    materialModelo = nullptr;
                }
            }

        } else {
            //Shader desconocido: no se envían uniforms
        }
    }
```

Se ha hecho que si se tiene el shader de la práctica 5 o 7, se tomen las matrices de modelado, visión y (adicionalmente
en otro atributo) proyección. Luego, la gestión de materiales compete al shader de la práctica 7 (esta).

Se puede observar después la asignación de `uniforms` al shader. Si no existe material en el modelo, se crea un material
por defecto (que luego se borra al final del proceso, ya que es memoria dinámica).

Con posterioridad, se puede observar el uso de subrutinas. Para poner esto en contexto, se presentará el _Fragment Shader_
de esta práctica, que permitirá entender todo mucho mejor.

```glsl
  #version 410
  
  /* Entradas (aún no se usan para iluminación, pues no se tiene) */
  in salidaVS
  {
   vec3 posicionV;
   vec3 normalV;
  } entrada;
  
  /* Uniforms de material */
  uniform vec3 Ka;
  uniform vec3 Kd;
  uniform vec3 Ks;
  uniform float brillo;
  
  /* Salidas */
  out vec4 colorFragmento;
  
  /* SUBRUTINAS */
  subroutine vec4 fCalcularColor();
  
  subroutine uniform fCalcularColor colorMallaODifuso;
  
  /* Subrutina para asignar color de malla */
  /* Por defecto quiero que sea azul */
  subroutine ( fCalcularColor )
  vec4 colorMalla ()
  {
      return vec4 (0, 0, 1, 1);
  }
  
  
  /* Subrutina para asignar color de material (difuso) */
  subroutine ( fCalcularColor )
  vec4 colorMaterial ()
  {
      return vec4 (Kd, 1.0);
  }
  
  
  void main ()
  {
      colorFragmento = colorMallaODifuso();
  }
```

Básicamente, para asignar la subrutina en C++, se ha de crear un vector que diga para el hueco que ocupa una subrutina,
qué indice de función se va a usar. Esto es, si se tiene 2 subrutinas con varias funciones cada una, el primer hueco 
podría estar ocupado por la 2ª y el primero por la 1ª subrutina. Luego, en ese hueco se indica el índice de 
función a usar. Como esto varía, no puede ponerse a mano.

Por ello, viendo la implementación presentada anteriormente, se entiende más este proceso cuando se tenga más de una
subrutina (ahora solo se tiene una con 2 funciones). Dejo aquí el fragmento de código referido de la sección anterior:

```c++
      //Uniforms del vertex shader (subrutinas) --> Voy a hacer el proceso completo (aunque no haga falta) para
      //tener el modelo mental

      //Este es el hueco que ocupa la subrutina en el vector que usará glUniformSubroutinesuiv
      GLint subrutinaMalla_O_Difuso  = glGetSubroutineUniformLocation ( modelo_usado->getShaderModelo()->id_sp(), GL_FRAGMENT_SHADER, "colorMallaODifuso" );

      //Este es el índice de la función elegida para la subrutina (que se pondrá en el hueco del vector de antes)
      GLuint id_Malla_O_Difuso = glGetSubroutineIndex ( modelo_usado->getShaderModelo()->id_sp(), GL_FRAGMENT_SHADER, nombreSubrutina.c_str());

      //Ponemos en el hueco de la subrutina el índice de la función que se va a usar
      GLuint indices[1];
      indices[subrutinaMalla_O_Difuso]  = id_Malla_O_Difuso;
      glUniformSubroutinesuiv ( GL_FRAGMENT_SHADER, 1, indices );
```

Con esto, ya podemos ver el modelo de un color fijo si está seleccionado el modo alambre o del color difuso de un material si
está seleccionado el modo "malla".

Por último, para que el modo "alambre" pinte líneas (y no el modelo como un sólido), se ha de usar el siguiente código
en el método `refrescar()` de `Renderer` (que a fin de cuentas es el que engloba el método visto anteriormente para
controlar los uniforms):

```c++
    void Renderer::refrescar() {
        glClearColor(_colorFondo[0], _colorFondo[1], _colorFondo[2], _colorFondo[3]);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); //Limpia el buffer actual

        if (_modoVisualizacion == ModoVisualizacion::MODELOS_RELLENOS) {
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        }else if (_modoVisualizacion == ModoVisualizacion::MODELOS_ALAMBRE) {
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        }


        if (!_modelos.empty()) {
            for (Modelo *modelo: _modelos) {
                glUseProgram(modelo->getShaderModelo()->id_sp());
                controlar_uniforms(modelo);

                modelo->Dibujar();
            }
        }
    }
```

Se puede observar `glPolygonMode(GL_FRONT_AND_BACK, GL_FILL)` para el modo relleno y `glPolygonMode(GL_FRONT_AND_BACK, GL_LINE)`
para el modo alambre.

### Diagrama de clases UML

```mermaid
classDiagram
    namespace PAG {

        class Renderer {
            Implementa llamadas de OpenGL
        }

        class GUI { 
            Usa la biblioteca ImGui
        }

        class Ventanas {
            <<abstracta>>
        }

        class VentanasAnteriores {
            Ventanas de anteriores diagramas
        }

        class VentanaVisualizModelos {
  
        }

        class VentanaGestionMateriales {
          
        }

        class Listener {
            +virtual void wakeUp ( TipoVentana t, bool ventana_pidiendo ... ) = 0;
        }
        
        class ShaderProgram{
            Gestiona la carga de Shaders
        }

        class Camara{
            Gestiona la matriz de visión y proyección
        }
        
        class Modelo{
          Material* _material = nullptr;

          void asignarMaterial(Material* material);
          void eliminarMaterial();
          Material* obtenerMaterial() const;
        }

        class Material{

          std::string nombre;
          
          glm::vec3 ka;
          glm::vec3 kd;
          glm::vec3 ks;
          
          GLfloat brillo;
          
          Material(string& nombre, glm::vec3 &ka, const glm::vec3 &kd, const glm::vec3 &ks, GLfloat brillo));

          ~Material() = default;

        }
    }

    class main {
        Módulo main.cpp que lleva GLFW
    }

    Ventanas --> "0..1" Listener : almacena

    Ventanas <|-- VentanasAnteriores
    Ventanas <|-- VentanaVisualizModelos
    Ventanas <|-- VentanaGestionMateriales

    GUI "1" --> "0..*" Ventanas : dibuja

    main --> Renderer : usa getInstancia()
    main --> GUI : usa getInstancia()
    Renderer --|> Listener : implementa wakeUp()
    Modelo --> ShaderProgram
    Renderer --> Camara
    Renderer "1" --> "0..*" Modelo
    Modelo --> Material
    
```

_NOTA: Se ha simplificado mucho el diagrama para entender solo los cambios implementados. Las ventanas de anteriores diagramas
se han introducido en una clase ficticia llamada `VentanasAnteriores`. Además, en la clase `Modelo` se han presentado solo
los métodos y el atributo que se ha añadido respecto a lo que ya se tenía._


## Práctica 8

### Patrón estrategia para las luces

Para la implementación de los diferentes tipos de luces se ha optado por un **patrón estrategia**, donde una clase base con
todos los atributos puede usar dichos atirbutos de la manera en la que defina la estrategia. Es decir, dependiendo
si es una luz ambiental, puntual, direccional o si es un foco de luz.

De esta forma, veamos cómo se ha implementado la clase base para ir desgranando todos los elementos que posee:

```c++
    class Luz {
    private:
        std::vector<AplicadorLuz*> _aplicadores;

    public:
        std::string _nombre;
        TipoLuz _tipoLuz;
        PropiedadesLuz _propiedades;
        bool _encendida;

    public:
        Luz(const std::string &nombre, PropiedadesLuz p_iniciales, TipoLuz t_luz);
        ~Luz();

        void aplicarLuz(ShaderProgram *sp, glm::mat4 matrizV) const;
        void encendida_apagada();
    };
```

En primer lugar, analicemos los atributos públicos básicos. El **nombre** no es más que el identificador único de la luz
(que permitirá su posterior gestión en la interfaz) al igual que ocurre con el modelo y los materiales.

El **tipo de luz** no es más que un enumerado (cuyo orden importa) para los diferentes tipos de luz (o estrategias). Su
implementación es esta:

```c++
    enum TipoLuz {
        Luz_Ambiental,
        Luz_Puntual,
        Luz_Direccional,
        Foco_de_Luz,
    };
    constexpr int NUM_TIPOS_LUZ = 4;    //Para gestión de vector de estrategias
```

Las **propiedades de luz** no es más que un `struct` con todos los atributos relativos a las luces (independientemente
de su tipo). Si hay una estrategia que no utiliza ciertos parámetros, simplemente no se tienen en cuenta. Su implementación
es la siguiente:

```c++
    struct PropiedadesLuz {
        glm::vec3 Ia = glm::vec3(0.0f);
        glm::vec3 Id = glm::vec3(0.0f);
        glm::vec3 Is = glm::vec3(0.0f);
        glm::vec3 p = glm::vec3(0.0f);
        glm::vec3 d = glm::vec3(0.0f, 0.0f, 0.0f);
        float gamma = 0.0f;     //ESTO VA EN GRADOS
        float s = 0.0f;
    };
```

Por último, se tiene un parámetro para establecer si la luz está **encendida** o no. En caso de no estarlo, se establecen
sus intensidades a 0 (sin borrar los datos para no perderlos si se vuele a encender).

Siguiendo, se tiene un vector llamado `_aplicadores` que será el que tenga las diferentes estrategias de aplicación de
luz. Estas estrategias se analizarán con detalle en la siguiente sección. Ahora mismo solo hay que tener en mente que
todas ellas tienen un método `->aplicar()` que les permite aplicar los parámetros de la luz según la estrategia que 
definen.

De esta forma, sigo con los métodos de esta clase base. Comenzando por el **constructor**, es importante añadir todas las
estrategias (EN EL ORDEN QUE SE PUSO EN EL ENUMERADO ANTERIOR).

```c++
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
```

_NOTA: es importante que en el destructor se elimine efectivamente esta estructura._

El método de **aplicación de la luz** es idéntico idependientemente de la luz que sea (es la ventaja del patrón estrategia).
Así, se distingue si la luz está encendida o apagada (para considerar la intensidad de la luz o no).

A este método se le pasa por entrada el ShaderProgram (para elegir subrutina dependiendo de la estrategia usada --> esto se
verá en la siguiente sección) y la matriz de visión de la cámara. Esto último es esencial ya que todas los cálculos lumínicos
(relativos a posición de la luz o dirección de la misma) han de ser realizados teniendo en cuenta la cámara.

_Observación: el efecto de no multiplicar por la matriz de visión provocaba (p.e en la luz direccional) que si se ponía
dirección (1, 0, 0), la cámara "llevase consigo" la luz direccional e iluminase a los modelos por la izquierda conforme
la cámara se movía._

La implementación genérica y única del método `aplciarLuz()` es la siguiente:

```c++
    void PAG::Luz::aplicarLuz(ShaderProgram* sp, glm::mat4 matrizV) const {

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

        _aplicadores[indice_tipo_luz]->aplicarLuz(propiedades_a_aplicar, *sp, matrizV);
    }
```

_NOTA: es importante reseñar que el `static_cast` extrae el índice del enumerado al que pertenece el tipo. Como se ha
puesto el mismo orden en el vector, se puede "elegir" la estrategia que se usa._

Por último, el método `encendida_apagada()` es un mero "interruptor" que alterna la variable booleana `_encendida`:

```c++
    void PAG::Luz::encendida_apagada() {
        _encendida = !_encendida;
    }
```



### Gestión de subrutinas en shader por cada estrategia

Para aplicar cada uno de los tipos de luces en la escena se ha optado (como se ha mencionado anteriormente) por el
patrón estrategia. Aquí se verá la manera en la que cada una de las estrategias escoge la subrutina que le corresponde
y asigna los "uniforms" del shader. Para ello, primero se hace necesario tomar en cuenta el shader usado (`pag08`):

**Vertex shader**

En este shader se transfieren las normales y las posiciones de cada uno de los vértices en el espacio de visión (sin
proyectar aún estos elementos) ya que es ahí donde se hacen los cálculos lumínicos (pues aún "no he alterado los
ángulos" que conforman las posiciones o las normales).

De esta forma, las posiciones reales (de OpenGL) sí se pasan proyectadas pero añadimos 2 salidas adicionales con los datos
sin proyectar:

```glsl
#version 410

/* Entradas */
layout (location = 0) in vec3 vPosicion;
layout (location = 1) in vec3 vNormal;

/* Uniforms */
/* Matriz de modelado trasformación y visión */
uniform mat4 matrizMVP;
uniform mat4 mModelView;

/* Salidas */
/* Normal y posición de cada vértice */

out salidaVS
{
 vec3 posicionV;
 vec3 normalV;
} salida;

void main ()
{
    salida.normalV = vec3(mModelView * vec4(vNormal, 0.0));
    salida.posicionV = vec3(mModelView * vec4(vPosicion, 1.0));
    gl_Position = matrizMVP * vec4 ( vPosicion, 1 );
}
```

**Fragment shader**

Aquí es donde está el grueso de la iluminación. Es bastante parecido al que se vió en la anterior práctica (salvo
por las subrutinas y "uniforms" de iluminación). Se ha seguido una implementación realmente similar a la dada en clase:

```glsl
#version 410
const float M_PI = 3.14159265358979;

/* Entradas */
in salidaVS
{
 vec3 posicionV;
 vec3 normalV;
} entrada;

/* Uniforms de material */
uniform vec3 Ka;
uniform vec3 Kd;
uniform vec3 Ks;
uniform float brillo;

/* Uniforms de luces */
uniform vec3 Ia;
uniform vec3 Id;
uniform vec3 Is;
uniform vec3 lightPosition;
uniform vec3 lightDirection;
uniform float spotAngle;


/* Salidas */
out vec4 colorFragmento;

/* SUBRUTINAS DE ILUMINACIÓN*/
subroutine vec3 fCalcularColor();

subroutine uniform fCalcularColor colorMallaOLuz;

/* Subrutina para asignar color de malla (negro por defecto)*/
subroutine ( fCalcularColor )
vec3 colorFijo ()
{
    return vec3 (0, 0, 0);
}


/* Subrutina para asignar color ambiental al modelo*/
subroutine ( fCalcularColor )
vec3 luzAmbiental() {
    vec3 ambient = (Ia * Ka);
    return ambient;
}


/* Subrutina para una luz puntual*/
subroutine ( fCalcularColor )
vec3 luzPuntual() {
    vec3 n = normalize( entrada.normalV );

    vec3 l = normalize( lightPosition-entrada.posicionV );
    vec3 v = normalize( -entrada.posicionV );
    vec3 r = reflect( -l, n );

    vec3 diffuse =(Id * Kd * max( dot(l,n), 0.0));
    vec3 specular;

    specular = (Is * Ks * pow( max( dot(r,v), 0.0), brillo));
    return diffuse + specular;
}

/* Subrutina para una luz direccional*/
subroutine ( fCalcularColor )
vec3 luzDireccional() {
    vec3 n = normalize( entrada.normalV );

    vec3 l = -lightDirection;
    vec3 v = normalize( -entrada.posicionV );
    vec3 r = reflect( -l, n );

    vec3 diffuse =(Id * Kd * max( dot(l,n), 0.0));
    vec3 specular;

    specular = (Is * Ks * pow( max( dot(r,v), 0.0), brillo));
    return diffuse + specular;
}

/* Subrutina para un foco de luz*/
subroutine ( fCalcularColor )
vec3 focoLuz() {
    vec3 l = normalize( lightPosition-entrada.posicionV );
    vec3 d = lightDirection;
    float cosGamma = cos(spotAngle * M_PI / 180.0);
    float spotFactor = pow(max( dot(-l,d), 0.0), sf);

    if (dot(-l, d) < cosGamma) { spotFactor = 0.0; }
    vec3 n = normalize( entrada.normalV );
    vec3 v = normalize( -entrada.posicionV );
    vec3 r = reflect( -l, n );

    vec3 diffuse =(Id * Kd * max( dot(l,n), 0.0));
    vec3 specular = (Is * Ks * pow( max( dot(r,v), 0.0), brillo));
    return spotFactor * (diffuse + specular);
}


void main ()
{
    colorFragmento = vec4(colorMallaOLuz(), 1.0);
}
```

Como se puede observar, se tienen 5 subrutinas. Una para el caso de la malla (o de no tener luces) y el resto para aplicar
la estrategia de luz que se considere. La explicación de estos métodos se ha visto en teoría.

Hay un pequeño detalle y es la normalización de la dirección --> ¿Por qué no se hace? Se normaliza desde fuera. El dato
(cuando se pasa por "uniform") ya viene normalizado. De esta forma, en lugar de estar por cada fragmento normalizando,
se hace una sola vez al aplicar la estrategia del tipo de luz correspondiente (en este caso sería la direccional y 
el foco de luz).

Teniendo estos shaders en mente, veamos cómo se han implementado las distintas estrategias. Se ha optado (como se aprecia
en la clase base de `Luz` vista en la sección anterior) se tiene una clase genérica y abstracta llamada `AplicadorLuz`.
Su implementación no es difícil de imaginar. Luce así:

```c++
    class AplicadorLuz {
    public:
        AplicadorLuz () = default;
        virtual ~AplicadorLuz() = default;
        virtual void aplicarLuz(const PropiedadesLuz& p,ShaderProgram& sp, glm::mat4 matrizV) = 0;
    };
```

De esta manera, cada estrategia sobre-escribe el método `aplicarLuz()`:

```c++
    class LuzAmbiental_Aplicador : public AplicadorLuz {
    public:
        void aplicarLuz(const PropiedadesLuz& p,ShaderProgram& sp, glm::mat4 matrizV) override;
    };

    class LuzPuntual_Aplicador : public AplicadorLuz {
    public:
        void aplicarLuz(const PropiedadesLuz& p,ShaderProgram& sp, glm::mat4 matrizV) override;
    };

    class LuzDireccional_Aplicador : public AplicadorLuz {
    public:
        void aplicarLuz(const PropiedadesLuz& p,ShaderProgram& sp, glm::mat4 matrizV) override;
    };

    class Foco_de_Luz_Aplicador : public AplicadorLuz {
    public:
        void aplicarLuz(const PropiedadesLuz& p,ShaderProgram& sp, glm::mat4 matrizV) override;
    };
```

De esta forma veamos cómo se han conformado estas sobre-escrituras. Antes de nada, como `PropiedadesLuz` es un `struct`
genérico (que usa la clase base `Luz`), parece razonable que todas las estrategias tengan un método común para asignar
los uniforms al shader (ya que todas llevan consigo todos los datos). Así, cada estrategia llamará primero a este método:

```c++
    void asignarPropiedadesAShader(const PropiedadesLuz &p, ShaderProgram &sp, glm::mat4 matrizV) {

        GLint Ia_asignar = glGetUniformLocation(sp.id_sp(), "Ia");
        GLint Id_asignar = glGetUniformLocation(sp.id_sp(), "Id");
        GLint Is_asignar = glGetUniformLocation(sp.id_sp(), "Is");
        GLint lightPosition_asignar = glGetUniformLocation(sp.id_sp(), "lightPosition");
        GLint lightDirection_asignar = glGetUniformLocation(sp.id_sp(), "lightDirection");
        GLint spotAngle_asignar = glGetUniformLocation(sp.id_sp(), "spotAngle");
        GLint spotFactor_pow_asignar = glGetUniformLocation(sp.id_sp(), "sf");        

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

        if (spotAngle_asignar != -1)
            glUniform1f(spotAngle_asignar, p.gamma);
        
        if (spotFactor_pow_asignar != -1)
            glUniform1f(spotFactor_pow_asignar, p.s);
    }
```

_NOTA: Aquí se pueden observar las normalizaciones y la multiplicación por la matriz de visión que se mencionaba
anteriormente._

De esta forma, además de llamar a este método, cada estrategia ha de elegir (por nombre) la subrutina del tipo de luz
que le corresponde. La elección de subrutinas ya se presentó en la práctica anterior (y aquí se ha reusado). Pondré
como ejemplo la estrategia que posee la luz ambiental para entender las del resto:


```c++
    void LuzAmbiental_Aplicador::aplicarLuz(const PropiedadesLuz &p, ShaderProgram &sp, glm::mat4 matrizV) {
        std::string nombreSubrutina = "luzAmbiental";
        asignarPropiedadesAShader(p, sp, matrizV);

        //---------------------------------------------
        //   PAG 08 (subrutinas de luz)
        //---------------------------------------------
        if (sp.nombre_shader() == "pag08") {
            GLint subrutinaLuz  = glGetSubroutineUniformLocation ( sp.id_sp(), GL_FRAGMENT_SHADER, "colorMallaOLuz" );
            GLuint id_subrutinaAmbiental = glGetSubroutineIndex ( sp.id_sp(), GL_FRAGMENT_SHADER, nombreSubrutina.c_str());

            //Ponemos en el hueco de la subrutina el índice de la función que se va a usar
            GLuint indices[1];
            indices[subrutinaLuz]  = id_subrutinaAmbiental;
            glUniformSubroutinesuiv ( GL_FRAGMENT_SHADER, 1, indices );
        }
    }
```

De esta forma, lo único que hay que hacer en el resto de estrategias es cambiar el nombre de la subrutina:

```c++
std::string nombreSubrutina = "luzPuntual";                 //Luz puntual
std::string nombreSubrutina = "luzDireccional";             //Luz direccional
std::string nombreSubrutina = "focoLuz";                    //Foco de luz
```

Ya se han visto así cómo se utilizan 4 de las 5 subrutinas del fragment shader. La última es la del color constante:
`colorFijo()` que se asigna en caso de visualizar el modelo como una malla o CUANDO NO SE TIENEN LUCES.
Esto último será especialmente importante (porque siempre sucede al momento inicial). 

Esto lo gestiona `Renderer` con el método `controlar_uniforms_modelo()`. La parte del vertex shader (para asignar uniforms
de matrices de modelado, visión y proyección) la comparte con las prácticas 5 y 7. De esta manera, dejaré solo la parte
de dicho método correspondiente a esta práctica:


```c++
   void Renderer::controlar_uniforms_modelo(Modelo* modelo_usado) const {

        ...
       
        //---------------------------------------------
        //           PAG 05, PAG 07 y PAG 08
        //---------------------------------------------
        } else if (modelo_usado->getShaderModelo()->nombre_shader() == "pag05"
                   || modelo_usado->getShaderModelo()->nombre_shader() == "pag07"
                   || modelo_usado->getShaderModelo()->nombre_shader() == "pag08") {
            //Uniforms del vertex_shader

            ... //Gestión de las matrices de modelado, visión y proyección

            ... //Gestión de práctica 7 por separado

            //---------------------------------------------
            //                  PAG 08
            //---------------------------------------------
            if (modelo_usado->getShaderModelo()->nombre_shader() == "pag08") {

                //---------------------------------------------
                //    PAG 08 (gestión de subrutina de color fijo) --> Si no hay luces o está la malla seleccionada
                //---------------------------------------------
                std::string nombreSubrutina = "colorFijo";

                if (_modoVisualizacion == ModoVisualizacion::MODELOS_ALAMBRE
                    || (_luces.empty() && _modoVisualizacion == ModoVisualizacion::MODELOS_RELLENOS)) {

                    GLint subrutinaMalla_O_Luz  = glGetSubroutineUniformLocation ( modelo_usado->getShaderModelo()->id_sp(), GL_FRAGMENT_SHADER, "colorMallaOLuz" );
                    GLuint id_Malla_O_Luz = glGetSubroutineIndex ( modelo_usado->getShaderModelo()->id_sp(), GL_FRAGMENT_SHADER, nombreSubrutina.c_str());

                    //Ponemos en el hueco de la subrutina el índice de la función que se va a usar
                    GLuint indices[1];
                    indices[subrutinaMalla_O_Luz]  = id_Malla_O_Luz;
                    glUniformSubroutinesuiv ( GL_FRAGMENT_SHADER, 1, indices );

                    }

                //---------------------------------------------
                //    PAG 08 (gestión de material)    --> Las luces se encargarán de las subrutinas en este caso
                //---------------------------------------------
                else {
                    bool hayQueBorrarMaterial = false;
                    Material* materialModelo = nullptr;

                    materialModelo = modelo_usado->obtenerMaterial();

                    if (materialModelo == nullptr) {
                        hayQueBorrarMaterial = true;
                        materialModelo = new Material("default", {0,0,0}, {0,0,0}, {0,0,0}, 1);
                    }

                    GLint Ka_asignar = glGetUniformLocation(modelo_usado->getShaderModelo()->id_sp(), "Ka");
                    GLint Kd_asignar = glGetUniformLocation(modelo_usado->getShaderModelo()->id_sp(), "Kd");
                    GLint Ks_asignar = glGetUniformLocation(modelo_usado->getShaderModelo()->id_sp(), "Ks");
                    GLint brillo_asignar = glGetUniformLocation(modelo_usado->getShaderModelo()->id_sp(), "brillo");

                    if (Ka_asignar != -1 ) glUniform3fv(Ka_asignar, 1, &materialModelo->ka[0]);
                    if (Kd_asignar != -1 ) glUniform3fv(Kd_asignar, 1, &materialModelo->kd[0]);
                    if (Ks_asignar != -1 ) glUniform3fv(Ks_asignar, 1, &materialModelo->ks[0]);

                    if (brillo_asignar != -1) glUniform1f(brillo_asignar, materialModelo->brillo);

                    if (hayQueBorrarMaterial) {
                        delete materialModelo;
                        materialModelo = nullptr;
                    }
                }
            }

            ...
        }
    }
```

### Funciones de mezcla (blending)

Para mostrar (de forma agregativa) todas las luces en la escena, debemos controlar cómo se dibuja esta. Esta gestión
se hace en la clase `Renderer`. En primer lugar, el método `inicializarOpenGL()` hace que OpenGL active el modo
mezcla, se active el Z-buffer y use la función menor-igual para la profundidad:

```c++
    void Renderer::inicializarOpenGL() {
        glClearColor(_colorFondo[0], _colorFondo[1], _colorFondo[2], _colorFondo[3]);
        glEnable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);
        glEnable(GL_MULTISAMPLE);
    }
```

_NOTA: Esto el main lo invoca una sola vez._

Después, la función `refrescar()` cambia bastante para lograr que se mezclen las distintas luces. En primer lugar,
si no hay luces (es decir, `Renderer` tiene el vector de luces vacío), se dibuja una vez el modelo por cada modelo
que se tenga (como hasta ahora).

Sin embargo, en caso de tener algún modelo, se debe aplicar el efecto de todas las luces sobre este. Por tanto, se trata
de una anidación de bucles. Otro detalle a tener en cuenta es que el blending no será igual para la "primera pintada" que 
para las siguientes del modelo.

Para explicar esto último, hay que entender el efecto que provoca (en términos de profundidad) las 2 sentencias que 
tendremos para hacer _blending_.

```c++
glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
```

Esta sentencia es lo mismo que la siguiente fórmula:

$$$
resultado = fragmento_actual × α + fragmento_en_framebuffer × (1 − α)
$$$

Aquí lo que se hace es que si el fragmento pasó el test de profundidad (definido en el anterior método `inicializarOpenGL`),
debe dibujarse con un _alpha_ determinado sobre lo que ya hay. Si $α=1$ (como normalmente ocurrirá con el color del objeto
RGBA), se pone este elemento por delante del fragmento del framebuffer.

Sin embargo, esto con las luces no funciona. Si quiero sumar varias luces, necesito repintar. Si repinto, la anterior
fórmula borra la anterior "pintada". Esto lo muestro aquí:

```plaintext
resultado1 = fragmentoActual × α + fragmentoFramebuffer × (1 − α)   
resultado2 = fragmentoActual × α + fragmentoFramebuffer × (1 − α)   --> Si alpha = 1 (que lo será) resultado1 se borra
```

Por tanto, para añadir al _framebuffer_ (y no reemplazar), el _blending_ exige que a partir de la segunda luz se use 
la siguiente sentencia:

```c++
glBlendFunc(GL_SRC_ALPHA, GL_ONE);
```

Esta tiene como fórmula: 

$$$
resultado = fragmentoActual × α + fragmentoFramebuffer × α
$$$

De esa manera se tiene adición de cada una de las luces. Ojo, esto solo debe hacerse a partir de la 2ª luz de un modelo
concreto. Al comenzar con otro modelo, se repite el proceso. Todo esto queda reflejado en la siguiente re-implementación
del método refrescar:

```c++
    void Renderer::refrescar() {
        glClearColor(_colorFondo[0], _colorFondo[1], _colorFondo[2], _colorFondo[3]);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); //Limpia el buffer actual

        if (_modoVisualizacion == ModoVisualizacion::MODELOS_RELLENOS) {
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        }else if (_modoVisualizacion == ModoVisualizacion::MODELOS_ALAMBRE) {
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        }


        if (!_modelos.empty()) {
            for (Modelo *modelo: _modelos) {
                glUseProgram(modelo->getShaderModelo()->id_sp());
                controlar_uniforms_modelo(modelo);

                bool primera = true;
                for (Luz *luz : _luces) {

                    if (primera) {
                        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                        primera = false;
                    }else {
                        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
                    }

                    if (_modoVisualizacion == ModoVisualizacion::MODELOS_RELLENOS &&
                        modelo->getShaderModelo()->nombre_shader() == "pag08") {

                        luz->aplicarLuz(modelo->getShaderModelo(), _camara->getMatV());
                    }
                    modelo->Dibujar();
                }

                if (_luces.empty()) {
                    modelo->Dibujar();
                }

            }
        }
    }
```


### Interfaz de usuario

A la hora de implementar la interfaz, se tiene un mecanismo realmente similar a la lo que se tenía con la gestión de 
materiales. Es decir, la interfaz permite:

- Crear luces (de distinto tipo).
- Modificar las luces creadas.
  - Modificar sus propiedades.
  - Borrar las luces.
  - Encender o apagar las luces.


Estas funciones (al igual que con los materiales), se gestionan mediante **pestañas**. Antes de ver las distintas
pestañas, se presentará la clase que implementa la ventana:

```c++
    class VentanaLuces : public Ventanas{

        TipoAccionLuz _accion_actual = TipoAccionLuz::Anadir_luz;

        //Atributos de la luz nueva
        std::string _nombre_luz_anadir;
        TipoLuz _tipo_luz_nueva = TipoLuz::Luz_Ambiental;
        int _indiceTipoLuzSeleccionada = -1;
        PropiedadesLuz _propiedades_luz_nueva;

        //Atributos de luz modificada
        std::string _nombreLuzSeleccionada;
        int _indiceLuzSeleccionada = -1;   //Indice equivalente al vector de modelos de Renderer.cpp
        TipoLuz _tipo_luz_modificada;

    public:
        VentanaLuces(float x, float y, bool minimizada);
        void dibujar() override;
    };
```

Se puede observar que se tienen una serie de acciones relativas a la ventana de luces. Estas acciones (u operaciones) son:

```c++
    enum TipoAccionLuz {
        Anadir_luz,
        Encender_apagar,
        Borrar_luz,
    };
```

Comenzando por la de creación de luces, se optó por presentar todas las propiedades en una única ventana (de forma
unificada). Aunque una luz puntual no use propiedades como la dirección de luz o el _gamma_ (más propias de un foco),
se presentan por la interfaz para facilitar (posteriormente) un posible cambio en el tipo de luz.

De esta forma, la pestaña de creación luce así en el código:


```c++
    void VentanaLuces::dibujar() {
        
        ...

        if (ImGui::Begin("Gestion de luces", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            if (ImGui::BeginTabBar("Mis_Pestanas_luces"))
            {

                //--------------------
                // Pestaña para añadir
                //--------------------
                if (ImGui::BeginTabItem("Añadir"))
                {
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

                        //La dirección (d) se avisa si es 0 en caso de ser una luz direccional o un foco (igualmente se acaba asignando)
                        if ((abs(_propiedades_luz_nueva.d[0]) <= 0.00001 && abs(_propiedades_luz_nueva.d[1]) <= 0.00001 &&
                            abs(_propiedades_luz_nueva.d[2]) <= 0.00001) && (_tipo_luz_nueva == TipoLuz::Foco_de_Luz
                                || _tipo_luz_nueva == TipoLuz::Luz_Direccional)) {
                            std::cout << "PRECAUCIÓN, la luz " << _nombre_luz_anadir << " es direccional o es un foco"
                                                                                        "de luz y no tiene dirección"
                            << std::endl;
                        }

                        _renderer_listener->wakeUp(TipoVentana::V_Gestion_Luces, false, &_accion_actual,
                                                   &_tipo_luz_nueva, _nombre_luz_anadir.c_str(), &_propiedades_luz_nueva);

                        //Devolvemos las variables a 0
                        _nombre_luz_anadir = "";

                        _propiedades_luz_nueva.Ia = {0,0,0};
                        _propiedades_luz_nueva.Id = {0,0,0};
                        _propiedades_luz_nueva.Is = {0,0,0};

                        _propiedades_luz_nueva.p = {0,0,0};
                        _propiedades_luz_nueva.d = {0,0,0};

                        _propiedades_luz_nueva.gamma = 0.0f;

                    }

                    ImGui::EndTabItem();
                }
                
                ...
                
                ImGui::EndTabBar();
            }
        }
        ImGui::End();
    }
}
```

De esta forma, se avisa a `Renderer` de que hay una nueva luz que añadir (patrón observador), aprovechando la estructura
que tenemos de `PropiedadesLuz`. El `Renderer` añade la luz a su vector de luces siempre y cuando el nombre de la luz
no coincida con los ya existentes. Esto se hace así para luego identificar la luz a modificar. Así, el `Renderer`, como
ya es costumbre, implementa de la siguiente manera la agregación de la luz en su método `wakeUp()`:


```c++
    void Renderer::wakeUp(TipoVentana t, bool ventana_pidiendo, ...) {

         if (ventana_pidiendo) {
                ...
         } else {
             switch (t) {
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
                            }else {
                                std::cout << "--------------------\n" << "EXCEPCIÓN: " <<
                                        "Ya hay una luz con el nombre: " << nombreLuz <<
                                        "\n--------------------\n" << std::endl;
                            }
                            break;
                        }
                        ...
                    }
                }
                default: ;
            }
        }
    }

```


Continuando, para modificar las luces se tiene un mecanismo idéntico al que se tenia con los materiales. Primero se
pide al `Renderer` todas las propiedades de las luces que contiene para presentarlas y poder modificarlas. Como lo
que nos da el `Renderer` es un puntero por cada luz, se pueden modificar las propiedades en tiempo real (útil para
observar los efectos que tienen las luces en la escena en tiempo real).

De nuevo, esta será la implementación desde el punto de vista de la ventana:

```c++
    void VentanaLuces::dibujar() {
        
        ...

        if (ImGui::Begin("Gestion de luces", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            if (ImGui::BeginTabBar("Mis_Pestanas_luces"))
            {
                ...
                
                //-------------------------------
                //Pestaña para modificar o borrar
                //-------------------------------
                if (ImGui::BeginTabItem("Modificar"))
                {

                    //Recuperamos las luces que tenga el Renderer (por puntero para que las actualizaciones
                    //se hagan en tiempo real en la ventana)
                    std::vector<Luz*> luces;
                    std::vector<const char *> nombreLuces;

                    _renderer_listener->wakeUp(TipoVentana::V_Gestion_Luces, true, &luces);

                    //Implementación similar a la pestaña de modificación de los materiales
                    //Buscamos si existe el nombre que se tenía
                    bool nombreSigueExistiendo = false;

                    for (Luz* luz : luces) {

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

                        if (_indiceLuzSeleccionada != -1 ) {

                            ImGui::Text("Ambiental (Ia)");
                            ImGui::ColorEdit3("##Ambiental (Ia)", &luces[_indiceLuzSeleccionada]->_propiedades.Ia[0]);
                            ImGui::Text("Difusa (Id)");
                            ImGui::ColorEdit3("##Difusa (Id)", &luces[_indiceLuzSeleccionada]->_propiedades.Id[0]);
                            ImGui::Text("Especular (Is)");
                            ImGui::ColorEdit3("##Especular (Is)", &luces[_indiceLuzSeleccionada]->_propiedades.Is[0]);
                            ImGui::Text("Posicion (p)");
                            ImGui::DragFloat3("##Posicion (p)",&luces[_indiceLuzSeleccionada]->_propiedades.p[0],0.05f, 0.0f, 0.0f, "%.2f");
                            ImGui::Text("Direccion (d)");
                            ImGui::DragFloat3("##Direccion (d)", &luces[_indiceLuzSeleccionada]->_propiedades.d[0], 0.05f, 0.0f, 0.0f, "%.2f");
                            ImGui::Text("Gamma (foco)");
                            ImGui::DragFloat("##Gamma (foco)", &luces[_indiceLuzSeleccionada]->_propiedades.gamma, 0.05f, 0.0f, 0.0f, "%.2f");
                            ImGui::Text("Factor sf");
                            ImGui::DragFloat("##FactorSF", &luces[_indiceLuzSeleccionada]->_propiedades.s, 0.05f, 0.0f, 0.0f, "%.2f");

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
                            }

                            if (ImGui::Button("Borrar luz")) {
                                TipoAccionLuz accion_borrar = TipoAccionLuz::Borrar_luz;
                                _renderer_listener->wakeUp(TipoVentana::V_Gestion_Luces, false, &accion_borrar,
                                                           luces[_indiceLuzSeleccionada]->_nombre.c_str());
                            }

                            ImGui::SameLine();

                            //La etiqueta muestra si la luz está encendida o apagada
                            std::string etiqueta_boton_encender_apagar = "Luz encendida";
                            if (!luces[_indiceLuzSeleccionada]->_encendida) etiqueta_boton_encender_apagar = "Luz apagada";

                            if (ImGui::Button(etiqueta_boton_encender_apagar.c_str())) {
                                TipoAccionLuz accion_encender_apagar = TipoAccionLuz::Encender_apagar;
                                _renderer_listener->wakeUp(TipoVentana::V_Gestion_Luces, false, &accion_encender_apagar,
                                                           luces[_indiceLuzSeleccionada]->_nombre.c_str());
                            }
                        }else{
                            _indiceLuzSeleccionada = 0;    //La primera iteración, que seleccione al menos el primero
                        }

                    }else {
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
}
```

Para la petición de datos al `Renderer`, se le trasfieren mediante el siguiente fragmento de código básico:

```c++
    void Renderer::wakeUp(TipoVentana t, bool ventana_pidiendo, ...) {
        if (ventana_pidiendo) {
            ...                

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
            default: ;
        }
    }
}
```

Para borrar y encender o apagar las luces, se tienen acciones (al igual que se ha visto para añadir) en el `Renderer`.
Para ello, se usa el siguiente código:


```c++
    void Renderer::wakeUp(TipoVentana t, bool ventana_pidiendo, ...) {

         if (ventana_pidiendo) {
                ...
         } else {
             switch (t) {
                case TipoVentana::V_Gestion_Luces: {
                    std::va_list args;
                    va_start(args, ventana_pidiendo);

                    PAG::TipoAccionLuz* tipo_accion = va_arg(args, PAG::TipoAccionLuz*);

                    switch (*tipo_accion) {

                        case TipoAccionLuz::Borrar_luz: {

                            std::string nombreLuz(va_arg(args, char*));

                            std::cout << "Borrando luz: " << nombreLuz<< std::endl;
                            borrar_luz_por_nombre(nombreLuz);

                            break;
                        }

                        case TipoAccionLuz::Encender_apagar: {

                            std::string nombreLuz(va_arg(args, char*));

                            Luz* luz_encender_apagar = obtener_luz_por_nombre(nombreLuz);
                            luz_encender_apagar->encendida_apagada();

                            break;
                        }
                        default:;
                    }
                }
                default: ;
            }
        }
    }

```

De esta manera, se produce una gestión de las luces completa.

### Diagrama de clases UML

```mermaid
classDiagram
    direction TB

    class Renderer {
        Implementa llamadas de OpenGL
    }

    class Luz {
        -std::vector~AplicadorLuz*~ _aplicadores
        -std::string _nombre
        -TipoLuz _tipoLuz
        -PropiedadesLuz _propiedades
        -bool _encendida
        +Luz(const std::string &nombre, PropiedadesLuz p_iniciales, TipoLuz t_luz)
        +~Luz()
        +aplicarLuz(ShaderProgram *sp, glm::mat4 matrizV) void
        +encendida_apagada() void
    }

    class AplicadorLuz {
        <<abstract>>
        +AplicadorLuz() default
        +~AplicadorLuz() default
        +aplicarLuz(const PropiedadesLuz& p, ShaderProgram& sp, glm::mat4 matrizV)* void
    }

    class LuzAmbiental_Aplicador {
        +aplicarLuz(const PropiedadesLuz& p, ShaderProgram& sp, glm::mat4 matrizV) void
    }

    class LuzPuntual_Aplicador {
        +aplicarLuz(const PropiedadesLuz& p, ShaderProgram& sp, glm::mat4 matrizV) void
    }

    class LuzDireccional_Aplicador {
        +aplicarLuz(const PropiedadesLuz& p, ShaderProgram& sp, glm::mat4 matrizV) void
    }

    class Foco_de_Luz_Aplicador {
        +aplicarLuz(const PropiedadesLuz& p, ShaderProgram& sp, glm::mat4 matrizV) void
    }

    Renderer "1" --> "0..*" Luz
    Luz "1" --> "0..4" AplicadorLuz
    AplicadorLuz <|-- LuzAmbiental_Aplicador : implementa aplicarLuz()
    AplicadorLuz <|-- LuzPuntual_Aplicador : implementa aplicarLuz()
    AplicadorLuz <|-- LuzDireccional_Aplicador : implementa aplicarLuz()
    AplicadorLuz <|-- Foco_de_Luz_Aplicador : implementa aplicarLuz()
```

_NOTA: Se ha prescindido de los diagramas de prácticas anteriores para mejorar la legibilidad de este diagrama (que ya
comenzaba a ser grande). Por ello, se presenta aquí, cómo se ha integrado el sistema de luces que es lo realmente
importante en esta práctica. La ventana de la interfaz de luces no tiene elementos reseñables (como se ha visto en su
explicación)._


## Práctica 9

### Creación de la clase Textura

En esta práctica, lo más interesante será la creación de esta clase y la implementación (en la siguiente sección) de las
subrutinas que afectan a las texturas en el ShaderProgram.

En primera instancia, la declaración de la clase textura tiene la siguiente forma en el código:

```c++
namespace PAG {

    class Textura {
    public:
        std::string nombre;
        GLuint _idTextura;
    private:
        std::vector<unsigned char> imagen; // Los píxeles de la imagen
        unsigned ancho;
        unsigned alto;

    public:
        Textura(const std::string& nombre, const std::string &rutaFichero);

        ~Textura();
    };
}
```

El primer atributo de `nombre`, es sencillamente el nombre del fichero de textura, que identificará a la textura en el
vector que almacenará posteriormente **Renderer**. 

El `_idTextura` será el identificador de textura con el que trabaje OpenGL. Lo genera a la hora de crear la textura. 
Cada textura tendrá su propio identificador y se asignará a la hora de dibujar el modelo (ya que OpenGL con este
identificador sabe a la textura a la que nos referimos).

Los atributos privados, no son más que atributos que permitirán operar internamente con la textura durante su creación
con `LodePNG`.

Por tanto, es hora de observar cómo están implementados los métodos de construcción y destrucción de texturas:


```c++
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
        // Transferimos la información de la imagen
        glTexImage2D ( GL_TEXTURE_2D, 0, GL_RGBA, ancho, alto, 0, GL_RGBA, GL_UNSIGNED_BYTE, (GLvoid*) imagen.data() );

        glGenerateMipmap ( GL_TEXTURE_2D );

        std::cout << "Textura " << nombre << " cargada correctamente" << std::endl;
    }
```

Mediante `LodePNG`, se produce la carga de la textura desde una ruta de fichero definida. El ancho, alto e imagen se pasan
por referencia y se asignan a los valores del fichero.

Posteriormente, para cumplir con el sistema de coordenadas de textura de OpenGL (que sitúa el (0,0) abajo izquierda), se
le debe "dar la vuelta" a la textura. Para ello, se tiene el bucle anidado presentado en el guión de prácticas.

Después, una vez se ha cargado la textura, haremos que OpenGL le asigne un identificador y la configuraremos para
el momento en el que se vaya a usar. 

De esta forma, no solo se crea el objeto textura en el programa sino que se "añade a OpenGL" al mismo tiempo. Posteriormente,
será el modelo al que se asigne esta textura quien "la pintará" con su identificador.

Por último, el destructor debe eliminar todos los datos que se han creado en OpenGL:

```c++
    Textura::~Textura() {

        //Si está cargado en OpenGL, tiene id distinto de -1
        if (_idTextura != -1) {
            glDeleteTextures(1, &_idTextura);
            _idTextura = -1;
        }

        std::cout << "Textura " << nombre << " borrada correctamente" << std::endl;
    }
```

Para eliminar la textura, basta con usar `glDeleteTextures` con el identificador de la textura.


### Dibujado de textura en el modelo

Una vez creada la textura, debemos gestionar cómo el modelo la usa. Para ello, en la clase `Modelo` se ha añadido
un puntero a textura (porque recordemos que el vector de texturas lo gestiona `Renderer`). Además, se han añadido
(de forma muy parecida a los materiales en la [práctica 7](#práctica-7)) los métodos que permiten saber si un
modelo tiene asignada una textura (para elegir subrutina adecuada) y métodos para asignar y eliminar la textura.

Lo interesante reside en el método `dibujar()` del modelo que, en caso de tener textura, deberá asignarla a OpenGL
para que la dibuje. Los métodos que influyen a la hora de dibujar el modelo con textura son los siguientes:

```c++
    void Modelo::Dibujar() {

        if (tieneTextura()) {
            asignar_uniforms_textura();
        }

        glBindVertexArray(idVAO);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, idIBO);
        glDrawElements(GL_TRIANGLES, _indices.size(), GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);
    }

    void Modelo::asignar_uniforms_textura() const {
        GLint posicion = glGetUniformLocation ( _shader_modelo.id_sp(), "muestreador" );
        if (posicion != -1) {
            glUniform1i ( posicion, 0 ); //Le dice al muestreador que lea la unidad de textura 0

            glActiveTexture ( GL_TEXTURE0 );
            glBindTexture ( GL_TEXTURE_2D, _textura->_idTextura );  //Pongo como textura 0, el id de la textura
        }
    }
```

De esta forma, se asigna el muestreador que tendrá el shader de textura (en caso de que ese shader gestione texturas).
Posteriormente, ese muestreador se relaciona con la unidad de textura 0 (que será donde se asigne el identificador de
textura previamente creado).

Otro elemento a tener en cuenta es las **coordenadas de textura** del modelo. Estas, deben ser transferidas al vertex 
shader para que el muestreador (del fragment) vaya asignando la textura con su lugar en el modelo.

Para entender mejor el resto de secciones de esta práctica, dejaré adjuntos aquí los shaders de vértice y fragmento:

**Vertex shader (pag09)**

```glsl
#version 410

/* Entradas */
layout (location = 0) in vec3 vPosicion;
layout (location = 1) in vec3 vNormal;
layout (location = 2) in vec2 cTextura;     /*Adición de coordenadas de textura*/

/* Uniforms */
/* Matriz de modelado trasformación y visión */
uniform mat4 matrizMVP;
uniform mat4 mModelView;
uniform mat4 matrizMVit;

/* Salidas */
/* Normal y posición de cada vértice */

out salidaVS
{
 vec3 posicionV;
 vec3 normalV;
 vec2 cTexturaV;
} salida;

void main ()
{
    salida.normalV = vec3 ( matrizMVit * vec4 ( vNormal, 0 ) );
    salida.posicionV = vec3(mModelView * vec4(vPosicion, 1.0));
    salida.cTexturaV = cTextura;
    gl_Position = matrizMVP * vec4 ( vPosicion, 1 );
}
```


**Fragment shader (pag09)**

```glsl
#version 410
const float M_PI = 3.14159265358979;

/* Entradas */
in salidaVS
{
 vec3 posicionV;
 vec3 normalV;
 vec2 cTexturaV;
} entrada;

/* Uniforms de material */
uniform vec3 Ka;
uniform vec3 Kd;
uniform vec3 Ks;
uniform float brillo;

/* Uniforms de luces */
uniform vec3 Ia;
uniform vec3 Id;
uniform vec3 Is;
uniform vec3 lightPosition;
uniform vec3 lightDirection;
uniform float spotAngle;

/*Uniforms de textura*/
uniform sampler2D muestreador;


/* Salidas */
out vec4 colorFragmento;

/* SUBRUTINA DE COLOR ELEGIDO PARA EL FRAGMENTO */
/* ¿El color ha de ser del material o de la textura?*/
subroutine vec3 elegirColor();
subroutine uniform elegirColor uniformEleccionColor;


/* Aquí se toma la componente difusa del material*/
subroutine ( elegirColor )
vec3 colorDifusoMaterial ()
{
    return Kd;
}


/* Aquí se toma la componente difusa del material*/
subroutine ( elegirColor )
vec3 colorAmbientalMaterial ()
{
    return Ka;
}


/* Aquí se toma la textura como color*/
subroutine ( elegirColor )
vec3 colorTextura ()
{
    return texture ( muestreadorTextura, entrada.cTexturaV ).rgb ;
}



/* SUBRUTINA DE ILUMINACIÓN*/
subroutine vec3 fCalcularColor(vec3 colorDePartida);
subroutine uniform fCalcularColor colorMallaOLuz;

/* Subrutina para asignar color de malla o sin luz (negro por defecto)*/
subroutine ( fCalcularColor )
vec3 colorFijo (vec3 colorDePartida)
{
    return vec3 (0, 0, 0);
}


/* Subrutina para asignar color ambiental al modelo*/
subroutine ( fCalcularColor )
vec3 luzAmbiental(vec3 colorDePartida) {
    vec3 ambient = (Ia * colorDePartida);
    return ambient;
}


/* Subrutina para una luz puntual*/
subroutine ( fCalcularColor )
vec3 luzPuntual(vec3 colorDePartida) {
    vec3 n = normalize( entrada.normalV );

    vec3 l = normalize( lightPosition-entrada.posicionV );
    vec3 v = normalize( -entrada.posicionV );
    vec3 r = reflect( -l, n );

    vec3 diffuse =(Id * colorDePartida * max( dot(l,n), 0.0));
    vec3 specular;

    specular = (Is * Ks * pow( max( dot(r,v), 0.0), brillo));
    return diffuse + specular;
}

/* Subrutina para una luz direccional*/
subroutine ( fCalcularColor )
vec3 luzDireccional(vec3 colorDePartida) {
    vec3 n = normalize( entrada.normalV );

    vec3 l = -lightDirection;
    vec3 v = normalize( -entrada.posicionV );
    vec3 r = reflect( -l, n );

    vec3 diffuse =(Id * colorDePartida * max( dot(l,n), 0.0));
    vec3 specular;

    specular = (Is * Ks * pow( max( dot(r,v), 0.0), brillo));
    return diffuse + specular;
}

/* Subrutina para un foco de luz*/
subroutine ( fCalcularColor )
vec3 focoLuz(vec3 colorDePartida) {
    vec3 l = normalize( lightPosition-entrada.posicionV );
    vec3 d = lightDirection;
    float cosGamma = cos(spotAngle * M_PI / 180.0);
    float spotFactor = 1.0;

    if (dot(-l, d) < cosGamma) { spotFactor = 0.0; }
    vec3 n = normalize( entrada.normalV );
    vec3 v = normalize( -entrada.posicionV );
    vec3 r = reflect( -l, n );

    vec3 diffuse =(Id * colorDePartida * max( dot(l,n), 0.0));
    vec3 specular = (Is * Ks * pow( max( dot(r,v), 0.0), brillo));
    return spotFactor * (diffuse + specular);
}



void main ()
{
    vec3 colorElegido = uniformEleccionColor();
    colorFragmento = vec4(colorMallaOLuz(colorElegido), 1.0);
}
```

Por tanto, la responsabilidad del modelo es asignar coordenadas de textura al vertex shader en la `location 2`. Esto,
puede obtenerse de la estructura `aiMesh` de la que se recogían los vértices y las normales en anteriores prácticas.

```c++
    void PAG::Modelo::procesarMalla(aiMesh *mesh) {
        //Procesar los vértices y normales
        for(unsigned int i = 0; i < mesh->mNumVertices; i++)
        {
            //Asignación de vértices y normales...

            //Se asignan coordenadas de textura (tal y como viene en la documentacion oficial)
            if(mesh->mTextureCoords[0])
            {
                glm::vec2 vec;
                vec.x = mesh->mTextureCoords[0][i].x;
                vec.y = mesh->mTextureCoords[0][i].y;
                _coordenadasT.emplace_back(vec);
            }
            else
                _coordenadasT.emplace_back(0.0f, 0.0f);
        }
        ...
        //Asignación de índices y creación de VAO
    }
```

Así, a la hora de crear el VAO, basta con asignar `coordenadasT` (un nuevo atributo del modelo) en esa localización 2.

```c++
    void PAG::Modelo::creaVAO(std::vector<glm::vec3> vertices, std::vector<glm::vec3> normales, std::vector<unsigned int> indices) {
        
        //Creación de VAO y asignación de localización y color
        
        //Datos de textura (location = 2)
        glGenBuffers ( 1, &idVBO_textura );
        glBindBuffer ( GL_ARRAY_BUFFER, idVBO_textura );
        glBufferData ( GL_ARRAY_BUFFER, _coordenadasT.size () * sizeof ( glm::vec2 ), _coordenadasT.data (), GL_STATIC_DRAW );
        glVertexAttribPointer ( 2, 2, GL_FLOAT, GL_FALSE, sizeof ( glm::vec2 ), nullptr );
        glEnableVertexAttribArray ( 2 ); //Colocamos las coordenadas de textura como atributo 2

        //Procesamiento de índices (IBOs)
        glGenBuffers(1, &idIBO);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, idIBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
    }
```

De esta forma, el vertex shader ya podrá utilizar las coordenadas de textura sin mayor problema.


### Refactorización de uniforms y subrutinas (observando la subrutinas de textura)

Para esta práctica, por la cantidad de shaders que se tienen y el acoplamiento que se presentaba entre asignación de
uniforms y gestión de subrutinas, se ha optado por **desacoplar** estos métodos. De esta manera, ahora el `Renderer`
tiene los métodos `controlar_uniforms_modelo()` y `controlar_subrutinas_modelo()` donde se establece para cada shader
definido en las prácticas, el comportamiento que se espera.

De esta forma, la función de refresco (`refrescar()`) ahora luce así:

```c++
    void Renderer::refrescar() {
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

                    if (sinLuces) {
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
                                modelo->getShaderModelo()->nombre_shader() == "pag09") {
                                controlar_subrutinas_modelo(modelo, luz);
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
```

Se realiza una asignación de `uniforms` por cada uno de los modelos y luego se gestionan las subrutinas en cada "rama
de ejecución" (con luces o sin luces).

Una vez realizada esta refactorización, se debe implementar el comportamiento a nivel de `uniforms` y subrutinas del nuevo
shaderProgram de esta nueva práctica.

A nivel de `uniforms`, el método nuevo (con el shader de esta práctica) luce así:

```c++
    void Renderer::controlar_uniforms_modelo(Modelo* modelo_usado) const {

        //---------------------------------------------
        //                   PAG 03
        //---------------------------------------------
        if (modelo_usado->getShaderModelo()->nombre_shader() == "pag03") {
            //No tiene uniforms


        //---------------------------------------------
        //        PAG 05, PAG 07, PAG 08 y PAG 09
        //---------------------------------------------
        } else if (modelo_usado->getShaderModelo()->nombre_shader() == "pag05"
                   || modelo_usado->getShaderModelo()->nombre_shader() == "pag07"
                   || modelo_usado->getShaderModelo()->nombre_shader() == "pag08"
                   || modelo_usado->getShaderModelo()->nombre_shader() == "pag09") {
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
            //                  PAG 08
            //---------------------------------------------
            if (modelo_usado->getShaderModelo()->nombre_shader() == "pag08") {

                if (!(_modoVisualizacion == ModoVisualizacion::MODELOS_ALAMBRE
                      || (_luces.empty() && _modoVisualizacion != ModoVisualizacion::MODELOS_ALAMBRE))) {

                    //    PAG 08 (gestión de material)
                    modelo_usado->asignar_uniforms_material();
                }
            }

            //---------------------------------------------
            //                  PAG 09
            //---------------------------------------------
            if (modelo_usado->getShaderModelo()->nombre_shader() == "pag09") {

                if (!(_modoVisualizacion == ModoVisualizacion::MODELOS_ALAMBRE
                      || (_luces.empty() && _modoVisualizacion != ModoVisualizacion::MODELOS_ALAMBRE))) {

                    //    PAG 09 (gestión de material)
                    modelo_usado->asignar_uniforms_material();
                }
            }

        } else {
            //Shader desconocido: no se envían uniforms
        }
    }
```

Para todos estos shaders (desde la práctica 5) se asignan las matrices de modelado visión y proyección pertenecientes
a la cámara.

La distinción que he hecho con los distintos condicionales no es necesaria. Es sencillamente para mejorar la legibilidad
(y saber) los uniforms que se han realizado en cada práctica. En realidad (en producción) podrían analizarse la existencia
de estos uniforms en el shader cargado. Si la posición devuelve -1, no existe y no hay problema.

En la práctica 9, podemos observar que no hay cambios respecto a la anterior (ya que la asignación del muestreador la
hace el modelo tal y como se vió en la sección anterior). Así, basta con asignar los uniforms de los materiales.

También, cabe recalcar que `ModoVisualizacion` ahora tiene una nueva variante para visualizar los modelos con textura. De
esta forma, `ModoVisualizacion` queda así:

```c++
    enum ModoVisualizacion {
        MODELOS_ALAMBRE,
        MODELOS_RELLENOS,
        MODELOS_CON_TEXTURA
    };
```

Por otro lado, la gestión de subrutinas sí que varía. Para entender esto, cabe remitirse a la sección anterior (donde
se especificaba el shader de fragmento). En el podían observarse 2 funciones a las que se les debe asignar una subrutina:

- **colorMallaOLuz**: función de la práctica anterior (de luces) que tenía subrutinas para pintar de un color sólido el
modelo (en el caso de este shader, en negro) o con luz ambiental, puntual, direccional o foco de luz según corresponda.
- **uniformEleccionColor**: función cuyas subrutinas buscan pintar el color del material (eligiendo la componente difusa)
o el color de la textura (si es que el modelo tiene una y el `ModoVisualizacion = MODELOS_CON_TEXTURA`). Esto se puede
ver en el _fragment shader_ expuesto anteriormente.

Para asignar las subrutinas en esta nueva práctica se ha hecho así:

```c++
    void Renderer::controlar_subrutinas_modelo(Modelo* modelo_usado, Luz* luz_subrutinaLuz) const {

        //Gestión de subrutinas del resto de shaders

        //---------------------------------------------
        //                  PAG 09
        //---------------------------------------------
        if (modelo_usado->getShaderModelo()->nombre_shader() == "pag09") {

            //---------------------------------------------
            //    PAG 09 (gestión de subrutina de color fijo y color de textura/material)
            //---------------------------------------------

            std::string nombreSubrutinaMaterial_Textura = "colorMaterial";
            std::string nombreSubrutinaLuz = "colorFijo";

            //Sacamos cuantas subrutinas hay (para preparar el vector de subrutinas)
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
            //    PAG 09 (gestión de material)    --> Las luces se encargarán de las subrutinas en este caso
            //---------------------------------------------
            else {
                GLuint id_tipoLuz = glGetSubroutineIndex ( modelo_usado->getShaderModelo()->id_sp(), GL_FRAGMENT_SHADER, luz_subrutinaLuz->aplicarLuz(modelo_usado->getShaderModelo(), _camara->getMatV()).c_str());
                if (id_tipoLuz == -1)
                    throw std::runtime_error ("No se ha podido localizar el uniform de la subrutina de luz");

                //Ponemos en el hueco de la subrutina el índice de la función que se va a usar
                indices[subrutinaMalla_O_Luz]  = id_tipoLuz;
            }
            
                        
            //En cualquier caso, hay que elegir entre color difuso o ambiental de material o de textura
            if (_modoVisualizacion == ModoVisualizacion::MODELOS_CON_TEXTURA && modelo_usado->tieneTextura()) {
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
```

De aquí, lo más importante es ver cómo al vector `indices` se le asigna la subrutina que toca en cada caso con las sentencias
vistas en los guiones de prácticas.

En resumidas cuentas, tras inicializar el vector `indices` se usará la subrutina de color fijo a nivel de luces (en este 
caso, con color negro) en caso de que el modo de visualización sea alambre o simplemente no haya luces. De esta forma el 
modelo sigue apareciendo de alguna forma al agregarlo (aunque no haya luces).

En caso de tener luces, cada luz entregará el nombre de subrutina adjunto a ella (dependiendo si es una luz ambiental,
puntual, direccional o foco de luz) con el método `aplicarLuz()`, que ahora devuelve un `std::string` con el nombre 
de la rutina. Es decir, las luces ahora no gestionan las subrutinas (como en la [practica8](#práctica-8)), sino que se limitan a 
devolver el nombre de la subrutina. Si lo hiciesen ellas por separado, sería imposible componer el vector general `indices` 
con las subrutinas que tocan (cada entidad crearía su propio vector).

Por último, haya luces o no, se aplica el modo de visualización por material o por textura. Se ha optado por usar la 
textura solo cuando se tiene seleccionado el **modo de visualización de textura** y el objeto cuente con una.


### Interfaz de usuario

A nivel de interfaz de usuario, se ha añadido una nueva opción en la ventana del **Modo de visualización**, que ahora
permite elegir entre malla, sólido o textura. Para hacer este cambio, basta con añadir esta nueva opción en el método
`dibujar()` de `VentanaVisualizModelos`:

```c++
    void VentanaVisualizModelos::dibujar() {
        //Posicion a dibujar y ventana minimizada
        ImGui::SetNextWindowPos(ImVec2(pos_x, pos_y), ImGuiCond_Once);
        ImGui::SetNextWindowCollapsed(minimizada, ImGuiCond_Once);

        if (ImGui::Begin("Modo de visualización", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            // La ventana está desplegada

            ImGui::SetWindowFontScale(_escalaTexto); // Escalamos el texto si fuera necesario

            int modoVisualizacion = 0; // TEXTURA = 2, RELLENOS = 1, ALAMBRE = 0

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
        }

        // Si la ventana no está desplegada, Begin devuelve false
        ImGui::End();
    }
```

En el `Renderer`, además de añadir una nueva opción para la textura, deben realizarse cambios en el método `wakeUp()` 
que implementa el patrón observador (tanto cuando la ventana pide qué opción está seleccionada al `Renderer`, como 
cuando avisa a `Renderer` de un cambio):


```c++
    void Renderer::wakeUp(TipoVentana t, bool ventana_pidiendo, ...) {
        if (ventana_pidiendo) {
            ...
            switch (t) {
                case TipoVentana::V_Visualizacion_Modelos: {
                    std::va_list args;
                    va_start(args, ventana_pidiendo);

                    int* modo_visualizacion = va_arg(args, int*);

                    if (_modoVisualizacion == ModoVisualizacion::MODELOS_CON_TEXTURA) {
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
                ...
            }   
            ...
        }else {
            switch (t) {
                case TipoVentana::V_Visualizacion_Modelos: {
                    std::va_list args;
                    va_start(args, ventana_pidiendo);

                    int *modoVisualizacion = va_arg(args, int*);

                    if (*modoVisualizacion == 2) {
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
                ...
            }
            ...
        }
        ...
    }
```


Para la ventana que se encarga de gestionar la textura, no se tienen nuevos elementos. Sencillamente se ha hecho una
ventana muy parecida a la de los **materiales** cambiando la creación de texturas (que abre un selector de ficheros)
y haciendo que en la ventana que correspondía a la "modificación de materiales" solo se pueda borrar una textura
(ya que las texturas no se van a poder modificar). Por tanto, se tienen 3 pestañas:

- Añadir: añade una textura desde el selector de ficheros que se implementó en la [práctica 6](#práctica-6).
- Borrar: selecciona una textura a borrar.
- Asignar: asigna la textura a un modelo concreto.

Dejo por aquí la implementación comentada de esta nueva ventana:

**Cabecera de la ventana**

```c++
    /**
     * Ventana de gestión de texturas (tiene operaciones CRUD)
     */
    class VentanaGestionTexturas : public Ventanas{

        TipoAccionTextura _accion_actual = TipoAccionTextura::Anadir_textura;

        //Atributos al añadir material nuevo
        ImGui::FileBrowser _file_browser;
        std::string _rutaTextura;
        std::string _nombre_textura_anadir;
        bool _botonCargaPresionado = false;

        //Atributos para asignar textura a borrar
        std::string _nombreTexturaSeleccionada;
        int _indiceTexturaSeleccionada = -1;   //Indice equivalente al vector de materiales de Renderer.cpp

        //Atributos para asignar a un modelo
        std::string _nombreModeloSeleccionado;
        int _indiceModeloSeleccionado = -1;   //Indice equivalente al vector de modelos de Renderer.cpp

    public:
        VentanaGestionTexturas(float x, float y, bool minimizada);
        void dibujar() override;
    };
```

**Método de dibujado**

```c++
    void VentanaGestionTexturas::dibujar() {
        //Posicion a dibujar y ventana minimizada
        ImGui::SetNextWindowPos(ImVec2(pos_x, pos_y), ImGuiCond_Once);
        ImGui::SetNextWindowCollapsed(minimizada, ImGuiCond_Once);
        ImGui::SetNextWindowSize(ImVec2(350, 0));   //Para que sea legible la ventana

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

                    _renderer_listener->wakeUp(TipoVentana::V_Gestion_Texturas, true, estoy_pidiendo_textura,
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

                    _renderer_listener->wakeUp(TipoVentana::V_Gestion_Texturas, true, estoy_pidiendo_textura,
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

                    _renderer_listener->wakeUp(TipoVentana::V_Gestion_Texturas, true, estoy_pidiendo_textura,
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
```

En resumidas cuentas, tal y como se observa, las acciones que permite esta ventana son las siguientes:

```c++
    enum TipoAccionTextura {
        Anadir_textura,
        Borrar_textura,
        Asignar_textura
    };
```

Para poder borrar y asignar la textura, el `Renderer` debe otorgar a esta ventana las texturas que existen. Además, en
la ventana de asignación debe otorgar a esta ventana los modelos a los que se puede asignar la textura.

Por otro lado, debe procesar las acciones de creación, borrado y asignación de la textura. Veamos cómo se enlaza el
`Renderer` de una forma muy parecida a como lo hacía con la gestión de materiales.


```c++
    void Renderer::wakeUp(TipoVentana t, bool ventana_pidiendo, ...) {
        if (ventana_pidiendo) {
            ...
            switch (t) {
                case TipoVentana::V_Gestion_Texturas: {
                    std::va_list args;
                    va_start(args, ventana_pidiendo);

                    //Variable para saber si está pidiendo el vector de texturas o modelos la ventana
                    bool* esta_pidiendo_texturas = va_arg(args, bool*);

                    if (esta_pidiendo_texturas) {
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

                    va_end(args);
                    break;
                }
                ...
            }   
            ...
        }else {
            switch (t) {
                
                case TipoVentana::V_Gestion_Texturas: {
                    std::va_list args;
                    va_start(args, ventana_pidiendo);

                    PAG::TipoAccionTextura* tipo_accion = va_arg(args, PAG::TipoAccionTextura*);

                    switch (*tipo_accion) {
                        
                        /**
                         *  AÑADIR TEXTURA
                         */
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
                        
                        /**
                         *  BORRADO DE TEXTURA
                         */
                        case TipoAccionTextura::Borrar_textura: {

                            std::string nombreTextura(va_arg(args, char*));

                            desasignarTexturaModelos(nombreTextura);
                            borrar_textura_por_nombre(nombreTextura);

                            break;
                        }

                        /**
                         *  ASIGNACIÓN DE TEXTURA
                         */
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
                ...
            }
            ...
        }
        ...
    }
```


Todos los métodos auxiliares que se observan son métodos privados que se dedican a realizar operaciones básicas (como
en el caso de gestión de luces o materiales) que buscan recorrer vectores para encontrar una textura o modelo o borrar
las texturas a partir de su nombre.

Este último caso es interesante, porque recordemos que al borrar las texturas no solo se eliminan del `Renderer` 
sino que se invoca al destructor que también las borra de OpenGL. Este último método puede observarse aquí:

```c++
    void Renderer::borrar_textura_por_nombre(const std::string &nombreTextura) {
        for (int i=0; i<_texturas.size(); i++) {
            if (_texturas[i]->nombre == nombreTextura) {
                delete _texturas[i];
                _texturas[i] = nullptr;
                _texturas.erase(_texturas.begin() + i);     //Se borra la "casilla" del vector

                std::cout << "Se ha borrado la textura " << nombreTextura << std::endl;
                return;
            }
        }
    }
```

### Diagrama de clases UML


```mermaid

classDiagram
    namespace PAG {

        class Renderer {
            Implementa llamadas de OpenGL
        }

        class GUI { 
            Usa la biblioteca ImGui
        }

        class Ventanas {
            <<abstracta>>
        }

        class VentanasAnteriores {
            Ventanas de anteriores diagramas
        }

        class VentanaVisualizModelos {
            Permite modo visualización TEXTURA
        }

        class VentanaGestionTexturas {
          Ventana que añade, borra y asigna texturas
        }

        class Listener {
            +virtual void wakeUp ( TipoVentana t, bool ventana_pidiendo ... ) = 0;
        }
        
        class ShaderProgram{
            Gestiona la carga de Shaders
        }

        class Camara{
            Gestiona la matriz de visión y proyección
        }
        
        class Modelo{
          Textura* _textura = nullptr;

          void asignarTextura(Textura *textura);
          void asignar_uniforms_textura();
          bool tieneTextura();
          Textura *obtenerTextura();
          void eliminarTextura();
        }

        class Luz {
          Patrón estrategia
        }

        
        class Textura{
          std::string nombre;
          GLuint _idTextura;

          std::vector<unsigned char> imagen; 
          unsigned ancho;
          unsigned alto;

          Textura(string nombre, string rutaFichero);

          ~Textura();
        }

        class lodepng{
          Cargador de textura
        }
    }

    class main {
        Módulo main.cpp que lleva GLFW
    }

    Ventanas --> "0..1" Listener : almacena

    Ventanas <|-- VentanasAnteriores
    Ventanas <|-- VentanaVisualizModelos
    Ventanas <|-- VentanaGestionTexturas

    GUI "1" --> "0..*" Ventanas : dibuja

    main --> Renderer : usa getInstancia()
    main --> GUI : usa getInstancia()
    Renderer --|> Listener : implementa wakeUp()
    Modelo --> ShaderProgram
    Renderer --> Camara
    Renderer "1" --> "0..*" Modelo
    Renderer "1" --> "0..*" Luz
    Renderer "1" --> "0..*" Textura
    Textura --> lodepng
```


## Práctica 10 - Parte 1: Normal Mapping

Para la técnica del _normal mapping_ se ha optado por dividir la implementación en los siguientes pasos progresivos:

- Carga de tangentes y bitangentes del modelo.
- Adición de textura de mapa de normales al modelo.
- Definición de shaders.
- Gestión de subrutinas en las luces.
- Cambios en los uniforms asignados.
- Modificación y adición de ventanas.

### Carga de tangentes y bitangentes del modelo

En primera instancia, necesitamos extraer las tangentes y bitangentes de cada vértice del modelo a fin de poder elaborar
el sistema de coordenadas ortonormal que da lugar al espacio de la tangente.

De esta forma, luego se puede elaborar la matriz cambio de base que permitirá convertir los datos de iluminación a este
espacio y operar en el _vertex shader_.

En nuestro caso, los datos se encuentran al cargar el modelo: en la estructura `aiMesh`. Por tanto, en el método
`procesarMalla()` que se tenía dentro del modelo, basta con añadir (si existen las tangentes) las tangentes y bitangentes
a los atributos del modelo. Esto puede observarse a continuación:

```c++
    /**
     * Función para rellenar vértices, normales e índices a partir de la malla de Assimp
     * @param mesh
     */
    void PAG::Modelo::procesarMalla(aiMesh *mesh)
    {

        //Procesar los vértices y normales
        for(unsigned int i = 0; i < mesh->mNumVertices; i++)
        {
            //Hay que tener en cuenta la posición inicial del modelo
            _vertices.emplace_back(mesh->mVertices[i].x + _posicion[0], mesh->mVertices[i].y + _posicion[1], mesh->mVertices[i].z + _posicion[2]);

            //Asignaré para esta práctica como color las normales del modelo
            _normales.emplace_back(mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z);

            //Se asignan coordenadas de textura (tal y como viene en la documentacion oficial)
            if(mesh->mTextureCoords[0])
            {
                glm::vec2 vec;
                vec.x = mesh->mTextureCoords[0][i].x;
                vec.y = mesh->mTextureCoords[0][i].y;
                _coordenadasT.emplace_back(vec);
            }
            else
                _coordenadasT.emplace_back(0.0f, 0.0f);

            // LO NUEVO
            // --------
            if ( mesh->mTangents ) // Si hay tangentes, también habrá bitangentes
            { glm::vec3 t;
                t.x = mesh->mTangents[i].x;
                t.y = mesh->mTangents[i].y;
                t.z = mesh->mTangents[i].z;
                _tangentes.push_back ( t );

                glm::vec3 bt;
                bt.x = mesh->mBitangents[i].x;
                bt.y = mesh->mBitangents[i].y;
                bt.z = mesh->mBitangents[i].z;
                _bitangentes.push_back ( bt );
            }
            // --------

        }

        //Procesamos los índices
        for(unsigned int i = 0; i < mesh->mNumFaces; i++)
        {
            for(unsigned int j = 0; j < mesh->mFaces[i].mNumIndices; j++)
            {
                _indices.push_back(mesh->mFaces[i].mIndices[j]);
            }
        }

        creaVAO();
    }
```

Posteriormente, debe introducirse como nuevos atributos en el VAO del modelo estas tangentes y bitangentes (en sus VBOs
correspondientes). Es importante reseñar que estas estructuras no deben crearse si el modelo no cuenta con tangentes.
Por tanto, la implementación queda así:

```c++
    void PAG::Modelo::creaVAO() {

        //Generación y activación del VAO
        glGenVertexArrays(1, &idVAO);
        glBindVertexArray(idVAO);

        //Adición de datos de posición, colores y textura...;

        //Datos de tangentes (location = 3)
        if (!_tangentes.empty()) {
            glGenBuffers ( 1, &idVBO_tangentes );
            glBindBuffer ( GL_ARRAY_BUFFER, idVBO_tangentes );
            glEnableVertexAttribArray ( 3 ); //Colocamos las tangentes como atributo 3
            glVertexAttribPointer ( 3, 3, GL_FLOAT, GL_FALSE, sizeof ( glm::vec3 ), nullptr );
            glBufferData ( GL_ARRAY_BUFFER, _tangentes.size () * sizeof ( glm::vec3 ), _tangentes.data (), GL_STATIC_DRAW );
        }

        //Datos de bitangentes (location = 4)
        if (!_bitangentes.empty()) {
            glGenBuffers ( 1, &idVBO_bitangentes );
            glBindBuffer ( GL_ARRAY_BUFFER, idVBO_bitangentes );
            glEnableVertexAttribArray ( 4 ); //Colocamos las tangentes como atributo 4
            glVertexAttribPointer ( 4, 3, GL_FLOAT, GL_FALSE, sizeof ( glm::vec3 ), nullptr );
            glBufferData ( GL_ARRAY_BUFFER, _bitangentes.size () * sizeof ( glm::vec3 ), _bitangentes.data (), GL_STATIC_DRAW );
        }

        //Procesamiento de índices (IBOs)
        glGenBuffers(1, &idIBO);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, idIBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, _indices.size() * sizeof(unsigned int), _indices.data(), GL_STATIC_DRAW);
    }
```

Una vez sabemos que los datos van a estar en las `location 3` y `location 4` respectivamente, es hora de crear los shaders
para luego realizar la implementación ``alrededor de ellos``.

### Adición de textura de mapa de normales al modelo

Ahora es necesario que, al igual que pasaba con las texturas, se añadan en el modelo todos aquellos métodos que permitan
añadir mapas de normales al modelo, saber si tiene ya una, obtenerla o eliminarla.

Estos métodos no tienen mucha complicación, aunque sí es interesante saber que se trata de un objeto `Textura*` al igual
que la textura de color (ya que las propiedades son idénticas). Así, se tienen los siguientes métodos:

```c++
        void asignarTexturaNormalMapping(Textura *normalMapping);
        bool tieneTexturaNormalMapping();
        Textura *obtenerTexturaNormalMapping();
        void eliminarTexturaNormalMapping();
```

### Definición de shaders

Para definir los shaders de esta primera parte, se han usado los ficheros `pag10nm-vs.glsl` y `pag10nm-fs.glsl`. 
Veámoslos por partes:

**Vertex shader**

Como bien se ha definido en teoría, o bien se pasan las normales del mapa de normales al espacio de visión (cosa que
debería hacerse en el fragment shader ya que allí es donde se encuentra el muestreador de texturas) o bien se pasan
todos los datos necesarios para la iluminación al **espacio de la tangente** por cada vértice. 

La segunda alternativa es mucho más barata (solo cambiamos de espacio por cada vértice y no por cada fragmento) y, 
mediante el rasterizador, se podrá calcular la iluminación de cada fragmento.

Así, en este vertex shader, además de lo que se tenía en shaders anteriores, ha de hacerse la conversión **del espacio
de visión** al **espacio de la tangente** de los siguientes datos:

- La **posición** del vértice (que tiene, como el resto, coordenadas respecto de la cámara).
- La **posición** de la luz a renderizar (tanto para luz puntual como para foco de luz).
- La **dirección** de la luz a renderizar (tanto para luz direccional como para foco de luz).

Por tanto, a partir de las normales del modelo (normalizadas), las tangentes y bitangentes (también normalizadas), se
compondrá la matriz de cambio de base (para pasar del espacio de visión al espacio de la tangente). Será por esta
matriz por la que deberá multiplicarse cada dato anteriormente mencionado. De esta forma, el shader queda así:

```glsl
#version 410

/* Entradas */
layout (location = 0) in vec3 vPosicion;
layout (location = 1) in vec3 vNormal;
layout (location = 2) in vec2 cTextura;
layout (location = 3) in vec3 tangente;     /*Adición de tangentes*/
layout (location = 4) in vec3 bitangente;   /*Adición de bitangentes*/


/* Uniforms */
/* Matriz de modelado trasformación y visión */
uniform mat4 matrizMVP;
uniform mat4 mModelView;
uniform mat4 matrizMVit;
uniform vec3 luzPosVertex;                        /*Posicion de la luz en el espacio de vision*/
uniform vec3 luzDirVertex;                        /*Direccion de la luz en el espacio de vision*/

/* Salidas */

out salidaVS
{
 vec3 posicionV;
 vec3 posicionTg;                           /*Posición del vértice en el espacio de la tangente*/
 vec3 direccionTg;                          /*Direccion de la luz expresada en espacio de la tangente*/
 vec3 normalV;
 vec2 cTexturaV;
 vec3 posLuzTg;                             /*Posición de la luz en el espacio de la tangente*/
} salida;

void main ()
{
    /*Shaders anteriores*/
    salida.normalV = vec3 ( matrizMVit * vec4 ( vNormal, 0 ) );
    salida.posicionV = vec3(mModelView * vec4(vPosicion, 1.0));
    salida.cTexturaV = cTextura;
    gl_Position = matrizMVP * vec4 ( vPosicion, 1 );


    /*Normal Mapping*/
    vec3 normalMV = normalize ( salida.normalV );
    vec3 tangenteMV = normalize ( vec3 ( mModelView * vec4 ( tangente, 0 )));
    vec3 bitangenteMV = normalize ( vec3 ( mModelView * vec4 ( bitangente, 0 )));  /*No calculo la bitangente, la da el modelo*/
    mat3 TBN = transpose ( mat3 ( tangenteMV, bitangenteMV, normalMV ));
    salida.posicionTg = TBN * vec3 (salida.posicionV);
    salida.direccionTg = TBN * luzDirVertex;
    salida.posLuzTg = TBN * luzPosVertex;
}
```

**Fragment shader**

Para el shader fragment, he optado por añadir más funciones a la subrutina de iluminación que ya se tenía en el shader
anterior (pag09). De esta forma, serán las luces las que elegirán si aplicar su subrutina como hasta ahora (por ejemplo
`luzPuntual`) o usar la que aplica la técnica del normal mapping (por ejemplo `luzPuntualNM`).

En las últimas, se utilizan los datos que extrae un nuevo muestreador de textura y los datos convertidos al espacio de
visión vistos anteriormente.

```glsl
#version 410
const float M_PI = 3.14159265358979;

/* Entradas */
in salidaVS
{
 vec3 posicionV;
 vec3 posicionTg;                           /*Posición del vértice en el espacio de la tangente*/
 vec3 direccionTg;                          /*Direccion de la luz expresada en espacio de la tangente*/
 vec3 normalV;
 vec2 cTexturaV;
 vec3 posLuzTg;                             /*Posición de la luz en el espacio de la tangente*/
} entrada;

/* Uniforms de material... */

/* Uniforms de luces... */

/*Uniforms de textura*/
uniform sampler2D muestreadorTextura;
uniform sampler2D muestreadorNormal;        /*Nuevo muestreador para los mapas de normales*/


/* Salidas */
out vec4 colorFragmento;

/* SUBRUTINA PARA DEVOLVER COLOR DIFUSO O DE TEXTURA... */
/* ¿La componente difusa ha de ser del material o de la textura? ...*/


/* SUBRUTINA DE ILUMINACIÓN AHORA CON NORMAL MAPPING (O NO)*/
subroutine vec3 fCalcularColor(vec3 colorDePartida);
subroutine uniform fCalcularColor colorMallaOLuz;

/* Subrutina para asignar color de malla o sin luz (negro por defecto)*/
subroutine ( fCalcularColor )
vec3 colorFijo (vec3 colorDePartida)
{
    return vec3 (0, 0, 0);
}


/* Subrutina para asignar color ambiental al modelo*/
subroutine ( fCalcularColor )
vec3 luzAmbiental(vec3 colorDePartida) {
    ...
}


/* Subrutina para una luz puntual*/
subroutine ( fCalcularColor )
vec3 luzPuntual(vec3 colorDePartida) {
    ...
}

/* Subrutina para una luz direccional*/
subroutine ( fCalcularColor )
vec3 luzDireccional(vec3 colorDePartida) {
    ...
}

/* Subrutina para un foco de luz*/
subroutine ( fCalcularColor )
vec3 focoLuz(vec3 colorDePartida) {
    ...
}


/* A PARTIR DE AQUÍ PONDRÉ LOS MISMOS MÉTODOS PERO USANDO VERDADERAMENTE EL NORMAL MAPPING
   --> Ambiental no hago nada.
   --> Puntual, direcional y foco de luz sí redefino
*/


/* Subrutina para una luz puntual con NORMAL MAPPING*/
subroutine ( fCalcularColor )
vec3 luzPuntualNM(vec3 colorDePartida) {
    vec4 normalBM = 2 * ( texture ( muestreadorNormal, entrada.cTexturaV ) - 0.5 );     /*Conversión de color a normal*/
    vec3 n = normalize( normalBM.rgb );

    vec3 l = normalize( entrada.posLuzTg - entrada.posicionTg );
    vec3 v = normalize( -entrada.posicionTg );
    vec3 r = reflect( -l, n );

    vec3 diffuse = (Id * colorDePartida * max( dot(l,n), 0.0));
    vec3 specular = (Is * Ks * pow( max( dot(r,v), 0.0), brillo));
    return diffuse + specular;
}


/* Subrutina para una luz direccional con NORMAL MAPPING*/
subroutine ( fCalcularColor )
vec3 luzDireccionalNM(vec3 colorDePartida) {
    vec4 normalBM = 2 * ( texture ( muestreadorNormal, entrada.cTexturaV ) - 0.5 );     /*Conversión de color a normal*/
    vec3 n = normalize( normalBM.rgb );

    vec3 l = normalize ( -entrada.direccionTg );                /*Hay que normalizar porque interpola el ráster*/
    vec3 v = normalize( -entrada.posicionTg );
    vec3 r = reflect( -l, n );

    vec3 diffuse =(Id * colorDePartida * max( dot(l,n), 0.0));
    vec3 specular = (Is * Ks * pow( max( dot(r,v), 0.0), brillo));
    return diffuse + specular;
}

/* Subrutina para un foco de luz con NORMAL MAPPING*/
subroutine ( fCalcularColor )
vec3 focoLuzNM(vec3 colorDePartida) {

    vec3 l = normalize( entrada.posLuzTg-entrada.posicionTg );
    vec3 d = normalize( entrada.direccionTg );                  /*Hay que normalizar porque interpola el ráster*/
    float cosGamma = cos(spotAngle * M_PI / 180.0);
    float spotFactor = pow(max( dot(-l,d), 0.0), sf);

    if (dot(-l, d) < cosGamma) { spotFactor = 0.0; }
    vec4 normalBM = 2 * ( texture ( muestreadorNormal, entrada.cTexturaV ) - 0.5 );     /*Conversión de color a normal*/
    vec3 n = normalize( normalBM.rgb );
    vec3 v = normalize( -entrada.posicionTg );
    vec3 r = reflect( -l, n );

    vec3 diffuse =(Id * colorDePartida * max( dot(l,n), 0.0));
    vec3 specular = (Is * Ks * pow( max( dot(r,v), 0.0), brillo));
    return spotFactor * (diffuse + specular);
}



void main ()
{
    vec3 colorElegido = uniformEleccionColor();
    colorFragmento = vec4(colorMallaOLuz(colorElegido), 1.0);
}
```

_NOTA: Los puntos suspensivos en la implementación denotan lo que no ha cambiado respecto al shader de la práctica 9._

_NOTA 2: Se ha añadido para el foco (también en la práctica 9) la atenuación del factor `s` sobre `spotFactor` para generar
focos más realistas._

Un apunte interesante es la necesidad de **normalizar los datos de entrada del vertex shader**. Como el rasterizador
interpola los datos que sacábamos del vertex shader, ahora puede ser necesario normalizar (pues, esa interpolación
no tiene por qué dar vectores de módulo 1).

### Gestión de subrutinas en las luces

En el Renderer (tras aplicar cambios como en prácticas anteriores para que este nuevo shader gestione subrutinas), se
ha añadido un nuevo modo de visualización: `ModoVisualizacion::MODELOS_CON_TEXTURA_Y_NM`.

Así, en caso de que este sea el modo elegido, el modelo tenga textura de color y el modelo tenga mapa de normales, entonces
se activa una variable `tenerEnCuentaNormalMapping`. Esta, se transfiere ahora al método con el que las luces elegían
la subrutina que debían escoger: `aplicarLuz()`.

Por ejemplo, en el caso de la luz puntual, ahora su método aplicarLuz() se ve así:

```c++
    std::string LuzPuntual_Aplicador::aplicarLuz(const PropiedadesLuz &p, ShaderProgram &sp, glm::mat4 matrizV, bool tenerEnCuentaNormalMapping) {
        std::string nombreSubrutina = "luzPuntual";
        if (tenerEnCuentaNormalMapping) nombreSubrutina = "luzPuntualNM";
        asignarPropiedadesAShader(p, sp, matrizV);
        return nombreSubrutina;
    }
```

_NOTA: `tenerEnCuentaNormalMapping` solo se activa en Renderer si el shader elegido es `pag10nm`._

### Cambios en los uniforms asignados

Como es ahora el vertex shader quien debe recibir los elementos para calcular la iluminación (como hemos visto anteriormente),
se deben asignar estos uniforms. Comencemos con las luces y su método `asignarPropiedadesAShader`.

```c++
    void asignarPropiedadesAShader(const PropiedadesLuz &p, ShaderProgram &sp, glm::mat4 matrizV) {

        //Posiciones de uniforms anteriores...
        GLint lightPosVertexShader_asignar = glGetUniformLocation(sp.id_sp(), "luzPosVertex");
        GLint lightDirVertexShader_asignar = glGetUniformLocation(sp.id_sp(), "luzDirVertex");

        
        //Gestión de uniforms anteriores...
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
```

Puede observarse cómo resulta primordialmente importante pasar la posición de la luz **al espacio de visión**. Se hace
así (al igual que en el fragment shader) para hacerlo una sola vez (no en todas las ejecuciones del shader para una
misma luz).

También es necesario normalizar la dirección de la luz y multiplicar dicho vector por la matriz de visión.

_NOTA: Como en el fragment shader se siguen teniendo los uniforms lumínicos de la práctica 9 (posición y dirección de la luz), 
es importante que **el nombre de estos uniforms sea diferente** para distinguir entre vertex y fragment._  

Por otro lado, el modelo ahora no solo debe asignar los datos de textura para el muestreador de textura de color, sino
también para el muestreador que se ha creado para el mapa de normales.

Se ha optado por refactorizar lo que se tenía y hacer que el Renderer sea quien llama por separado a la asignación
de uniforms de material, textura y mapa de normales:

```c++
    void Renderer::controlar_uniforms_modelo(Modelo* modelo_usado) const {
        
        ...
        
        //---------------------------------------------
        //              PAG 08, 09 y 10NM
        //---------------------------------------------
        if (modelo_usado->getShaderModelo()->nombre_shader() == "pag08" |
            modelo_usado->getShaderModelo()->nombre_shader() == "pag09" |
            modelo_usado->getShaderModelo()->nombre_shader() == "pag10nm") {

            if (!(_modoVisualizacion == ModoVisualizacion::MODELOS_ALAMBRE
                  || (_luces.empty() && _modoVisualizacion != ModoVisualizacion::MODELOS_ALAMBRE))) {

                // (gestión de material)
                modelo_usado->asignar_uniforms_material();
                modelo_usado->asignar_uniforms_textura();
                modelo_usado->asignar_uniforms_textura_normal_mapping();
                  }
            }
        
        ...
    }

```

Veamos cómo está implementado el método `asignar_uniforms_textura_normal_mapping()`:

```c++
    void Modelo::asignar_uniforms_textura_normal_mapping() {
        if (tieneTexturaNormalMapping()) {
            GLint posicion = glGetUniformLocation ( _shader_modelo.id_sp(), "muestreadorNormal" );
            if (posicion != -1) {
                glUniform1i ( posicion, 1 ); //Le dice al muestreador que lea la unidad de textura 1

                glActiveTexture ( GL_TEXTURE1 );
                glBindTexture ( GL_TEXTURE_2D, _normalMapping->_idTextura );  //Pongo como textura 1, el id de la textura
            }
        }
    }
```

_NOTA: se puede observar que aunque entre aquí el shader 08 o 09 (que no tienen estos uniforms), al dar la posición -1
no se realiza nada (igual que si el modelo no tiene un mapa de normales asociado)._


### Modificación y adición de ventanas.

Para poder visualizar modelos con Normal Mapping, se debe poder seleccionar en la `VentanaVisualizModelos` un nuevo modo
que sea `Normal Mapping + Textura`. Este modo mostrará el modelo utilizando mapas de normales si se dan las condiciones
definidas anteriormente: que tenga una textura de color, que el shader que use el modelo sea el `pag10nm`, y que tenga
un mapa de normales asociado. Esto último se hará con una nueva ventana que se presentará posteriormente.

De esta manera, en la `VentanaVisualizModelos` se ha añadido la capacidad de añadir la nueva opción (que internamente
es la opción 3):

```c++
    void VentanaVisualizModelos::dibujar() {
        
        //...

        if (ImGui::Begin("Modo de visualización", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            
            //...

            int modoVisualizacion = 0; // NM = 3, TEXTURA = 2, RELLENOS = 1, ALAMBRE = 0

            _renderer_listener->wakeUp(TipoVentana::V_Visualizacion_Modelos, true, &modoVisualizacion);

            ImGui::Text("Modo de visualización de los modelos");
            ImGui::Spacing();

            if (ImGui::RadioButton("Alambre", &modoVisualizacion, 0)) {
                _renderer_listener->wakeUp(TipoVentana::V_Visualizacion_Modelos, false, &modoVisualizacion);
            }

            //Rellenos = 1...
            
            //Textura = 2...

            if (ImGui::RadioButton("Textura + Normal Mapping", &modoVisualizacion, 3)) {
                _renderer_listener->wakeUp(TipoVentana::V_Visualizacion_Modelos, false, &modoVisualizacion);
            }
        }

        // Si la ventana no está desplegada, Begin devuelve false
        ImGui::End();
    }
```

_NOTA: me salto el proceso por el que el renderer entrega y cambia el modo seleccionado con el patrón observador ya que
se ha definido varias veces a lo largo de este documento._

Por otro lado, se ha añadido una nueva ventana (`VentanaGestionTexturasNM`) que permite gestionar los mapas de normales. 
Para ello, se ha copiado la ventana que ya se tenía para gestionar las texturas (no se ha usado la misma ventana porque 
hay algunas diferencias).

De esta forma, se han hecho algunos cambios que, de hecho, se han añadido también a la ventana de texturas que se tenía ya 
implementada. Estos cambios pueden observarse fácilmente en el código. Para no llenar este documento de más implementación
sobre las ventanas, enumero aquí los que son:

- Ahora la ventana de texturas y mapa de normales se muestra según el modo de visualización elegido.
  - Para ello, piden al `Renderer` antes saber qué modo de visualización se encuentra activo.
  - En el `ModoVisualizacion::MODELOS_CON_TEXTURA` se muestra la ventana de gestión de texturas.
  - En el `ModoVisualizacion::MODELOS_CON_TEXTURA_Y_NM` se muestra la ventana de gestión de texturas y de mapas de normales.
  - En el resto de modos, no se muestra ninguna de las dos.
- En el caso de la ventana de mapa de normales, se tiene un vector en `Renderer` que se va gestionando mediante el
patrón observador. También se gestiona con este la asignación del mapa a los modelos.
- Se han modificado los textos que describen las acciones (para que hagan referencia a los mapas de normales).



### Diagrama de clases

Respecto al diagrama de clases en esta etapa no se tienen grandes cambios ya que los mapas de normales son un objeto de tipo
`Textura`. Sin embargo, los cambios más destacables respecto al diagrama anterior se muestran a continuación:

```mermaid
classDiagram
  namespace PAG {

    class Renderer {
      Implementa llamadas de OpenGL
    }

    class GUI {
      Usa la biblioteca ImGui
    }

    class Ventanas {
      <<abstracta>>
    }

    class VentanasAnteriores {
      Ventanas de anteriores diagramas
    }

    class VentanaVisualizModelos {
      Permite modo visualización NORMAL MAPPING + TEXTURA
    }

    class VentanaGestionTexturasNM {
      Ventana que añade, borra y asigna texturas
    }

    class Listener {
      +virtual void wakeUp ( TipoVentana t, bool ventana_pidiendo ... ) = 0;
    }

    class ShaderProgram{
      Gestiona la carga de Shaders
    }

    class Camara{
      Gestiona la matriz de visión y proyección
    }

    class Modelo{
      Textura* _normalMapping = nullptr;

      void asignarTexturaNormalMapping(Textura *normalMapping);
      void asignar_uniforms_textura_normal_mapping();
      bool tieneTexturaNormalMapping();
      Textura *obtenerTexturaNormalMapping();
      void eliminarTexturaNormalMapping();
    }

    class Luz {
      Patrón estrategia
    }


    class Textura{
      Textura de color del modelo
    }

    class lodepng{
      Cargador de textura
    }
  }

  class main {
    Módulo main.cpp que lleva GLFW
  }

  Ventanas --> "0..1" Listener : almacena

  Ventanas <|-- VentanasAnteriores
  Ventanas <|-- VentanaVisualizModelos
  Ventanas <|-- VentanaGestionTexturasNM

  GUI "1" --> "0..*" Ventanas : dibuja

  main --> Renderer : usa getInstancia()
  main --> GUI : usa getInstancia()
  Renderer --|> Listener : implementa wakeUp()
  Modelo --> ShaderProgram
  Renderer --> Camara
  Renderer "1" --> "0..*" Modelo
  Renderer "1" --> "0..*" Luz
  Renderer "1" --> "0..*" Textura : _texturas
  Renderer "1" --> "0..*" Textura : _mapasNormales
  Textura --> lodepng
```


## Práctica 10 - Parte 2: Sombras Proyectadas

Para mostrar cómo se han desarrollado sombras proyectadas, se ha optado por dividir la implementación en los siguientes 
pasos progresivos:

- Definición de mapa de sombras en las luces direccionales y focos de luz.
- Shader para calcular los mapas de sombra.
- Conexión de mapa de sombra de cada luz con un FBO.
- Proceso de renderizado con nuevo FBO y restauración al _FrameBuffer_ por defecto.
- Shader capaz de sombrear a partir de un mapa de sombras.



### Definición de mapa de sombras en las luces direccionales y focos de luz.

A partir de las luces que tenemos (ambiental, puntual, direccional y foco de luz), con sus respectivas estrategias, solo
se debe implementar la capacidad de realizar cámaras virtuales y texturas de mapa de sombra a la luz direccional y al foco de luz.

Por diseño, para no tener conflictos en el futuro con el tipo de luz, se han añadido a la clase `Luz` dos punteros que
serán nulos por defecto: `mVP` y `_idTexturaMapaSombras`. Así, si una luz no cuenta con estos puntero asignados, no es 
elegible para sombrear.

```c++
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
    
        //Métodos...
```

Como se mostraba en anteriores prácticas, las luces implementan un **patrón estrategia**. Por tanto, se ha optado por
definir un nuevo método llamado `crearMapaSombras` en los diferentes aplicadores de luz (`AplicadorLuz`). Esto queda
tal que así:

```c++
    class AplicadorLuz {
    public:
        AplicadorLuz () = default;
        virtual ~AplicadorLuz() = default;
        virtual std::string aplicarLuz(const PropiedadesLuz& p,ShaderProgram& sp, glm::mat4 matrizV, bool normalMapping) = 0;

        //Solo lo van a sustituir las luces direccionales y el foco de luz (el resto no hacen nada cuando vienen aquí)
        virtual void crearMapaSombras(Luz* luz, GLsizei anchoMS, GLsizei altoMS) {}
    };
```

Como se puede ver, el método `crearMapaSombras` no tiene una implementación por defecto. Será responsabilidad de la luz
direccional y del foco de luz sobre-escribir este método.

Antes de pasar a la implementación de este método en la luz direccional y el foco, se ha de ver cómo se conecta este
método en la clase `Luz`.

```c++
    void Luz::crearMapaSombras(GLsizei anchoMS, GLsizei altoMS) {
        _aplicadores[static_cast<int>(_tipoLuz)]->crearMapaSombras(this, anchoMS, altoMS);
    }
```

Observamos que se hace lo mismo que hacíamos con el método `aplicarLuz` según el aplicador, para elegir la implementación
adecuada.

De esta manera, como ya se ha dicho, para la luz puntual y ambiental, simplemente no se hace nada. En la direccional y 
en el foco de luz, los métodos lucen así para cada aplicador:

```c++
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
```

En primera instancia, me parecía conveniente gestionar un caso (que no considero extraño) en el que si la luz direccional
o el foco de luz están mirando hacia abajo o hacia arriba **se tiene el mismo conflicto que con la cámara**. La solución
impuesta es la misma: usar el eje Z.

Después, tras calcular la matriz de visión y proyección tal y como se detalla en el guión de prácticas, se asigna el
puntero de la matriz `mVP` y el de la textura del mapa de sombras `_idTexturaMapaSombras` por primera vez.

La matriz puede cambiar cuando se mueva la luz. Sin embargo, en cuanto a la creación de la textura, solo debe hacerse
la primera vez. Posteriormente, se reutilizará esta textura.

_NOTA: No se han contemplado cambios en el tamaño del mapa de texturas en plena ejecución, por tanto, es posible reutilizar
la textura del mapa de sombras sin problema._

El método para crear la textura del mapa de sombras es realmente simple ya que sigue la implementación del guión:

```c++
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
```


### Shader para calcular los mapas de sombra.

Una vez establecidos estos métodos, se necesitan unos shaders que rellenen la textura recien creada con la "perspectiva"
que tiene la luz sobre la escena (para crear el mapa de profundidades para las sombras).

Estos shaders toman el nombre de `pag10crearMapaSombra` y **NO DEBEN SER USADOS EN EL RENDERING TRADICIONAL** ya que
ni tan siquiera se emitiría color (ya que el objetivo es rellenar el buffer de profundidad del FBO que posteriormente
se creará). La implementación de estos shaders es la siguiente:

**Vertex Shader**

```glsl
#version 410

layout (location = 0) in vec3 vertice;

uniform mat4 matrizModVisProy;

void main ()
{
    gl_Position = matrizModVisProy * vec4 ( vertice, 1 );
}
```

**Fragment Shader**

```glsl
#version 410
void main ()
{ }
```

De esta manera, se verá cómo el nuevo FBO a partir de estos shaders genera el mapa de sombras de cada luz y lo introduce
en el mapa de sombras de dicha luz.

### Conexión de mapa de sombra de cada luz con un FBO.

En la clase `Renderer` se ha creado un nuevo FBO (independiente del que usa para refrescar) que permitirá generar los
mapas de sombras e introducirlos en la textura que se le conecte (en este caso, la de cada luz).

Para esto, es necesario que al iniciar OpenGL se añadan la sentencia que permite crear el FBO.

```c++
    void Renderer::inicializarOpenGL() {
        _fboSombras = 0;
        glGenFramebuffers ( 1, &_fboSombras );
        
        //Resto de parámetros globales al iniciar OpenGL
    }
```

Así, para que cada luz "use" este FBO "para que pinte su textura", se ha implementado el siguiente método en `Renderer`:

```c++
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
```

Se puede observar cómo se asocia la textura al FBO indicando que se asocia al `GL_DEPTH_ATTACHMENT` (es decir, al buffer de 
profundidad). Esto se hace así por el hecho de que el mapa de sombras es un mapa de profundidad. Además, si observamos
el shader de la sección anterior, no se tiene tan siquiera color.

De esta forma, una vez se ha asociado el FBO a la textura de una luz en específico, es hora de "pintar el mapa de sombras
en la luz concreta".

### Proceso de renderizado con nuevo FBO y restauración al _FrameBuffer_ por defecto.

Para usar el FBO que genera mapas de sombras, no podemos usar los parámetros globales que tiene OpenGL en el proyecto.
Deben ser cambiados y luego volver a la configuración que se tenía. Con este propósito se implementa `renderizarMapaSombrasLuz()`.

```c++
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
```

Se observa que se usa el shader `pag10crearMapaSombra` (definido hace 2 secciones) para hacer este render. 

Posteriormente se asigna a la unidad de textura 0 la textura de la luz tal y como viene en el guión de prácticas. En lo
personal creo que esto no tiene sentido ya que no hay ningún muestreador en el shader y además ya está asignada la textura
al FBO anteriormente. He probado a ponerlo y quitarlo y el efecto es el mismo.

Después viene lo importante. Se limpia el buffer de profundidad (que es el que usa este FBO), se establecen las dimensiones
de este FBO (iguales a las que tenga la textura), se cambia el test de profundidad y se eliminan las caras delanteras para
eliminar el "shadow acné".

Posteriormente, se renderiza por cada modelo la luz en concreto con la que estamos trabajando. Es importante componer
la matriz `MVP` pero con la visión y proyección de la luz (ya que nos interesa su cámara virtual).

Por último, tras terminar de pintar la luz, el `_idTexturaMapaSombras` ya hará referencia al mapa de sombras que genera
la luz que lo contiene. Este ya codifica las profundidades (entre 0 y 1) de cada píxel más cercano desde la perspectiva
de la luz (con su cámara virtual).

Por tanto, solo queda deshacer los cambios que se han realizado en las variables globales
de OpenGL. Esto lo hace el método `devolverFrameBuffer()`:

```c++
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
```

Este método se ha puesto por separado para que (en el bucle principal), si hay una excepción pueda volverse en cualquier
momento a los parámetros originales. El bucle principal (representado por el método `refrescar`) luce así:

```c++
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
                    devolverFrameBuffer();      // <--- Si hay excepción (o al final) siempre volvemos a parámetros originales
                }
            }
            _esNecesarioRecalcularShaderMaps = false;
        }

        //glClearColor(_colorFondo[0], _colorFondo[1], _colorFondo[2], _colorFondo[3]) ...
        //Pintado como hasta ahora de modelos y luces...
    }
```

La variable `_esNecesarioRecalcularShaderMaps` se ha puesto para activarla cuando se añaden/borran modelos y luces o 
se transforman. De esta forma, es más fácil de controlarlo.

Por último, ya solo queda definir el shader que utilizarán los modelos para tener en cuenta los mapas de sombras.

### Shader capaz de sombrear a partir de un mapa de sombras.

Para dibujar las sombras a la hora de pintar los píxeles de la escena, se han de establecer los siguientes shaders (parten
de los de la práctica 9 y su nombre es `pag10sh`):

**Vertex Shader**

```glsl
#version 410

/* Entradas */
layout (location = 0) in vec3 vPosicion;
layout (location = 1) in vec3 vNormal;
layout (location = 2) in vec2 cTextura;

/* Uniforms */
/* Matriz de modelado trasformación y visión */
uniform mat4 matrizMVP;
uniform mat4 mModelView;
uniform mat4 matrizMVit;
uniform mat4 matrizSombras;                 /*Adición de matriz de sombras*/

/* Salidas */
/* Normal y posición de cada vértice */

out salidaVS
{
 vec3 posicionV;
 vec3 normalV;
 vec2 cTexturaV;
 vec4 coordenadasSombra;
} salida;

void main ()
{
    salida.normalV = vec3 ( matrizMVit * vec4 ( vNormal, 0 ) );
    salida.posicionV = vec3(mModelView * vec4(vPosicion, 1.0));
    salida.cTexturaV = cTextura;
    salida.coordenadasSombra = matrizSombras * vec4 ( vPosicion, 1 );
    gl_Position = matrizMVP * vec4 ( vPosicion, 1 );
}
```

En este shader se ha definirá una nueva matriz de sombras que permitirá saber dónde se situa el vértice respecto a la
textura del mapa de sombras correspondiente. La idea es que, entre (0, 1) para todas las coordenadas, se establezca "donde cae" 
el vértice en el mapa de sombras, siendo Z la que acabe determinando (según el valor de la coordenada en el mapa de sombras) 
si el vértice está en sombra o no.

Esta matriz se compone (tal y como se ha visto en teoría así):

```c++
      glm::mat4 matrizSombras = glm::scale ( glm::vec3 ( .5, .5, .5 ) );
      matrizSombras[3][0] = matrizSombras[3][1] = matrizSombras[3][2] = 0.5;
      matrizSombras = matrizSombras * *luz->mVP * modelo_usado->getMatrizModelado();
```

Así, se puede saber dónde está el vértice respecto a la luz y normalizar entre 0 y 1 sus coordenadas (X, Y, Z).

**Fragment Shader**

```glsl
#version 410
const float M_PI = 3.14159265358979;

/* Entradas */
in salidaVS
{
 vec3 posicionV;
 vec3 normalV;
 vec2 cTexturaV;
 vec4 coordenadasSombra;
} entrada;

/* Uniforms de material */
uniform vec3 Ka;
uniform vec3 Kd;
uniform vec3 Ks;
uniform float brillo;

/* Uniforms de luces */
uniform vec3 Ia;
uniform vec3 Id;
uniform vec3 Is;
uniform vec3 lightPosition;
uniform vec3 lightDirection;
uniform float spotAngle;
uniform float sf;

/*Uniforms de textura*/
uniform sampler2D muestreadorTextura;
uniform sampler2DShadow muestreadorSombra;          /* MAPA DE SOMBRAS */


/* Salidas */
out vec4 colorFragmento;

/* SUBRUTINA DE TEXTURA */
/* ¿La componente difusa ha de ser del material o de la textura?*/
subroutine vec3 elegirColor();
subroutine uniform elegirColor uniformEleccionColor;


/* Aquí se toma la componente difusa del material*/
subroutine ( elegirColor )
vec3 colorMaterial ()
{
    return Kd;
}


/* Aquí se toma la textura como componente difuso*/
subroutine ( elegirColor )
vec3 colorTextura ()
{
    return texture ( muestreadorTextura, entrada.cTexturaV ).rgb ;
}



/* SUBRUTINA DE ILUMINACIÓN*/
subroutine vec3 fCalcularColor(vec3 colorDePartida, float enSombra);
subroutine uniform fCalcularColor colorMallaOLuz;

/* Subrutina para asignar color de malla o sin luz (negro por defecto)*/
subroutine ( fCalcularColor )
vec3 colorFijo (vec3 colorDePartida, float enSombra)
{
    return vec3 (0, 0, 0);
}


/* Subrutina para asignar color ambiental al modelo*/
subroutine ( fCalcularColor )
vec3 luzAmbiental(vec3 colorDePartida, float enSombra) {
    vec3 ambient = (Ia * colorDePartida);
    return ambient;
}


/* Subrutina para una luz puntual*/
subroutine ( fCalcularColor )
vec3 luzPuntual(vec3 colorDePartida, float enSombra) {
    vec3 n = normalize( entrada.normalV );

    vec3 l = normalize( lightPosition-entrada.posicionV );
    vec3 v = normalize( -entrada.posicionV );
    vec3 r = reflect( -l, n );

    vec3 diffuse =(Id * colorDePartida * max( dot(l,n), 0.0));
    vec3 specular;

    specular = (Is * Ks * pow( max( dot(r,v), 0.0), brillo));
    return diffuse + specular;
}

/* Subrutina para una luz direccional*/
subroutine ( fCalcularColor )
vec3 luzDireccional(vec3 colorDePartida, float enSombra) {
    vec3 n = normalize( entrada.normalV );

    vec3 l = -lightDirection;
    vec3 v = normalize( -entrada.posicionV );
    vec3 r = reflect( -l, n );

    vec3 diffuse =(Id * colorDePartida * max( dot(l,n), 0.0));
    vec3 specular;

    specular = (Is * Ks * pow( max( dot(r,v), 0.0), brillo));
    return enSombra * (diffuse + specular);
}

/* Subrutina para un foco de luz*/
subroutine ( fCalcularColor )
vec3 focoLuz(vec3 colorDePartida, float enSombra) {
    vec3 l = normalize( lightPosition-entrada.posicionV );
    vec3 d = lightDirection;
    float cosGamma = cos(spotAngle * M_PI / 180.0);
    float spotFactor = pow(max( dot(-l,d), 0.0), sf);

    if (dot(-l, d) < cosGamma) { spotFactor = 0.0; }
    vec3 n = normalize( entrada.normalV );
    vec3 v = normalize( -entrada.posicionV );
    vec3 r = reflect( -l, n );

    vec3 diffuse =(Id * colorDePartida * max( dot(l,n), 0.0));
    vec3 specular = (Is * Ks * pow( max( dot(r,v), 0.0), brillo));
    return enSombra * (spotFactor * (diffuse + specular));
}



void main ()
{
    float enSombra = textureProj(muestreadorSombra, entrada.coordenadasSombra);

    vec3 colorElegido = uniformEleccionColor();
    colorFragmento = vec4(colorMallaOLuz(colorElegido, enSombra), 1.0);
}

```

Este shader es idéntico al de la práctica 9 salvo por la adición de un nuevo parámetro a la subrutina de iluminación (`enSombra`).

Este parámetro vale 0 o 1 según si el fragmento está "detrás" de algo o no. Para lograr esto, se introduce aquí el 
`muestradorSombra`, que es de tipo `sampler2DShadow` y contiene el mapa de sombras de una luz direccional o foco.

Por tanto, con las coordenadas de sombra interpoladas por el rasterizador a partir del vertex shader, `textureProj` devuelve
si se encuentra en sombra o no el píxel a pintar. En caso de ser 0, la iluminación difusa y especular que genera la luz será 0.

Para asignar los uniforms, se ha creado un método dedicado en `Renderer`: `gestionarUniformsSombras()`:

```c++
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
```

De esta manera, finalmente el método `refrescar()` tiene el siguiente aspecto:

```c++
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
```

_No realizo un nuevo diagrama de clases ya que nada ha cambiado respecto al que se podía observar en la [Práctica 10 - Parte 1: Normal Mapping](#práctica-10---parte-1-normal-mapping)._


## Puesta en marcha de una escena

Para lanzar una escena de manera sencilla, basta con realizar los siguientes pasos en orden:

1. Añadir objeto en ventana `Cargador de Modelo y Shader`.
   - Puede elegirse algún modelo desde la carpeta _`/modelos`_.
   - Importante introducir el nombre de algún shader descrito en la carpeta _`/shaders`_.
   - OJO: el shader `pag10crearMapaSombra` no dará imagen ya que está diseñado para que una luz genere un mapa de sombras
desde su posición (esto se explica en la [Práctica 10 - Parte 2: Sombras Proyectadas](#práctica-10---parte-2-sombras-proyectadas)).
   - Para este ejemplo, se supondrá el shader `pag09` que establece luces, materiales y texturas.
3. El modelo aparecerá en un lugar aleatorio (cercano), por lo que puede ser necesario mover la cámara en la ventana
`Manejador de cámara`. Se recomienda realizar el movimiento `Dolly` (que con el click derecho del ratón mueve la cámara
en los ejes X, Z).
4. Se observará el modelo en negro. Para visualizarlo con color, se ha de crear en `Gestión de materiales` un material.
   - Con poner una componente difusa (kd) ya es suficiente para que el modelo tenga un color base.
   - En la pestaña `Asignar` deberá seleccionarse el material recién creado y asignarlo al modelo importado previamente.
5. El modelo seguirá viéndose negro ya que no tiene ninguna luz. Puede crearse una desde `Gestión de luces`. Será
esencial situar la luz con parámetros correctos. Por ejemplo, si se trata de una puntual, su posición deberá colocarse
adecuadamente.
6. Para añadir texturas (u otros efectos más avanzados fruto de shaders como el de Normal Mapping (`pag10nm`)), se ha 
de cambiar el **modo de visualización** en la ventana `Modo de visualización`. 
- Si se selecciona `Textura`, aparece la ventana para gestionar texturas: `Gestion de texturas`.
- Puede seleccionarse una de la carpeta _`/texturas`_.
- En la pestaña `Asignar` podrá añadirse la textura al modelo que se importó previamente.

Para shaders más complejos (los de la práctica 10), basta con elegir el correspondiente al Normal Mapping (`pag10nm`) o 
a las sombras proyectadas (`pag10sh`) a la hora de crear el modelo.


