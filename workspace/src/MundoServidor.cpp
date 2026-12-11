/*
 * Practica 5 - Sistemas Informaticos Industriales
 * MundoServidor.cpp
 * Sockets TCP y dos clientes concurrentes
 */

#include "MundoServidor.h"
#include "glut.h"

#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <pthread.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cerrno>
#include <iostream>
#include <string>
#include <atomic>


// VARIABLES Y FUNCIONES AUXILIARES

namespace
{
    const int PUERTO = 5000;
    const int PUNTOS_PARA_GANAR = 3;
    const int MAX_CLIENTES = 2;

    const char* FIFO_LOGGER = "FIFO";

    int fd_logger = -1;

    std::atomic<bool> clienteDesconectado(false);

    struct DatosHiloCliente
    {
        CMundo* mundo;
        int indice;
    };

    void enviarTexto(const char* texto)
    {
        if (fd_logger >= 0)
        {
            write(
                fd_logger,
                texto,
                std::strlen(texto) + 1
            );
        }
    }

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

    // Hilo encargado de aceptar conexiones
    void* hilo_conexiones(void* dato)
    {
        CMundo* mundo = (CMundo*)dato;

        mundo->GestionaConexiones();

        return NULL;
    }

    // Hilo encargado de recibir teclas
    void* hilo_cliente(void* dato)
    {
        DatosHiloCliente* datos =
            (DatosHiloCliente*)dato;

        CMundo* mundo = datos->mundo;
        int indice = datos->indice;

        delete datos;

        mundo->RecibeComandosJugador(indice);

        return NULL;
    }
}

// CONSTRUCTOR Y DESTRUCTOR

CMundo::CMundo() :
    puntos1(0),
    puntos2(0),
    hiloConexionesCreado(false)
{
    hilosClientesCreados[0] = false;
    hilosClientesCreados[1] = false;

    pthread_mutex_init(&mutexConexiones, NULL);
    pthread_mutex_init(&mutexVelocidades, NULL);

    // Reservar espacio para evitar que el vector
    // cambie de direccion al conectar otro cliente.
    conexiones.reserve(MAX_CLIENTES);
    nombres.reserve(MAX_CLIENTES);

    Init();
}

CMundo::~CMundo()
{
    if (hiloConexionesCreado)
    {
        pthread_cancel(hiloConexiones);
        pthread_join(hiloConexiones, NULL);
    }

    for (int i = 0; i < MAX_CLIENTES; i++)
    {
        if (hilosClientesCreados[i])
        {
            pthread_cancel(hilosClientes[i]);
            pthread_join(hilosClientes[i], NULL);
        }
    }

    for (auto& conexion : conexiones)
    {
        conexion.Close();
    }

    servidor.Close();

    if (fd_logger >= 0)
    {
        close(fd_logger);
        fd_logger = -1;
    }

    pthread_mutex_destroy(&mutexConexiones);
    pthread_mutex_destroy(&mutexVelocidades);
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

    for (auto& pared : paredes)
    {
        pared.Dibuja();
    }

    fondo_izq.Dibuja();
    fondo_dcho.Dibuja();

    jugador1.Dibuja();
    jugador2.Dibuja();
    esfera.Dibuja();

    glutSwapBuffers();
}


// APLICAR TECLA AL JUGADOR CORRESPONDIENTE

void CMundo::AplicarTecla(int indice, char tecla)
{
    pthread_mutex_lock(&mutexVelocidades);

    Raqueta* jugador;

    if (indice == 0)
    {
        jugador = &jugador1;
    }
    else
    {
        jugador = &jugador2;
    }

    switch (tecla)
    {
        case 'w':
            jugador->velocidad.y = 4;
            break;

        case 's':
            jugador->velocidad.y = -4;
            break;

        case 'x':
            jugador->velocidad.y = 0;
            break;
    }

    pthread_mutex_unlock(&mutexVelocidades);
}

