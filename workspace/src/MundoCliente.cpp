/*
 * Practica 5 - Sistemas Informáticos Industriales
 * MundoCliente.cpp
 * Comunicación cliente-servidor mediante sockets TCP
 */

#include "MundoCliente.h"
#include "glut.h"

#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/select.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>
#include <new>


// VARIABLES Y FUNCIONES AUXILIARES

namespace
{
    const char* ARCHIVO_MEMORIA = "memoriaCompartida";
    const int PUERTO = 5000;

    // Enviar una tecla por TCP
    void enviarTecla(Socket& conexion, char tecla)
    {
        if (conexion.Send(&tecla, 1) != 1)
        {
            std::cerr << "Error enviando tecla" << std::endl;
        }
    }

    // Crear memoria compartida con el bot
    void crearMemoriaBot(CMundo* mundo)
    {
        if (mundo->datos != NULL)
        {
            return;
        }

        int fd = open(
            ARCHIVO_MEMORIA,
            O_CREAT | O_RDWR | O_TRUNC,
            0666
        );

        if (fd < 0)
        {
            perror("Error creando memoria compartida");
            return;
        }

        if (ftruncate(fd, sizeof(DatosMemCompartida)) < 0)
        {
            perror("Error en ftruncate");
            close(fd);
            return;
        }

        void* direccion = mmap(
            NULL,
            sizeof(DatosMemCompartida),
            PROT_READ | PROT_WRITE,
            MAP_SHARED,
            fd,
            0
        );

        close(fd);

        if (direccion == MAP_FAILED)
        {
            perror("Error en mmap");
            return;
        }

        mundo->datos = new (direccion) DatosMemCompartida;

        mundo->datos->esfera = mundo->esfera;
        mundo->datos->raqueta1 = mundo->jugador1;

        // 99 significa que el bot aun no ha enviado
        // ninguna acción.
        mundo->datos->accion = 99;
    }
}


// CONSTRUCTOR Y DESTRUCTOR

CMundo::CMundo() :
    puntos1(0),
    puntos2(0),
    datos(NULL),
    numeroJugador(0),
    conectado(false)
{
    Init();
}

CMundo::~CMundo()
{
    // Cerrar la conexion TCP
    if (conectado)
    {
        conexion.Close();
    }

    // Liberar memoria compartida
    if (datos != NULL)
    {
        datos->~DatosMemCompartida();
        munmap(datos, sizeof(DatosMemCompartida));
        datos = NULL;
    }

    // Solo el cliente 1 gestiona el archivo del bot
    if (numeroJugador == 1)
    {
        unlink(ARCHIVO_MEMORIA);
    }
}


// CONFIGURACIÓN GRÁFICA

void CMundo::InitGL()
{
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_COLOR_MATERIAL);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    glMatrixMode(GL_PROJECTION);
    gluPerspective(40.0, 800 / 600.0f, 0.1, 150);
}


// MOSTRAR TEXTO EN PANTALLA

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

    // Dibujar campo
    for (auto& pared : paredes)
    {
        pared.Dibuja();
    }

    fondo_izq.Dibuja();
    fondo_dcho.Dibuja();

    // Dibujar jugadores y pelota
    jugador1.Dibuja();
    jugador2.Dibuja();
    esfera.Dibuja();

    glutSwapBuffers();
}


// RECIBIR POSICIONES POR SOCKET

