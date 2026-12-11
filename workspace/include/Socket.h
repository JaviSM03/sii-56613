#pragma once

#ifdef _WIN32
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/time.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <errno.h>

#define INVALID_SOCKET -1
#define SOCKET_ERROR -1
#define SD_BOTH SHUT_RDWR
#define closesocket(x) close(x)
#define Sleep(x) usleep(x * 1000)
#endif

class Socket
{
public:
    Socket();
    virtual ~Socket();

    int Connect(char ip[], int port);
    int InitServer(char ip[], int port);

    Socket Accept();
    void Close();

    int Send(char cad[], int length);
    int Receive(char cad[], int length);

    // Permite comprobar si hay datos disponibles
    int GetDescriptor() const
    {
        return sock;
    }

private:
    int sock;
};
