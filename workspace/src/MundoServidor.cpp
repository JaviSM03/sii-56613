/*
 * Practica 4 - Sistemas Informaticos Industriales
 * MundoServidor.cpp
 * Comunicacion FIFO y concurrencia con pthread
 */

#include "MundoServidor.h"
#include "glut.h"

#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <pthread.h>
#include <signal.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cerrno>

// VARIABLES Y FUNCIONES AUXILIARES

namespace
{
    // Nombres iguales que en MundoCliente.cpp
    const char* FIFO_POSICIONES = "FIFO_POSICIONES";
    const char* FIFO_TECLAS = "FIFO_TECLAS";

    // FIFO de la practica 2 para logger
    const char* FIFO_LOGGER = "FIFO";

    const int PUNTOS_PARA_GANAR = 3;

    int fd_logger = -1;
    bool hilo_creado = false;

    // Proteger la velocidad de las raquetas
    pthread_mutex_t mutex_velocidades =
        PTHREAD_MUTEX_INITIALIZER;

    // Enviar un mensaje al logger
    void enviarTexto(const char* texto)
    {
        if (fd_logger >= 0)
        {
            ssize_t resultado = write(
                fd_logger,
                texto,
                std::strlen(texto) + 1
            );

            if (resultado < 0)
            {
                perror("Error al escribir en logger");
            }
        }
    }

    // Avisar cuando un jugador marca
    void registrarPunto(int jugador, int total)
    {
        char aviso[128];

        std::snprintf(
            aviso,
            sizeof(aviso),
            "Jugador %d marca 1 punto, lleva un total de %d puntos\n",
            jugador,
            total
        );

        enviarTexto(aviso);
    }

    // Funcion que ejecuta el hilo
    void* hilo_comandos(void* d)
    {
        CMundo* mundo = (CMundo*)d;

        mundo->RecibeComandosJugador();

        return NULL;
    }

    // Finalizar la partida
    void finalizarPartida(int ganador, int fd_posiciones)
    {
        char aviso[128];

        std::snprintf(
            aviso,
            sizeof(aviso),
            "\nFIN DE LA PARTIDA - GANADOR: JUGADOR %d\n",
            ganador
        );

        enviarTexto(aviso);

        // Avisar al cliente de que termina la partida
        if (fd_posiciones >= 0)
        {
            const char* fin = "FIN\n";

            if (write(fd_posiciones, fin, std::strlen(fin)) < 0)
            {
                perror("Error al enviar FIN al cliente");
            }
        }

        // Al terminar el proceso se ejecuta el destructor
        std::exit(EXIT_SUCCESS);
    }
}


// CONSTRUCTOR Y DESTRUCTOR

CMundo::CMundo() :
    puntos1(0),
    puntos2(0),
    fd_posiciones(-1),
    fd_teclas(-1)
{
    Init();
}

CMundo::~CMundo()
{
    // Detener el hilo que recibe teclas
    if (hilo_creado)
    {
        pthread_cancel(thid1);
        pthread_join(thid1, NULL);
        hilo_creado = false;
    }

    // Cerrar FIFO de teclas
    if (fd_teclas >= 0)
    {
        close(fd_teclas);
        fd_teclas = -1;
    }

    // Cerrar FIFO de posiciones
    if (fd_posiciones >= 0)
    {
        close(fd_posiciones);
        fd_posiciones = -1;
    }

    unlink(FIFO_POSICIONES);

    // Cerrar FIFO del logger
    if (fd_logger >= 0)
    {
        close(fd_logger);
        fd_logger = -1;
    }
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


// MOSTRAR TEXTO EN LA VENTANA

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

    char marcador[100];

    std::snprintf(
        marcador,
        sizeof(marcador),
        "Jugador1: %d",
        puntos1
    );

    print(marcador, 10, 0, 1, 1, 1);

    std::snprintf(
        marcador,
        sizeof(marcador),
        "Jugador2: %d",
        puntos2
    );

    print(marcador, 650, 0, 1, 1, 1);

    // Paredes
    for (auto &pared : paredes)
    {
        pared.Dibuja();
    }

    // Limites laterales
    fondo_izq.Dibuja();
    fondo_dcho.Dibuja();

    // Jugadores y pelota
    jugador1.Dibuja();
    jugador2.Dibuja();
    esfera.Dibuja();

    glutSwapBuffers();
}


// MOVIMIENTOS Y ENVIO DE POSICIONES

