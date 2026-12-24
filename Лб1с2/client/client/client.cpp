#include <winsock2.h>
#include <ws2tcpip.h>   // добавили — для inet_pton
#include <iostream>
#include <cstdlib>
#include <cstring>

using namespace std;

#pragma comment(lib, "ws2_32.lib") // 

int main() {
    WORD wVersionRequested;
    WSADATA wsaData;

    // Инициализация WinSock версии 2.2
    wVersionRequested = MAKEWORD(2, 2);
    if (WSAStartup(wVersionRequested, &wsaData) != 0) {
        cout << "WSAStartup error" << endl;
        return 1;
    }

    // Заполняем структуру адреса сервера
    struct sockaddr_in peer;
    peer.sin_family = AF_INET;
    peer.sin_port = htons(1280);

    // Клиент и сервер запускаются на одном компьютере,
    // поэтому используем адрес 127.0.0.1
    // Преобразуем строку в бинарный адрес (замена устаревшей inet_addr)
    inet_pton(AF_INET, "127.0.0.1", &peer.sin_addr);

    // Создаем сокет потока (TCP)
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) {
        cout << "socket: " << WSAGetLastError() << endl;
        WSACleanup();
        return 1;
    }

    // Устанавливаем соединение с сервером
    if (connect(s, (struct sockaddr*)&peer, sizeof(peer)) == SOCKET_ERROR) {
        cout << "connect: " << WSAGetLastError() << endl;
        closesocket(s);
        WSACleanup();
        return 1;
    }

    char buf[255];
    char b[255];

    // Цикл ввода слов пользователем; для выхода вводим пустую строку
    while (true) {
        cout << "Enter a word (empty line to exit): ";
        cin.getline(buf, 100, '\n');

        // Пустая строка завершает работу клиента
        if (strlen(buf) == 0) {
            break;
        }

        // Отправляем слово серверу
        send(s, buf, (int)strlen(buf), 0);

        // Принимаем ответ сервера
        int n = recv(s, b, sizeof(b) - 1, 0);

        if (n > 0) {
            // Терминируем строку по количеству принятых байт
            b[n] = '\0';
            cout << "Server response: " << b << endl;
        }
        else if (n == 0) {
            cout << "Server closed connection" << endl;
            break;
        }
        else {
            cout << "recv: " << WSAGetLastError() << endl;
            break;
        }
    }

    // Закрываем сокет и освобождаем ресурсы WinSock
    closesocket(s);
    WSACleanup();

    return 0;
}