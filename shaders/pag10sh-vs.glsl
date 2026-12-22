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