// Mantener compatibilidad con las teclas originales
void CMundo::OnKeyboardDown(
    unsigned char tecla,
    int x,
    int y
)
{
    switch (tecla)
    {
        case 'w':
            AplicarTecla(0, 'w');
            break;

        case 's':
            AplicarTecla(0, 's');
            break;

        case 'o':
            AplicarTecla(1, 'w');
            break;

        case 'l':
            AplicarTecla(1, 's');
            break;
    }
}


// HILO QUE RECIBE LAS TECLAS DE UN CLIENTE

void CMundo::RecibeComandosJugador(int indice)
{
    char teclas[128];

    // Cada hilo utiliza su propio socket.
    // El vector tiene reservadas dos posiciones
    // y no se eliminan elementos durante el juego.
    Socket* conexion = &conexiones[indice];

    while (true)
    {
        int recibidos = conexion->Receive(
            teclas,
            sizeof(teclas)
        );

        if (recibidos > 0)
        {
            for (int i = 0; i < recibidos; i++)
            {
                AplicarTecla(indice, teclas[i]);
            }
        }
        else
        {
            std::cout
                << "Jugador "
                << indice + 1
                << " desconectado"
                << std::endl;

            clienteDesconectado = true;
            break;
        }
    }
}


// GESTIONAR LAS CONEXIONES TCP

void CMundo::GestionaConexiones()
{
    while (true)
    {
        // Accept bloquea solamente este hilo.
        Socket nuevaConexion = servidor.Accept();

        if (nuevaConexion.GetDescriptor() < 0)
        {
            usleep(100000);
            continue;
        }

        // Comprobar si ya hay dos clientes
        pthread_mutex_lock(&mutexConexiones);

        int indice = conexiones.size();

        pthread_mutex_unlock(&mutexConexiones);

        if (indice >= MAX_CLIENTES)
        {
            char aviso[] = "LLENO\n";

            nuevaConexion.Send(
                aviso,
                std::strlen(aviso)
            );

            nuevaConexion.Close();
            continue;
        }

        // Recibir el nombre del cliente
        std::string saludo;
        char buffer[128];

        while (saludo.find('\n') == std::string::npos
               && saludo.size() < 256)
        {
            int recibidos = nuevaConexion.Receive(
                buffer,
                sizeof(buffer)
            );

            if (recibidos <= 0)
            {
                break;
            }

            saludo.append(buffer, recibidos);
        }

        if (saludo.find("NOMBRE ") != 0 ||
            saludo.find('\n') == std::string::npos)
        {
            std::cout
                << "Cliente sin nombre valido"
                << std::endl;

            nuevaConexion.Close();
            continue;
        }

        size_t fin = saludo.find('\n');

        std::string nombre =
            saludo.substr(7, fin - 7);

        if (nombre.empty())
        {
            nombre = "Jugador";
        }

        // Enviar el numero del jugador
        char respuesta[64];

        std::snprintf(
            respuesta,
            sizeof(respuesta),
            "JUGADOR %d\n",
            indice + 1
        );

        if (nuevaConexion.Send(
                respuesta,
                std::strlen(respuesta)
            ) < 0)
        {
            nuevaConexion.Close();
            continue;
        }

        // Guardar socket y nombre
        pthread_mutex_lock(&mutexConexiones);

        conexiones.push_back(nuevaConexion);
        nombres.push_back(nombre);

        pthread_mutex_unlock(&mutexConexiones);

        std::cout
            << "Conectado: "
            << nombre
            << " - Jugador "
            << indice + 1
            << std::endl;

        // Crear el hilo de ese cliente
        DatosHiloCliente* datos =
            new DatosHiloCliente;

        datos->mundo = this;
        datos->indice = indice;

        if (pthread_create(
                &hilosClientes[indice],
                NULL,
                hilo_cliente,
                datos
            ) == 0)
        {
            hilosClientesCreados[indice] = true;
        }
        else
        {
            std::cerr
                << "Error creando hilo del jugador "
                << indice + 1
                << std::endl;

            delete datos;
            clienteDesconectado = true;
        }
    }
}


