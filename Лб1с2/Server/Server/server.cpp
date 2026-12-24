#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <cstdlib>
#include <cstring>
#include <cctype>

using namespace std;

#pragma comment(lib, "ws2_32.lib")

// Функция проверяет, является ли строка палиндромом
bool isPalindrome(const char* str, int len) {
    int left = 0;
    int right = len - 1;

    while (left < right) {
        // Приводим символы к нижнему регистру для корректного сравнения
        char c1 = (char)tolower((unsigned char)str[left]);
        char c2 = (char)tolower((unsigned char)str[right]);

        if (c1 != c2) {
            return false;
        }

        left++;
        right--;
    }

    return true;
}

int main() {
    WORD wVersionRequested;
    WSADATA wsaData;

    // Инициализация WinSock версии 2.2
    wVersionRequested = MAKEWORD(2, 2);
    if (WSAStartup(wVersionRequested, &wsaData) != 0) {
        cout << "WSAStartup error" << endl;
        return 1;
    }

    // Создаем сокет потока (TCP)
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP); // семейство адресов, потоковый сокет, явно указываем протокол TCP
    if (s == INVALID_SOCKET) {
        cout << "socket: " << WSAGetLastError() << endl;
        WSACleanup();
        return 1;
    }

    // Разрешаем повторное использование адреса после остановки сервера
    BOOL reuse = TRUE;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&reuse, sizeof(reuse)); // С SO_REUSEADDR сервер сможет привязаться к порту, даже если он «висит» в TIME_WAIT.

    // Заполняем структуру локального адреса
    struct sockaddr_in local;
    local.sin_family = AF_INET;
    local.sin_port = htons(1280); // преобразует номер порта в сетевой порядок байт
    local.sin_addr.s_addr = htonl(INADDR_ANY); // принимать подключения на любом IP-адресе этой машины

    // Привязываем сокет к локальному адресу
    if (bind(s, (struct sockaddr*)&local, sizeof(local)) == SOCKET_ERROR) {
        cout << "bind: " << WSAGetLastError() << endl;
        closesocket(s);
        WSACleanup();
        return 1;
    }

    // Переводим сокет в режим ожидания подключений
    if (listen(s, SOMAXCONN) == SOCKET_ERROR) { // SOMAXCONN — максимальный размер очереди
        cout << "listen: " << WSAGetLastError() << endl;
        closesocket(s);
        WSACleanup();
        return 1;
    }

    cout << "Server started, waiting for connections on port 1280..." << endl;

    // Основной цикл сервера: принимаем клиентов последовательно, одного за другим
    while (true) {
        // Структура хранит адрес подключившегося клиента
        struct sockaddr_in remote_addr;
        int size = sizeof(remote_addr);

        // Принимаем запрос на подключение, получаем новый сокет для обмена данными
        SOCKET s2 = accept(s, (struct sockaddr*)&remote_addr, &size);
        if (s2 == INVALID_SOCKET) {
            cout << "accept: " << WSAGetLastError() << endl;
            continue;
        }

        // Преобразуем адрес клиента в строку (замена устаревшей inet_ntoa)
        char ipStr[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &remote_addr.sin_addr, ipStr, sizeof(ipStr)); // Преобразуем бинарный IP клиента в строку и печатаем
        cout << "Client connected: " << ipStr << endl;

        char buf[255];
        int n;

        // Цикл обмена данными с текущим клиентом (можно передавать несколько слов подряд)
        while ((n = recv(s2, buf, sizeof(buf) - 1, 0)) > 0) { // Читает данные из сокета s2 в буфер buf
            // Терминируем строку по количеству принятых байт
            buf[n] = '\0';

            // Проверяем полученное слово на палиндром
            bool result = isPalindrome(buf, n);

            // Формируем текстовый ответ
            const char* answer = result ? "istina" : "lozh";

            // Отправляем результат клиенту
            send(s2, answer, (int)strlen(answer), 0);
        }

        // Закрываем сокет соединения с данным клиентом
        closesocket(s2);
        cout << "Client disconnected" << endl;

        // Возвращаемся к accept() для приема следующего клиента
    }

    // Закрываем слушающий сокет и освобождаем ресурсы WinSock
    closesocket(s);
    WSACleanup();

    return 0;
}