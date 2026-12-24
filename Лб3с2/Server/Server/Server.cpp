#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iostream>
#include <string>
#pragma comment(lib, "ws2_32.lib")
using namespace std;


static const int SERVER_PORT = 1280;

static const int MAX_REQUEST = 255;

//запись о книге
struct Book {
    int regNumber;
    string author;
    string title;
    int year;
    string publisher;
    int pages;
};

//список создается один раз и потоки только читают его поэтому синхронизация не нужна
static const Book library[] = {
    { 1001, "Вейер Э.",       "Марсианин",                      2011, "АСТ",    480  },
    { 1002, "Вейер Э.",       "Артемида",                       2017, "АСТ",    416  },
    { 1003, "Кинг С.",        "Сияние",                         1977, "АСТ",    544  },
    { 1004, "Кинг С.",        "Оно",                            1986, "АСТ",    1248 },
    { 1005, "Кинг С.",        "Мизери",                         1987, "Эксмо",  384  },
    { 1006, "Браун Д.",       "Код да Винчи",                   2003, "АСТ",    576  },
    { 1007, "Кристи А.",      "Убийство в Восточном экспрессе", 1934, "Эксмо",  320  },
    { 1008, "Оруэлл Дж.",     "1984",                           1949, "Азбука", 320  },
    { 1009, "Сапковский А.",  "Ведьмак",                        1989, "Эксмо",  256  },
    { 1010, "Дойл А.К.",      "Собака Баскервилей",             1902, "Азбука", 288  }
};
static const int libraryCount = sizeof(library) / sizeof(library[0]);

//перевод строки в верхний регистр для сравнения без учета регистра
string toUpperUtf8(const string& text) {

    wchar_t wide[MAX_REQUEST + 1];
    char result[MAX_REQUEST * 3 + 1];

    if (text.empty() || text.size() > MAX_REQUEST) return text;

    //флаг не пропускает строки с неверной кодировкой
    int wideLen = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
        text.c_str(), (int)text.size(),
        wide, MAX_REQUEST);
    if (wideLen <= 0) return text;

    CharUpperBuffW(wide, wideLen);

    int resultLen = WideCharToMultiByte(CP_UTF8, 0, wide, wideLen,
        result, sizeof(result) - 1, NULL, NULL);
    if (resultLen <= 0) return text;

    return string(result, resultLen);
}

//удаление пробелов и переводов строки по краям
string trim(const string& text) {
    size_t begin = text.find_first_not_of(" \t\r\n");
    if (begin == string::npos) return "";
    size_t end = text.find_last_not_of(" \t\r\n");
    return text.substr(begin, end - begin + 1);
}

//фамилия это часть поля автор до первого пробела
string surnameOf(const string& author) {
    size_t space = author.find(' ');
    if (space == string::npos) return author;
    return author.substr(0, space);
}

//оформление одной книги в строку ответа
string formatBook(const Book& book) {
    return "Рег. номер: " + to_string(book.regNumber)
        + " | Автор: " + book.author
        + " | Название: " + book.title
        + " | Год: " + to_string(book.year)
        + " | Издательство: " + book.publisher
        + " | Страниц: " + to_string(book.pages) + "\n";
}

//формирование ответа на запрос клиента
string findBooks(const string& query) {
    string wanted = toUpperUtf8(trim(query));
    string books;
    int found = 0;

    for (int i = 0; i < libraryCount; i++) {
        string surname = toUpperUtf8(surnameOf(library[i].author));
        if (surname == wanted) {
            found++;
            books += formatBook(library[i]);
        }
    }

    if (found == 0) return "Книги указанного автора не найдены\n";
    return "Найдено книг: " + to_string(found) + "\n" + books;
}

//прием ровно len байт 
bool recvAll(SOCKET s, char* data, int len) {
    int got = 0;
    while (got < len) {
        int n = recv(s, data + got, len - got, 0);
        if (n <= 0) return false;
        got += n;
    }
    return true;
}

//передача всего буфера целиком
bool sendAll(SOCKET s, const char* data, int len) {
    int sent = 0;
    while (sent < len) {
        int n = send(s, data + sent, len - sent, 0);
        if (n == SOCKET_ERROR) return false;
        sent += n;
    }
    return true;
}

//отправка ответа клиенту сначала длина затем текст одним пакетом
bool sendAnswer(SOCKET s, const string& answer) {
    unsigned int netLen = htonl((unsigned int)answer.size());
    string packet((char*)&netLen, sizeof(netLen));
    packet += answer;
    return sendAll(s, packet.data(), (int)packet.size());
}

//чтение запроса клиента сначала длина затем текст
bool receiveQuery(SOCKET s, string& query) {
    unsigned int netLen = 0;
    if (!recvAll(s, (char*)&netLen, sizeof(netLen))) return false;

    unsigned int len = ntohl(netLen);
    if (len == 0 || len > MAX_REQUEST) return false;

    char buf[MAX_REQUEST + 1];
    if (!recvAll(s, buf, (int)len)) return false;

    query.assign(buf, len);
    return true;
}

//функция ведомого потока обслуживает одного клиента
DWORD WINAPI ThreadFunc(LPVOID param) {

    //забираем свою копию дескриптора и освобождаем память
    SOCKET s2 = *(SOCKET*)param;
    delete (SOCKET*)param;

    cout << "thread started, socket = " << s2 << endl;

    //цикл работает пока клиент не закроет соединение или не произойдет ошибка
    string query;
    while (receiveQuery(s2, query)) {
        cout << "socket " << s2 << " query: " << query << endl;
        Sleep(5000);
        if (!sendAnswer(s2, findBooks(query))) break;
    }

    cout << "socket " << s2 << " closed" << endl;
    closesocket(s2);
    return 0;
}

int main() {

    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) return 1;

    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) { WSACleanup(); return 1; }

    sockaddr_in local_addr;
    memset(&local_addr, 0, sizeof(local_addr));
    local_addr.sin_family = AF_INET;
    local_addr.sin_port = htons(SERVER_PORT);
    local_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(s, (sockaddr*)&local_addr, sizeof(local_addr)) == SOCKET_ERROR) {
        cout << "bind failed: " << WSAGetLastError() << endl;
        closesocket(s); WSACleanup(); return 1;
    }

    if (listen(s, SOMAXCONN) == SOCKET_ERROR) {
        cout << "listen: " << WSAGetLastError() << endl;
        closesocket(s); WSACleanup(); return 1;
    }

    cout << "Server receive ready" << endl << endl;

    while (true) {
        sockaddr_in client_addr;
        //размер восстанавливаем перед каждым accept
        int client_addr_size = sizeof(client_addr);
        SOCKET client_socket = accept(s, (sockaddr*)&client_addr, &client_addr_size);

        //при ошибке accept возвращает invalid socket
        if (client_socket == INVALID_SOCKET) {
            cout << "accept: " << WSAGetLastError() << endl;
            break;
        }

        //каждому потоку своя копия дескриптора
        SOCKET* arg = new SOCKET(client_socket);
        HANDLE h = CreateThread(NULL, 0, ThreadFunc, arg, 0, NULL);
        if (h) {
            CloseHandle(h);
        }
        else {
            closesocket(client_socket);
            delete arg;
        }
    }

    closesocket(s);
    WSACleanup();
    return 0;
}