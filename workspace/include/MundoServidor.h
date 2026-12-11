#pragma once

// Practica 5 - Mundo servidor con sockets y concurrencia

#include <vector>
#include <string>
#include <pthread.h>

#include "Plano.h"
#include "Raqueta.h"
#include "Socket.h"

class CMundo
{
public:
    CMundo();
    virtual ~CMundo();

    void Init();
    void InitGL();
    void OnKeyboardDown(unsigned char key, int x, int y);
    void OnTimer(int value);
    void OnDraw();

    // Gestionar los clientes que se conectan
    void GestionaConexiones();

    // Recibir comandos de cada cliente
    void RecibeComandosJugador(int indice);

    // Aplicar la tecla al jugador correspondiente
    void AplicarTecla(int indice, char tecla);

    // Elementos del juego
    Esfera esfera;
    std::vector<Plano> paredes;

    Plano fondo_izq;
    Plano fondo_dcho;

    Raqueta jugador1;
    Raqueta jugador2;

    int puntos1;
    int puntos2;

    // Socket que espera nuevas conexiones
    Socket servidor;

    // Sockets de los clientes conectados
    std::vector<Socket> conexiones;

    // Nombres de los clientes
    std::vector<std::string> nombres;

    // Hilo que acepta conexiones
    pthread_t hiloConexiones;

    // Un hilo por cada cliente (maximo 2)
    pthread_t hilosClientes[2];

    // Estado de los hilos
    bool hiloConexionesCreado;
    bool hilosClientesCreados[2];

    // Proteccion de datos compartidos
    pthread_mutex_t mutexConexiones;
    pthread_mutex_t mutexVelocidades;
};
