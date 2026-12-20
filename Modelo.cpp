//
// Created by rferr on 14/10/2026.
//

#include "Modelo.h"


namespace PAG {

    /**
     * Constructor desde el directorio indicado del modelo
     */
    PAG::Modelo::Modelo(const std::string& nombreModelo, const char *rutaOBJ, const std::string &rutaShader, glm::vec3 posicion)
        : _posicion(posicion), _nombreModelo(nombreModelo){

        if (!cargar_shader_program(rutaShader)) {
            throw std::runtime_error("No se pudo cargar el shader: " + rutaShader);
        }
        if (!cargar_modelo(rutaOBJ)) {
            throw std::runtime_error(std::string("No se pudo cargar el modelo: ") + rutaOBJ);
        }
    }

    Modelo::~Modelo() {
        //Liberamos recursos del modelo
        if (idVBO_posiciones != 0) {
            glDeleteBuffers(1, &idVBO_posiciones);
        }
        if (idVBO_normales != 0) {
            glDeleteBuffers(1, &idVBO_normales);
        }
        if (idIBO != 0) {
            glDeleteBuffers(1, &idIBO);
        }
        if (idVAO != 0) {
            glDeleteVertexArrays(1, &idVAO);
        }

        delete _material;
        _material = nullptr;

        delete _textura;
        _textura = nullptr;

        delete _normalMapping;
        _normalMapping = nullptr;
    }

    /**
     * Cargar shaderProgram desde un directorio (lo usará el constructor)
     */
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


    /**
     * Cargar modelo desde un directorio (lo usará el constructor)
     */
    bool PAG::Modelo::cargar_modelo(std::string ruta)
    {
        //Cargamos ficheros de shaders (vértices y fragmento)
        Assimp::Importer importador;
        const aiScene *escena = importador.ReadFile(ruta, aiProcess_JoinIdenticalVertices | aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_CalcTangentSpace);

        if(!escena || escena->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !escena->mRootNode)
        {
            std::cout << "ERROR::ASSIMP::" << importador.GetErrorString() << std::endl;
            return false;
        }
        _directorio = ruta.substr(0, ruta.find_last_of('/'));

        procesarMalla(*escena->mMeshes);
        return true;
    }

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


    /**
     * Función para crear el VAO para el modelo a renderizar. Lo hace con VBO NO ENTRELAZADO
     */
    void PAG::Modelo::creaVAO() {

        //Generación y activación del VAO
        glGenVertexArrays(1, &idVAO);
        glBindVertexArray(idVAO);

        //Datos de posiciones (location = 0)
        glGenBuffers(1, &idVBO_posiciones);
        glBindBuffer(GL_ARRAY_BUFFER, idVBO_posiciones);
        glEnableVertexAttribArray(0); //Colocamos posición de vértices como atributo 0
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
        glBufferData(GL_ARRAY_BUFFER, _vertices.size() * sizeof(glm::vec3), _vertices.data(), GL_STATIC_DRAW);

        //Datos de color (location = 1)
        glGenBuffers(1, &idVBO_normales);
        glBindBuffer(GL_ARRAY_BUFFER, idVBO_normales);
        glEnableVertexAttribArray(1); //Colocamos color de vértices como atributo 1
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
        glBufferData(GL_ARRAY_BUFFER, _normales.size() * sizeof(glm::vec3), _normales.data(), GL_STATIC_DRAW);

        //Datos de textura (location = 2)
        glGenBuffers ( 1, &idVBO_textura );
        glBindBuffer ( GL_ARRAY_BUFFER, idVBO_textura );
        glEnableVertexAttribArray ( 2 ); //Colocamos las coordenadas de textura como atributo 2
        glVertexAttribPointer ( 2, 2, GL_FLOAT, GL_FALSE, sizeof ( glm::vec2 ), nullptr );
        glBufferData ( GL_ARRAY_BUFFER, _coordenadasT.size () * sizeof ( glm::vec2 ), _coordenadasT.data (), GL_STATIC_DRAW );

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


    ShaderProgram *Modelo::getShaderModelo() {
        return &_shader_modelo;
    }


    glm::mat4 Modelo::getMatrizModelado() const {
        return matrizModelado;
    }


    /**
     * Función para dibujar el VAO del modelo (cuando el Renderer lo necesite)
     */
    void Modelo::Dibujar() {
        glBindVertexArray(idVAO);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, idIBO);
        glDrawElements(GL_TRIANGLES, _indices.size(), GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);
    }


