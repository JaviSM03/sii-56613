/*
 * Practica 4 - Sistemas Informaticos Industriales
 * Programa cliente del juego Pong
 */

#include "glut.h"
#include "MundoCliente.h"

// Objeto principal del cliente
CMundo mundo;

// Funciones llamadas por GLUT
void OnDraw();
void OnTimer(int value);
void OnKeyboardDown(unsigned char key, int x, int y);


// PROGRAMA PRINCIPAL

int main(int argc, char* argv[])
{
    // Inicializar GLUT
    glutInit(&argc, argv);

    // Crear ventana del cliente
    glutInitWindowSize(800, 600);
    glutInitDisplayMode(
        GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH
    );

    glutCreateWindow("Pong - Cliente");

    // Registrar funciones
    glutDisplayFunc(OnDraw);
    glutTimerFunc(25, OnTimer, 0);
    glutKeyboardFunc(OnKeyboardDown);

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


// ACTUALIZAR EL CLIENTE

void OnTimer(int value)
{
    // Recibir posiciones del servidor
    mundo.OnTimer(value);

    // Repetir cada 25 ms
    glutTimerFunc(25, OnTimer, 0);

    // Actualizar la ventana
    glutPostRedisplay();
}


// LEER TECLAS

void OnKeyboardDown(unsigned char key, int x, int y)
{
    // Enviar la tecla al servidor
    mundo.OnKeyboardDown(key, x, y);

    glutPostRedisplay();
}
