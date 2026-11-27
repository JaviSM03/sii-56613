# Alumno: Javier Serrano Molina 
# Número de Matrícula: 56613
# Práctica de Laboratorio 4 
# Profesor de Laboratorio: Imanol Izcara 

## Práctica 4 - Concurrencia

En esta práctica hemos dividido el juego Pong en dos programas: `cliente` y `servidor`.

El servidor se encarga de calcular los movimientos y las colisiones, mientras que el cliente recibe las posiciones y envía las teclas mediante tuberías FIFO.

También hemos utilizado un hilo (`pthread`) para recibir las teclas sin detener el juego.

Además, hemos mantenido el `bot` y el `logger` de las prácticas anteriores, comprobando que los cuatro programas funcionan correctamente y terminan cuando un jugador llega a 3 puntos.