    /**
     * Función para aplicar matriz de transformación a los vértices y normales
     */
    void Modelo::aplicarTransformacion(TipoAccionModelo tipo_transformacion, const glm::mat4 &transformacion) {

        //TRANSFORMACIÓN GENERAL DEL MODELO

        // Se acumulan las transformaciones en la matriz de modelado del modelo (hago lo de la posición para que las
        // rotaciones se hagan sobre sí mismas respecto a la posición inicial del modelo
        matrizModelado = matrizModelado * glm::translate(glm::mat4(1.0f), _posicion) * transformacion * glm::translate(glm::mat4(1.0f), -_posicion);
    }


    /**
     * Función para asignar un material al modelo
     */
    void Modelo::asignarMaterial(Material* textura) {
        _material = textura;
    }

    /**
     * Función para eliminar el material del modelo
     */
    void Modelo::eliminarMaterial() {
        _material = nullptr;
    }

    Material* Modelo::obtenerMaterial() const {
        return _material;
    }

    /**
     * Función para obtener el material del modelo
     */
    void Modelo::asignar_uniforms_material() const {

        Material* materialModelo = _material;
        bool hayQueBorrarMaterial = false;

        if (materialModelo == nullptr) {
            hayQueBorrarMaterial = true;
            materialModelo = new Material("default", {0,0,0}, {0,0,0}, {0,0,0}, 1);
        }

        GLint Ka_asignar = glGetUniformLocation(_shader_modelo.id_sp(), "Ka");
        GLint Kd_asignar = glGetUniformLocation(_shader_modelo.id_sp(), "Kd");
        GLint Ks_asignar = glGetUniformLocation(_shader_modelo.id_sp(), "Ks");
        GLint brillo_asignar = glGetUniformLocation(_shader_modelo.id_sp(), "brillo");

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

        if (hayQueBorrarMaterial) {
            delete materialModelo;
            materialModelo = nullptr;
        }
    }

    /**
     * Función para asignar la textura
     * @param textura
     */
    void Modelo::asignarTextura(Textura* textura) {
        _textura = textura;
    }

    /**
     * Asignar uniform (sampler) para dibujar la textura (si el shader tiene muestreador)
     */
    void Modelo::asignar_uniforms_textura() {
        if (tieneTextura()) {
            GLint posicion = glGetUniformLocation ( _shader_modelo.id_sp(), "muestreadorTextura" );
            if (posicion != -1) {
                glUniform1i ( posicion, 0 ); //Le dice al muestreador que lea la unidad de textura 0

                glActiveTexture ( GL_TEXTURE0 );
                glBindTexture ( GL_TEXTURE_2D, _textura->_idTextura );  //Pongo como textura 0, el id de la textura
            }
        }
    }

    /**
     * Función para asignar la textura
     * @param textura
     */
    void Modelo::asignarTexturaNormalMapping(Textura* textura) {
        _normalMapping = textura;
    }

    /**
     * Asignar uniform (sampler) para dibujar la textura de normal mapping (si el shader tiene muestreador)
     */
    void Modelo::asignar_uniforms_textura_normal_mapping() {
        if (tieneTexturaNormalMapping()) {
            GLint posicion = glGetUniformLocation ( _shader_modelo.id_sp(), "muestreadorNormal" );
            if (posicion != -1) {
                glUniform1i ( posicion, 1 ); //Le dice al muestreador que lea la unidad de textura 0

                glActiveTexture ( GL_TEXTURE1 );
                glBindTexture ( GL_TEXTURE_2D, _normalMapping->_idTextura );  //Pongo como textura 0, el id de la textura
            }
        }
    }

    /**
     * Función para saber si el modelo tiene una textura asociada (y sobre eso pintarla)
     */
    bool Modelo::tieneTextura() {
        return _textura != nullptr;
    }

    /**
     * Función para saber si el modelo tiene una textura de normal mapping asociada
     */
    bool Modelo::tieneTexturaNormalMapping() {
        return _normalMapping != nullptr;
    }

    /**
     * Función para devolver textura
     */
    Textura* Modelo::obtenerTextura() {
        return _textura;
    }

    /**
     * Función para devolver textura de normal mapping
     */
    Textura* Modelo::obtenerTexturaNormalMapping() {
        return _normalMapping;
    }

    /**
     * Función para eliminar la asignación de textura que tiene el modelo (no elimina la textura)
     */
    void Modelo::eliminarTextura() {
        _textura = nullptr;
    }

    /**
     * Función para eliminar la asignación de texturaNM que tiene el modelo (no elimina la textura)
     */
    void Modelo::eliminarTexturaNormalMapping() {
        _normalMapping = nullptr;
    }


} // PAG