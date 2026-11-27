cmake_minimum_required(VERSION 3.10)

project(TENIS)

# Directorio de las cabeceras
include_directories(${PROJECT_SOURCE_DIR}/include)

# Libreria para trabajar con hilos
find_package(Threads REQUIRED)

# Archivos comunes del juego
set(COMMON_SRCS
    src/Esfera.cpp
    src/Plano.cpp
    src/Raqueta.cpp
    src/Vector2D.cpp
)


# PROGRAMA CLIENTE

add_executable(cliente
    src/cliente.cpp
    src/MundoCliente.cpp
    ${COMMON_SRCS}
)

target_link_libraries(cliente
    glut GL GLU
)

# PROGRAMA SERVIDOR

add_executable(servidor
    src/servidor.cpp
    src/MundoServidor.cpp
    ${COMMON_SRCS}
)

target_link_libraries(servidor
    glut GL GLU
    Threads::Threads
)


# LOGGER - COMUNICACION FIFO

add_executable(logger
    src/logger.cpp
)


# BOT - MEMORIA COMPARTIDA

add_executable(bot
    src/bot.cpp
)
