// Лаб3.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//

#include <iostream>
#include <string>
#include <cstdlib>
#include <ctime>

using namespace std;

// Функция вычисления CRC-6-ITU
string crc6_itu(string data) {
    string generator = "1000011"; // полином
    int w = generator.length() - 1;

    // добавляем W нулей
    string padded = data + string(w, '0');

    for (int i = 0; i < data.length(); i++) {
        if (padded[i] == '1') {
            for (int j = 0; j < generator.length(); j++) {
                padded[i + j] = (padded[i + j] == generator[j]) ? '0' : '1'; // XOR
            }
        }
    }

    // остаток (CRC)
    return padded.substr(padded.length() - w);
}

// Генерация случайной последовательности
string generate_sequence(int k) {
    string result = "";
    for (int i = 0; i < k; i++) {
        result += (rand() % 2) ? '1' : '0';
    }
    return result;
}

int main() {
    setlocale(LC_ALL, "ru");
    srand(time(0));

    int K = 1000;

    // 1. Генерация данных
    string data = generate_sequence(K);
    cout << "Исходные данные : "
        << data.substr(0, 50) << "...\n";

    // 2. Вычисление CRC
    string crc = crc6_itu(data);
    cout << "CRC: " << crc << endl;

    // 3. Добавление CRC
    string transmitted = data + crc;

    // 4. Проверка
    string check = crc6_itu(transmitted);
    cout << "Проверка : " << check << endl;

    return 0;
}

// Запуск программы: CTRL+F5 или меню "Отладка" > "Запуск без отладки"
// Отладка программы: F5 или меню "Отладка" > "Запустить отладку"

// Советы по началу работы 
//   1. В окне обозревателя решений можно добавлять файлы и управлять ими.
//   2. В окне Team Explorer можно подключиться к системе управления версиями.
//   3. В окне "Выходные данные" можно просматривать выходные данные сборки и другие сообщения.
//   4. В окне "Список ошибок" можно просматривать ошибки.
//   5. Последовательно выберите пункты меню "Проект" > "Добавить новый элемент", чтобы создать файлы кода, или "Проект" > "Добавить существующий элемент", чтобы добавить в проект существующие файлы кода.
//   6. Чтобы снова открыть этот проект позже, выберите пункты меню "Файл" > "Открыть" > "Проект" и выберите SLN-файл.
