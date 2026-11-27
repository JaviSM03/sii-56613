#pragma once

// Practica 4 - Mundo cliente

#include <vector>
#include "Plano.h"
#include "DatosMemCompartida.h"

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

    // Elementos del juego
    Esfera esfera;
    std::vector<Plano> paredes;

    Plano fondo_izq;
    Plano fondo_dcho;

    Raqueta jugador1;
    Raqueta jugador2;

    int puntos1;
    int puntos2;

    // Memoria compartida con el bot
    DatosMemCompartida* datos;

    // Comunicacion FIFO con el servidor
    int fd_posiciones;
    int fd_teclas;
};
