// Клиент вводит с клавиатуры строку и отправляет её серверу,
// затем ожидает и выводит преобразованный ответ.



#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#pragma comment(lib, "ws2_32.lib")   // подключаем библиотеку WinSock

using namespace std;

int main()
{
    char buf[200], b[200];   // buf — для отправки, b — для приёма
    WORD wVersionRequested;
    WSADATA wsaData;
    int err;

    // Инициализация WinSock версии 2.2
    wVersionRequested = MAKEWORD(2, 2);
    err = WSAStartup(wVersionRequested, &wsaData);
    if (err != 0) {
        return 0;        
    }

 
    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) {
        cout << "socket: " << WSAGetLastError() << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in add;
    add.sin_family = AF_INET;
    add.sin_port = htons(1024);                 
    add.sin_addr.s_addr = inet_addr("127.0.0.1");

    int timeout = 3000;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO,
        (const char*)&timeout, sizeof(timeout));

    int t = sizeof(add);   // размер структуры адреса

    cout << "Enter the string, please" << endl;
    cin.getline(buf, sizeof(buf), '\n');   // читаем строку целиком, с пробелами

    // Отправляем строку серверу
    sendto(s, buf, (int)strlen(buf), 0,
        (struct sockaddr*)&add, t);

    int rv = recvfrom(s, b, sizeof(b) - 1, 0,
        (struct sockaddr*)&add, &t);

    if (rv == SOCKET_ERROR) {
        int e = WSAGetLastError();
        if (e == WSAETIMEDOUT) 
            cout << "Otvet ne poluchen. Server zapushchen?" << endl;
        else
            cout << "recvfrom: " << e << endl;
        closesocket(s);
        WSACleanup();
        return 1;
    }

    b[rv] = '\0';  
    cout << "Server response: " << b << endl;

    closesocket(s);  
    WSACleanup();     
    return 0;
}