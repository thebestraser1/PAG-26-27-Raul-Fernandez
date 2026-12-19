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