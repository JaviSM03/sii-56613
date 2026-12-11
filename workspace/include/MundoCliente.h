#pragma once

// Practica 5 - Mundo cliente con sockets

#include <vector>
#include <string>

#include "Plano.h"
#include "DatosMemCompartida.h"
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

    // Socket de comunicacion con el servidor
    Socket conexion;

    // Identificacion del cliente
    std::string nombre;
    int numeroJugador;

    // Estado de la conexion
    bool conectado;

    // Guardar mensajes incompletos recibidos por TCP
    std::string mensajesPendientes;
};