void CMundo::OnTimer(int value)
{
    if (!conectado)
    {
        return;
    }

    bool servidorDesconectado = false;

    int descriptor = conexion.GetDescriptor();

    if (descriptor >= 0)
    {
        // Comprobar si el socket tiene datos
        // sin bloquear la ventana del Pong.
        while (true)
        {
            fd_set lectura;
            FD_ZERO(&lectura);
            FD_SET(descriptor, &lectura);

            timeval espera;
            espera.tv_sec = 0;
            espera.tv_usec = 0;

            int disponibles = select(
                descriptor + 1,
                &lectura,
                NULL,
                NULL,
                &espera
            );

            if (disponibles <= 0)
            {
                break;
            }

            char buffer[512];

            int recibidos = conexion.Receive(
                buffer,
                sizeof(buffer)
            );

            if (recibidos <= 0)
            {
                servidorDesconectado = true;
                break;
            }

            // TCP puede entregar mensajes incompletos
            // o varios mensajes juntos.
            mensajesPendientes.append(
                buffer,
                recibidos
            );
        }
    }

    // Procesar mensajes completos
    size_t fin;

    while ((fin = mensajesPendientes.find('\n'))
           != std::string::npos)
    {
        std::string linea =
            mensajesPendientes.substr(0, fin);

        mensajesPendientes.erase(0, fin + 1);

        // Identificación del jugador
        if (linea.find("JUGADOR ") == 0)
        {
            int jugador = 0;

            if (std::sscanf(
                    linea.c_str(),
                    "JUGADOR %d",
                    &jugador
                ) == 1)
            {
                numeroJugador = jugador;

                std::cout
                    << "Conectado como jugador "
                    << numeroJugador
                    << std::endl;

                // El bot controla al jugador 1
                if (numeroJugador == 1)
                {
                    crearMemoriaBot(this);
                }
            }

            continue;
        }

        // Final de partida
        if (linea == "FIN")
        {
            std::cout
                << "Partida finalizada"
                << std::endl;

            std::exit(EXIT_SUCCESS);
        }

        // Posiciones enviadas por el servidor
        float bolaX, bolaY;

        float j1x1, j1y1, j1x2, j1y2;
        float j2x1, j2y1, j2x2, j2y2;

        int marcador1, marcador2;

        int cantidad = std::sscanf(
            linea.c_str(),
            "%f %f %f %f %f %f %f %f %f %f %d %d",
            &bolaX, &bolaY,
            &j1x1, &j1y1, &j1x2, &j1y2,
            &j2x1, &j2y1, &j2x2, &j2y2,
            &marcador1, &marcador2
        );

        if (cantidad == 12)
        {
            // Pelota
            esfera.centro.x = bolaX;
            esfera.centro.y = bolaY;

            // Jugador 1
            jugador1.x1 = j1x1;
            jugador1.y1 = j1y1;
            jugador1.x2 = j1x2;
            jugador1.y2 = j1y2;

            // Jugador 2
            jugador2.x1 = j2x1;
            jugador2.y1 = j2y1;
            jugador2.x2 = j2x2;
            jugador2.y2 = j2y2;

            // Puntuaciones
            puntos1 = marcador1;
            puntos2 = marcador2;
        }
    }

    // Detectar cierre del servidor
    if (servidorDesconectado)
    {
        std::cout
            << "Servidor desconectado"
            << std::endl;

        std::exit(EXIT_SUCCESS);
    }


    // COMUNICACIÓN CON EL BOT

    if (numeroJugador == 1 && datos != NULL)
    {
        // Actualizar las posiciones compartidas
        datos->esfera = esfera;
        datos->raqueta1 = jugador1;

        // Leer la acción del bot
        int accion = datos->accion;

        if (accion == 1)
        {
            enviarTecla(conexion, 'w');
        }
        else if (accion == -1)
        {
            enviarTecla(conexion, 's');
        }
        else if (accion == 0)
        {
            enviarTecla(conexion, 'x');
        }

        // Si acción == 99, el bot todavía
        // no esta conectado.
    }
}


// ENVIAR TECLAS AL SERVIDOR

void CMundo::OnKeyboardDown(
    unsigned char tecla,
    int x,
    int y
)
{
    if (!conectado || numeroJugador == 0)
    {
        return;
    }

    // Cada cliente controla su propia raqueta.
    // Admitimos W/S y O/L para mayor comodidad.

    switch (tecla)
    {
        case 'w':
        case 'W':
        case 'o':
        case 'O':
            enviarTecla(conexion, 'w');
            break;

        case 's':
        case 'S':
        case 'l':
        case 'L':
            enviarTecla(conexion, 's');
            break;

        case 'x':
        case 'X':
            enviarTecla(conexion, 'x');
            break;
    }
}


// INICIALIZACIÓN DEL CLIENTE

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


    // IDENTIFICACIÓN DEL CLIENTE

    std::cout
        << "Introduce tu nombre: ";

    std::getline(std::cin, nombre);

    if (nombre.empty())
    {
        nombre = "Jugador";
    }


    // CONECTAR CON EL SERVIDOR

    std::string ip;

    std::cout
        << "IP del servidor (Enter = 127.0.0.1): ";

    std::getline(std::cin, ip);

    if (ip.empty())
    {
        ip = "127.0.0.1";
    }

    std::vector<char> direccion(
        ip.begin(),
        ip.end()
    );

    direccion.push_back('\0');

    std::cout
        << "Conectando con "
        << ip
        << ":"
        << PUERTO
        << std::endl;

    if (conexion.Connect(
            direccion.data(),
            PUERTO
        ) != 0)
    {
        std::cerr
            << "No se pudo conectar al servidor"
            << std::endl;

        std::exit(EXIT_FAILURE);
    }

    conectado = true;

    // Enviar nuestro nombre al servidor
    std::string saludo = "NOMBRE " + nombre + "\n";

    if (conexion.Send(
            &saludo[0],
            static_cast<int>(saludo.size())
        ) < 0)
    {
        std::cerr
            << "Error enviando nombre"
            << std::endl;

        std::exit(EXIT_FAILURE);
    }

    std::cout
        << "Conexion TCP establecida"
        << std::endl;
}
