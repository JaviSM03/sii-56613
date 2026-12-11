# Alumno: Javier Serrano Molina

# Número de Matrícula: 56613

# Prácticas de Laboratorio

# Profesor de Laboratorio: Imanol Izcara


# Práctica 5 - Comunicación con sockets

En esta última práctica hemos cambiado la comunicación entre cliente y servidor. En vez de utilizar las FIFO de la práctica 4, ahora utilizamos sockets.

También hemos modificado el juego para que se puedan conectar dos clientes a la vez. Cada uno introduce su nombre y controla una raqueta diferente.

El servidor se encarga de aceptar las conexiones, mover la pelota, calcular los puntos y mandar las posiciones a los dos clientes para que vean la misma partida.

Para ello hemos utilizado varios hilos, uno para aceptar las conexiones y otros para recibir las teclas de cada jugador.

El bot sigue controlando automáticamente al jugador 1 y el logger sigue mostrando los puntos.

Cómo ejecutarlo

Primero compilamos desde la carpeta workspace/build con:

cmake ..

cmake --build .

Después abrimos cinco terminales y ejecutamos los programas en este orden:

./logger

./servidor

./cliente (jugador 1)

./bot

./cliente (jugador 2)

En los clientes introducimos un nombre y dejamos la IP por defecto si estamos utilizando el mismo ordenador.

# Comprobaciones

Hemos probado que los dos clientes se conectan correctamente, que las tres ventanas muestran la misma partida y que cada jugador puede mover su raqueta.

También hemos comprobado que el bot mueve al jugador 1, que el logger muestra los puntos y que todo se cierra cuando uno de los jugadores llega a 3 puntos.
