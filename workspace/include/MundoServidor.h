#pragma once

// Practica 4 - Mundo servidor

#include <vector>
#include <pthread.h>
#include "Plano.h"
#include "Raqueta.h"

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

    // Recibir teclas mediante un hilo
    void RecibeComandosJugador();

    // Elementos del juego
    Esfera esfera;
    std::vector<Plano> paredes;

    Plano fondo_izq;
    Plano fondo_dcho;

    Raqueta jugador1;
    Raqueta jugador2;

    int puntos1;
    int puntos2;

    // Comunicacion FIFO
    int fd_posiciones;
    int fd_teclas;

    // Hilo para recibir comandos del cliente
    pthread_t thid1;
};
