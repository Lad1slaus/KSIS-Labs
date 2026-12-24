#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iostream>
#include <string>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

//порт и адрес сервера
static const int SERVER_PORT = 1280;
static const char* SERVER_IP = "127.0.0.1";

//максимальная длина запроса и ответа
static const int MAX_REQUEST = 255;
static const unsigned int MAX_ANSWER = 1000000;

//прием ровно len байт так как tcp это поток без границ сообщений
bool recvAll(SOCKET s, char* data, int len) {
    int got = 0;
    while (got < len) {
        int n = recv(s, data + got, len - got, 0);
        if (n <= 0) return false;
        got += n;
    }
    return true;
}

//отправка запроса сначала длина затем текст одним пакетом
bool sendQuery(SOCKET s, const string& query) {
    unsigned int netLen = htonl((unsigned int)query.size());
    string packet((char*)&netLen, sizeof(netLen));
    packet += query;
    return send(s, packet.data(), (int)packet.size(), 0) != SOCKET_ERROR;
}

//получение ответа сначала длина затем ровно столько байт
bool receiveAnswer(SOCKET s, string& answer) {
    unsigned int netLen = 0;
    if (!recvAll(s, (char*)&netLen, sizeof(netLen))) return false;

    unsigned int len = ntohl(netLen);
    if (len > MAX_ANSWER) {
        cout << "Некорректная длина ответа" << endl;
        return false;
    }

    answer.assign(len, '\0');
    if (len == 0) return true;
    return recvAll(s, &answer[0], (int)len);
}

int main() {
    //консоль работает в utf восемь как и сервер
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) return 1;

    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) { WSACleanup(); return 1; }

    sockaddr_in dest_addr;
    memset(&dest_addr, 0, sizeof(dest_addr));
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_port = htons(SERVER_PORT);
    inet_pton(AF_INET, SERVER_IP, &dest_addr.sin_addr);

    //соединение устанавливается один раз до цикла
    if (connect(s, (sockaddr*)&dest_addr, sizeof(dest_addr)) == SOCKET_ERROR) {
        cout << "connect: " << WSAGetLastError() << endl;
        closesocket(s); WSACleanup(); return 1;
    }

    string line;
    while (true) {
        cout << "Введите фамилию автора (пустая строка для выхода):" << endl;
        if (!getline(cin, line)) break;

        //убираем возможный символ возврата каретки
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) {
            line.pop_back();
        }
        if (line.empty()) break;

        if (line.size() > MAX_REQUEST) {
            cout << "Слишком длинный запрос" << endl;
            continue;
        }

        if (!sendQuery(s, line)) break;

        string answer;
        if (!receiveAnswer(s, answer)) break;

        cout << "Полученный ответ:" << endl << answer << endl;
    }

    shutdown(s, SD_SEND);
    closesocket(s);
    WSACleanup();
    return 0;
}