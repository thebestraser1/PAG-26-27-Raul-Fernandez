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