void CMundo::OnTimer(int value)
{
    auto &jug1 = jugador1;
    auto &jug2 = jugador2;
    auto &bola = esfera;

    const float tiempo = 0.025f;

    // Mover las raquetas
    // Se protege el acceso porque el hilo modifica velocidades
    pthread_mutex_lock(&mutex_velocidades);

    jug1.Mueve(tiempo);
    jug2.Mueve(tiempo);

    pthread_mutex_unlock(&mutex_velocidades);

    // Mover la pelota
    bola.Mueve(tiempo);

    // Rebotes con las paredes
    for (auto &pared : paredes)
    {
        pared.Rebota(bola);
        pared.Rebota(jug1);
        pared.Rebota(jug2);
    }

    // Rebotes con los jugadores
    jug1.Rebota(bola);
    jug2.Rebota(bola);

    int ganador = 0;

    
    // PUNTO PARA JUGADOR 2

    if (fondo_izq.Rebota(bola))
    {
        puntos2++;

        bola.centro.x = 0;
        bola.centro.y =
            std::rand() / (float)RAND_MAX;

        bola.velocidad.x =
            2 + 2 * std::rand() / (float)RAND_MAX;

        bola.velocidad.y =
            2 + 2 * std::rand() / (float)RAND_MAX;

        registrarPunto(2, puntos2);

        if (puntos2 >= PUNTOS_PARA_GANAR)
        {
            ganador = 2;
        }
    }

   
    // PUNTO PARA JUGADOR 1
    
    if (fondo_dcho.Rebota(bola))
    {
        puntos1++;

        bola.centro.x = 0;
        bola.centro.y =
            std::rand() / (float)RAND_MAX;

        bola.velocidad.x =
            -2 - 2 * std::rand() / (float)RAND_MAX;

        bola.velocidad.y =
            -2 - 2 * std::rand() / (float)RAND_MAX;

        registrarPunto(1, puntos1);

        if (puntos1 >= PUNTOS_PARA_GANAR)
        {
            ganador = 1;
        }
    }

    
    // ENVIAR POSICIONES AL CLIENTE

    char mensaje[256];

    int longitud = std::snprintf(
        mensaje,
        sizeof(mensaje),
        "%f %f %f %f %f %f %f %f %f %f %d %d\n",

        bola.centro.x,
        bola.centro.y,

        jug1.x1,
        jug1.y1,
        jug1.x2,
        jug1.y2,

        jug2.x1,
        jug2.y1,
        jug2.x2,
        jug2.y2,

        puntos1,
        puntos2
    );

    if (fd_posiciones >= 0 &&
        longitud > 0 &&
        longitud < (int)sizeof(mensaje))
    {
        ssize_t enviados = write(
            fd_posiciones,
            mensaje,
            longitud
        );

        if (enviados != longitud)
        {
            perror("Error al enviar posiciones");
            std::exit(EXIT_FAILURE);
        }
    }

    
    // COMPROBAR FINAL DE PARTIDA

    if (ganador != 0)
    {
        finalizarPartida(ganador, fd_posiciones);
    }
}


// APLICAR LAS TECLAS RECIBIDAS

void CMundo::OnKeyboardDown(unsigned char tecla,
                             int x, int y)
{
    pthread_mutex_lock(&mutex_velocidades);

    switch (tecla)
    {
        case 'w':
            jugador1.velocidad.y = 4;
            break;

        case 's':
            jugador1.velocidad.y = -4;
            break;

        case 'o':
            jugador2.velocidad.y = 4;
            break;

        case 'l':
            jugador2.velocidad.y = -4;
            break;

        // Parar la raqueta del bot
        case 'x':
            jugador1.velocidad.y = 0;
            break;
    }

    pthread_mutex_unlock(&mutex_velocidades);
}


// HILO QUE RECIBE LAS TECLAS DEL CLIENTE

void CMundo::RecibeComandosJugador()
{
    // Esperar hasta que el cliente cree FIFO_TECLAS
    while (access(FIFO_TECLAS, F_OK) != 0)
    {
        usleep(10000);
    }

    // Abrir la FIFO en modo lectura
    fd_teclas = open(FIFO_TECLAS, O_RDONLY);

    if (fd_teclas < 0)
    {
        perror("No se pudo abrir FIFO_TECLAS");
        return;
    }

    char teclas[128];

    while (1)
    {
        // Esperar las teclas sin bloquear el juego
        ssize_t recibidos = read(
            fd_teclas,
            teclas,
            sizeof(teclas)
        );

        if (recibidos > 0)
        {
            for (ssize_t i = 0; i < recibidos; i++)
            {
                OnKeyboardDown(teclas[i], 0, 0);
            }
        }
        else if (recibidos == 0)
        {
            // El cliente ha cerrado la FIFO
            break;
        }
        else if (errno != EINTR)
        {
            perror("Error al leer FIFO_TECLAS");
            break;
        }
    }
}

// INICIALIZACION DEL SERVIDOR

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

    // Jugador izquierdo
    jugador1.g = 0;
    jugador1.x1 = -6;
    jugador1.y1 = -1;
    jugador1.x2 = -6;
    jugador1.y2 = 1;

    // Jugador derecho
    jugador2.g = 0;
    jugador2.x1 = 6;
    jugador2.y1 = -1;
    jugador2.x2 = 6;
    jugador2.y2 = 1;

    // Evitar que una FIFO cerrada termine el proceso
    signal(SIGPIPE, SIG_IGN);

   
    // CREAR FIFO DE POSICIONES

    unlink(FIFO_POSICIONES);

    if (mkfifo(FIFO_POSICIONES, 0666) < 0)
    {
        perror("Error al crear FIFO_POSICIONES");
        return;
    }

   
    // CONECTAR CON LOGGER
   
    fd_logger = open(FIFO_LOGGER, O_WRONLY);

    if (fd_logger < 0)
    {
        perror("Error al conectar con logger");
    }

    
    // CREAR EL HILO DE RECEPCION
    
    if (pthread_create(
            &thid1,
            NULL,
            hilo_comandos,
            this) == 0)
    {
        hilo_creado = true;
    }
    else
    {
        perror("Error al crear el hilo");
    }

   
    // CONECTAR CON EL CLIENTE
   
    // Espera hasta que el cliente abra la lectura
    fd_posiciones = open(FIFO_POSICIONES, O_WRONLY);

    if (fd_posiciones < 0)
    {
        perror("No se pudo abrir FIFO_POSICIONES");
    }
}
