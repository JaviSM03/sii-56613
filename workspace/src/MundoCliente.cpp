/*
 * Practica 4 - Sistemas Informaticos Industriales
 * MundoCliente.cpp
 * Comunicacion cliente-servidor mediante FIFO
 */

#include "MundoCliente.h"
#include "glut.h"

#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <new>


// NOMBRES DE LOS ARCHIVOS DE COMUNICACION

namespace
{
    const char* FIFO_POSICIONES = "FIFO_POSICIONES";
    const char* FIFO_TECLAS = "FIFO_TECLAS";
    const char* ARCHIVO_MEMORIA = "memoriaCompartida";

    // Enviar una tecla al servidor
    void enviarTecla(int descriptor, char tecla)
    {
        if (descriptor >= 0)
        {
            if (write(descriptor, &tecla, 1) < 0)
            {
                perror("Error al enviar tecla al servidor");
            }
        }
    }
}


// CONSTRUCTOR Y DESTRUCTOR

CMundo::CMundo() :
    puntos1(0),
    puntos2(0),
    datos(NULL),
    fd_posiciones(-1),
    fd_teclas(-1)
{
    Init();
}

CMundo::~CMundo()
{
    // Cerrar la FIFO de posiciones
    if (fd_posiciones >= 0)
    {
        close(fd_posiciones);
    }

    // Cerrar y eliminar la FIFO de teclas
    if (fd_teclas >= 0)
    {
        close(fd_teclas);
    }

    unlink(FIFO_TECLAS);

    // Liberar memoria compartida del bot
    if (datos != NULL)
    {
        datos->~DatosMemCompartida();
        munmap(datos, sizeof(DatosMemCompartida));
        datos = NULL;
    }

    unlink(ARCHIVO_MEMORIA);
}


// CONFIGURACION GRAFICA

void CMundo::InitGL()
{
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_COLOR_MATERIAL);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    glMatrixMode(GL_PROJECTION);
    gluPerspective(40.0, 800 / 600.0f, 0.1, 150);
}


// MOSTRAR TEXTO EN LA PANTALLA

void print(char* texto, int posX, int posY,
           float rojo, float verde, float azul)
{
    glDisable(GL_LIGHTING);

    glMatrixMode(GL_TEXTURE);
    glPushMatrix();
    glLoadIdentity();

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();

    gluOrtho2D(
        0,
        glutGet(GLUT_WINDOW_WIDTH),
        0,
        glutGet(GLUT_WINDOW_HEIGHT)
    );

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);

    glColor3f(rojo, verde, azul);

    glRasterPos3f(
        posX,
        glutGet(GLUT_WINDOW_HEIGHT) - 18 - posY,
        0
    );

    int longitud = std::strlen(texto);

    for (int i = 0; i < longitud; i++)
    {
        glutBitmapCharacter(
            GLUT_BITMAP_HELVETICA_18,
            texto[i]
        );
    }

    glMatrixMode(GL_TEXTURE);
    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();

    glEnable(GL_DEPTH_TEST);
}


// DIBUJAR EL JUEGO


void CMundo::OnDraw()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    gluLookAt(
        0.0, 0.0, 17.0,
        0.0, 0.0, 0.0,
        0.0, 1.0, 0.0
    );

    // Marcador
    char marcador[100];

    std::snprintf(
        marcador, sizeof(marcador),
        "Jugador1: %d", puntos1
    );

    print(marcador, 10, 0, 1, 1, 1);

    std::snprintf(
        marcador, sizeof(marcador),
        "Jugador2: %d", puntos2
    );

    print(marcador, 650, 0, 1, 1, 1);

    // Dibujar campo
    for (auto &pared : paredes)
    {
        pared.Dibuja();
    }

    fondo_izq.Dibuja();
    fondo_dcho.Dibuja();

    // Dibujar los elementos del juego
    jugador1.Dibuja();
    jugador2.Dibuja();
    esfera.Dibuja();

    glutSwapBuffers();
}


// TEMPORIZADOR DEL CLIENTE

