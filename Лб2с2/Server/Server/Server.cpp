//  сервер принимает от клиента строку, определяет её длину.
// Если длина кратна 4, то первая половина строки меняется местами
// со второй половиной. Результат отправляется обратно клиенту.

#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#pragma comment(lib, "ws2_32.lib")   // подключаем библиотеку WinSock

using namespace std;

static string swapHalves(const string& s)
{
    size_t mid = s.size() / 2;                    // середина строки
    string result = s.substr(mid) + s.substr(0, mid); // вторая + первая
    return result;
}

int main()
{
    WORD wVersionRequested;
    WSADATA wsaData;
    int err;

    // Инициализация WinSock версии 2.2
    wVersionRequested = MAKEWORD(2, 2);
    err = WSAStartup(wVersionRequested, &wsaData);
    if (err != 0) {
        cout << "WSAStartup failed: " << err << endl;
        return 1;
    }

    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) {
        cout << "socket: " << WSAGetLastError() << endl;
        WSACleanup();
        return 1;
    }

    struct sockaddr_in ad;
    ad.sin_port = htons(1024);                    // порт в сетевом порядке байт
    ad.sin_family = AF_INET;
    ad.sin_addr.s_addr = htonl(INADDR_ANY);       // принимать на любом IP

    
    BOOL reuse = TRUE; // Разрешаем повторное использование адреса 
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR,
        (const char*)&reuse, sizeof(reuse));

    // Привязываем сокет к локальному адресу
    if (bind(s, (struct sockaddr*)&ad, sizeof(ad)) == SOCKET_ERROR) {
        cout << "bind: " << WSAGetLastError() << endl;
        closesocket(s);
        WSACleanup();
        return 1;
    }

    cout << "Server started, listening on port 1024..." << endl;

    char b[200];                 
    sockaddr_in from;           
    int fromlen = sizeof(from);  

    while (true) {
        fromlen = sizeof(from);   // сбрасываем размер перед каждым вызовом
     
        int rv = recvfrom(s, b, sizeof(b) - 1, 0,
            (struct sockaddr*)&from, &fromlen);

        if (rv == SOCKET_ERROR) { 
            cout << "recvfrom failed: " << WSAGetLastError() << endl;
            continue;
        }

        b[rv] = '\0';             // терминируем строку по количеству принятых байт
        string received(b);
        cout << "Received: " << received << " (length = " << received.size() << ")" << endl;

        string reply;
        if (received.size() % 4 == 0 && !received.empty()) {
            reply = swapHalves(received);
            cout << "Length is a multiple of 4, halves swapped: " << reply << endl;
        }
        else {
            reply = received;
            cout << "Length is not a multiple of 4, string unchanged." << endl;
        }

        // Отправляем ответ тому же клиенту (адрес from, длина fromlen)
        sendto(s, reply.c_str(), (int)reply.size(), 0,
            (struct sockaddr*)&from, fromlen);
    } 

    closesocket(s);   
    WSACleanup();     
    return 0;
}