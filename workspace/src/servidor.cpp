/*
 * Practica 4 - Sistemas Informaticos Industriales
 * Programa servidor del juego Pong
 */

#include "glut.h"
#include "MundoServidor.h"

// Objeto principal del servidor
CMundo mundo;

// Funciones llamadas por GLUT
void OnDraw();
void OnTimer(int value);


// PROGRAMA PRINCIPAL

int main(int argc, char* argv[])
{
    // Inicializar GLUT
    glutInit(&argc, argv);

    // Crear ventana del servidor
    glutInitWindowSize(800, 600);
    glutInitDisplayMode(
        GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH
    );

    glutCreateWindow("Pong - Servidor");

    // Registrar funciones
    glutDisplayFunc(OnDraw);
    glutTimerFunc(25, OnTimer, 0);

    // El servidor no captura teclas directamente.
    // Las recibe del cliente mediante el hilo.

    glutSetCursor(GLUT_CURSOR_FULL_CROSSHAIR);

    // Configuracion grafica
    mundo.InitGL();

    // Mantener el programa funcionando
    glutMainLoop();

    return 0;
}


// DIBUJAR EL JUEGO

void OnDraw()
{
    mundo.OnDraw();
}


// ACTUALIZAR EL SERVIDOR

void OnTimer(int value)
{
    // Calcular movimientos y colisiones
    // Enviar las posiciones al cliente
    mundo.OnTimer(value);

    // Repetir cada 25 ms
    glutTimerFunc(25, OnTimer, 0);

    // Actualizar la ventana
    glutPostRedisplay();
}