void CMundo::OnTimer(int value)
{
    // Guardar datos recibidos hasta tener una linea completa
    static std::string mensajesPendientes;
    static bool conectado = false;

    bool servidorDesconectado = false;

    if (fd_posiciones >= 0)
    {
        char buffer[256];
        ssize_t bytesLeidos;

        // Leer los datos disponibles sin bloquear el juego
        while ((bytesLeidos = read(
                    fd_posiciones,
                    buffer,
                    sizeof(buffer))) > 0)
        {
            conectado = true;
            mensajesPendientes.append(buffer, bytesLeidos);
        }

        // Si el servidor cierra la tuberia
        if (bytesLeidos == 0 && conectado)
        {
            servidorDesconectado = true;
        }

        // Separar los mensajes terminados en salto de linea
        size_t fin;

        while ((fin = mensajesPendientes.find('\n'))
               != std::string::npos)
        {
            std::string linea =
                mensajesPendientes.substr(0, fin);

            mensajesPendientes.erase(0, fin + 1);

            // Mensaje especial de fin de partida
            if (linea == "FIN")
            {
                std::exit(EXIT_SUCCESS);
            }

            // Datos enviados desde el servidor
            float bolaX, bolaY;
            float j1x1, j1y1, j1x2, j1y2;
            float j2x1, j2y1, j2x2, j2y2;
            int marcador1, marcador2;

            int recibidos = std::sscanf(
                linea.c_str(),
                "%f %f %f %f %f %f %f %f %f %f %d %d",
                &bolaX, &bolaY,
                &j1x1, &j1y1, &j1x2, &j1y2,
                &j2x1, &j2y1, &j2x2, &j2y2,
                &marcador1, &marcador2
            );

            if (recibidos == 12)
            {
                // Posicion de la pelota
                esfera.centro.x = bolaX;
                esfera.centro.y = bolaY;

                // Posicion del jugador 1
                jugador1.x1 = j1x1;
                jugador1.y1 = j1y1;
                jugador1.x2 = j1x2;
                jugador1.y2 = j1y2;

                // Posicion del jugador 2
                jugador2.x1 = j2x1;
                jugador2.y1 = j2y1;
                jugador2.x2 = j2x2;
                jugador2.y2 = j2y2;

                // Actualizar puntuaciones
                puntos1 = marcador1;
                puntos2 = marcador2;
            }
        }
    }

    // Terminar si se ha cerrado la comunicacion
    if (servidorDesconectado)
    {
        std::exit(EXIT_SUCCESS);
    }

  
    // COMUNICACION CON EL BOT

    if (datos != NULL)
    {
        // Enviar posiciones al bot
        datos->esfera = esfera;
        datos->raqueta1 = jugador1;

        // Leer la accion decidida por el bot
        if (datos->accion == 1)
        {
            enviarTecla(fd_teclas, 'w');
        }
        else if (datos->accion == -1)
        {
            enviarTecla(fd_teclas, 's');
        }
        else
        {
            // 'x' significa parar la primera raqueta
            enviarTecla(fd_teclas, 'x');
        }
    }
}


// ENVIAR TECLAS AL SERVIDOR

void CMundo::OnKeyboardDown(unsigned char tecla,
                             int x, int y)
{
    switch (tecla)
    {
        case 'w':
        case 's':
        case 'o':
        case 'l':
            enviarTecla(fd_teclas, tecla);
            break;
    }
}


// INICIALIZACION DEL CLIENTE

void CMundo::Init()
{
    Plano borde;

    // Pared inferior
    borde.x1 = -7;
    borde.y1 = -5;
    borde.x2 = 7;
    borde.y2 = -5;
    paredes.push_back(borde);

    // Pared superior
    borde.x1 = -7;
    borde.y1 = 5;
    borde.x2 = 7;
    borde.y2 = 5;
    paredes.push_back(borde);

    // Limite izquierdo
    fondo_izq.r = 0;
    fondo_izq.x1 = -7;
    fondo_izq.y1 = -5;
    fondo_izq.x2 = -7;
    fondo_izq.y2 = 5;

    // Limite derecho
    fondo_dcho.r = 0;
    fondo_dcho.x1 = 7;
    fondo_dcho.y1 = -5;
    fondo_dcho.x2 = 7;
    fondo_dcho.y2 = 5;

    // Jugador 1
    jugador1.g = 0;
    jugador1.x1 = -6;
    jugador1.y1 = -1;
    jugador1.x2 = -6;
    jugador1.y2 = 1;

    // Jugador 2
    jugador2.g = 0;
    jugador2.x1 = 6;
    jugador2.y1 = -1;
    jugador2.x2 = 6;
    jugador2.y2 = 1;

   
    // CREAR MEMORIA COMPARTIDA PARA EL BOT
 
    int fd_memoria = open(
        ARCHIVO_MEMORIA,
        O_CREAT | O_RDWR | O_TRUNC,
        0666
    );

    if (fd_memoria < 0)
    {
        perror("Error al crear memoria compartida");
    }
    else
    {
        if (ftruncate(fd_memoria,
                      sizeof(DatosMemCompartida)) < 0)
        {
            perror("Error en ftruncate");
        }
        else
        {
            void* direccion = mmap(
                NULL,
                sizeof(DatosMemCompartida),
                PROT_READ | PROT_WRITE,
                MAP_SHARED,
                fd_memoria,
                0
            );

            if (direccion == MAP_FAILED)
            {
                perror("Error en mmap");
            }
            else
            {
                datos = new (direccion) DatosMemCompartida;

                datos->esfera = esfera;
                datos->raqueta1 = jugador1;
                datos->accion = 0;
            }
        }

        close(fd_memoria);
    }

    // ABRIR FIFO PARA RECIBIR POSICIONES

    fd_posiciones = open(
        FIFO_POSICIONES,
        O_RDONLY | O_NONBLOCK
    );

    if (fd_posiciones < 0)
    {
        perror("No se pudo abrir FIFO_POSICIONES");
    }

  
    // CREAR FIFO PARA ENVIAR TECLAS
  
    unlink(FIFO_TECLAS);

    if (mkfifo(FIFO_TECLAS, 0666) < 0)
    {
        perror("No se pudo crear FIFO_TECLAS");
    }

    fd_teclas = open(FIFO_TECLAS, O_WRONLY);

    if (fd_teclas < 0)
    {
        perror("No se pudo abrir FIFO_TECLAS");
    }
}
