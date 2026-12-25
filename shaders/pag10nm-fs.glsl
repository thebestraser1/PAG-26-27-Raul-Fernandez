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
uniform sampler2D muestreadorNormal;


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
    vec3 specular = (Is * Ks * pow( max( dot(r,v), 0.0), brillo));
    return diffuse + specular;
}

/* Subrutina para una luz direccional*/
subroutine ( fCalcularColor )
vec3 luzDireccional(vec3 colorDePartida) {
    vec3 n = normalize( entrada.normalV );

    vec3 l = -lightDirection;
    vec3 v = normalize( -entrada.posicionV );
    vec3 r = reflect( -l, n );

    vec3 diffuse = (Id * colorDePartida * max( dot(l,n), 0.0));
    vec3 specular = (Is * Ks * pow( max( dot(r,v), 0.0), brillo));
    return diffuse + specular;
}

/* Subrutina para un foco de luz*/
subroutine ( fCalcularColor )
vec3 focoLuz(vec3 colorDePartida) {
    vec3 l = normalize( lightPosition-entrada.posicionV );
    vec3 d = lightDirection;
    float cosGamma = cos(spotAngle * M_PI / 180.0);
    float spotFactor = pow(max( dot(-l,d), 0.0), sf);

    if (dot(-l, d) < cosGamma) { spotFactor = 0.0; }
    vec3 n = normalize( entrada.normalV );
    vec3 v = normalize( -entrada.posicionV );
    vec3 r = reflect( -l, n );

    vec3 diffuse = (Id * colorDePartida * max( dot(l,n), 0.0));
    vec3 specular = (Is * Ks * pow( max( dot(r,v), 0.0), brillo));
    return spotFactor * (diffuse + specular);
}


/* A PARTIR DE AQUÍ PONDRÉ LOS MISMOS MÉTODOS PERO USANDO VERDADERAMENTE EL NORMAL MAPPING
   --> Ambiental no hago nada.
   --> Puntual, direcional y foco de luz sí redefino
*/


/* Subrutina para una luz puntual con NORMAL MAPPING*/
subroutine ( fCalcularColor )
vec3 luzPuntualNM(vec3 colorDePartida) {
    vec4 normalBM = 2 * ( texture ( muestreadorNormal, entrada.cTexturaV ) - 0.5 );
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
    vec4 normalBM = 2 * ( texture ( muestreadorNormal, entrada.cTexturaV ) - 0.5 );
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
    vec4 normalBM = 2 * ( texture ( muestreadorNormal, entrada.cTexturaV ) - 0.5 );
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