// ACTUALIZAR EL JUEGO Y ENVIAR POSICIONES

void CMundo::OnTimer(int value)
{
    if (clienteDesconectado)
    {
        std::cout
            << "Partida interrumpida por desconexion"
            << std::endl;

        std::exit(EXIT_SUCCESS);
    }

    auto& jug1 = jugador1;
    auto& jug2 = jugador2;
    auto& bola = esfera;

    const float tiempo = 0.025f;

    int numeroClientes;

    pthread_mutex_lock(&mutexConexiones);
    numeroClientes = conexiones.size();
    pthread_mutex_unlock(&mutexConexiones);

    int ganador = 0;

    // Comenzar la partida cuando esten
    // conectados los dos jugadores.
    if (numeroClientes == MAX_CLIENTES)
    {
        // Mover las raquetas
        pthread_mutex_lock(&mutexVelocidades);

        jug1.Mueve(tiempo);
        jug2.Mueve(tiempo);

        pthread_mutex_unlock(&mutexVelocidades);

        // Mover la pelota
        bola.Mueve(tiempo);

        // Rebotes con las paredes
        for (auto& pared : paredes)
        {
            pared.Rebota(bola);
            pared.Rebota(jug1);
            pared.Rebota(jug2);
        }

        // Rebotes con los jugadores
        jug1.Rebota(bola);
        jug2.Rebota(bola);

        // Punto para el jugador 2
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

        // Punto para el jugador 1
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
    }

    // Preparar las posiciones para ambos clientes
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

    // Enviar las posiciones a todos los clientes
    pthread_mutex_lock(&mutexConexiones);

    if (longitud > 0 &&
        longitud < (int)sizeof(mensaje))
    {
        for (auto& conexion : conexiones)
        {
            if (conexion.Send(
                    mensaje,
                    longitud
                ) < 0)
            {
                clienteDesconectado = true;
            }
        }
    }

    pthread_mutex_unlock(&mutexConexiones);

    // Finalizar al alcanzar 3 puntos
    if (ganador != 0)
    {
        char aviso[128];

        std::snprintf(
            aviso,
            sizeof(aviso),
            "\nFIN DE LA PARTIDA - GANADOR: JUGADOR %d\n",
            ganador
        );

        enviarTexto(aviso);

        char fin[] = "FIN\n";

        pthread_mutex_lock(&mutexConexiones);

        for (auto& conexion : conexiones)
        {
            conexion.Send(
                fin,
                std::strlen(fin)
            );
        }

        pthread_mutex_unlock(&mutexConexiones);

        std::exit(EXIT_SUCCESS);
    }
}


// INICIALIZACIÓN DEL SERVIDOR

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

    // Evitar que una desconexion cierre el servidor
    signal(SIGPIPE, SIG_IGN);

    // Mantener la comunicacion con logger
    fd_logger = open(FIFO_LOGGER, O_WRONLY);

    if (fd_logger < 0)
    {
        perror("Error conectando con logger");
    }

    // Crear socket TCP de escucha
    char ip[] = "0.0.0.0";

    if (servidor.InitServer(ip, PUERTO) != 0)
    {
        std::cerr
            << "Error iniciando servidor TCP"
            << std::endl;

        std::exit(EXIT_FAILURE);
    }

    std::cout
        << "Servidor TCP escuchando en puerto "
        << PUERTO
        << std::endl;

    // Crear hilo que acepta clientes
    if (pthread_create(
            &hiloConexiones,
            NULL,
            hilo_conexiones,
            this
        ) == 0)
    {
        hiloConexionesCreado = true;
    }
    else
    {
        std::cerr
            << "Error creando hilo de conexiones"
            << std::endl;

        std::exit(EXIT_FAILURE);
    }
}
