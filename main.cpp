#include "client_manager.h"
#include <iostream>
#include <windows.h>
#include <fstream>
#include <sstream>
#include <string>

//Функция для чтения параметров из config.ini.
std::string getConnectionString() {
    std::ifstream file("config.ini");
    if (!file.is_open()) {
        throw std::runtime_error("Не найден файл config.ini в папке с программой!");
    }

    std::string line;
    std::string host, port, dbname, user, password;

    while (std::getline(file, line)) {
        size_t start = line.find_first_not_of(" \t");
        if (start == std::string::npos) continue;
        line = line.substr(start);

        if (line[0] == '[' || line[0] == '#') continue;

        size_t eqPos = line.find('=');
        if (eqPos == std::string::npos) continue;

        std::string key = line.substr(0, eqPos);
        std::string value = line.substr(eqPos + 1);

        key.erase(0, key.find_first_not_of(" \t"));
        key.erase(key.find_last_not_of(" \t") + 1);
        value.erase(0, value.find_first_not_of(" \t"));
        value.erase(value.find_last_not_of(" \t") + 1);

        if (key == "host") host = value;
        else if (key == "port") port = value;
        else if (key == "dbname") dbname = value;
        else if (key == "user") user = value;
        else if (key == "password") password = value;
    }

    if (host.empty() || dbname.empty() || user.empty() || password.empty()) {
        throw std::runtime_error("В config.ini не хватает параметров!");
    }

    if (port.empty()) port = "5432";

    return "host=" + host + " port=" + port + " dbname=" + dbname +
        " user=" + user + " password=" + password;
}

void printClient(const Client& client) {
    std::cout << "ID: " << client.id << std::endl;
    std::cout << "Имя: " << client.firstName << std::endl;
    std::cout << "Фамилия: " << client.lastName << std::endl;
    std::cout << "Email: " << client.email << std::endl;
    std::cout << "Телефоны: ";
    if (client.phones.empty()) {
        std::cout << "нет" << std::endl;
    }
    else {
        for (const auto& phone : client.phones) {
            std::cout << phone << " ";
        }
        std::cout << std::endl;
    }
    std::cout << "------------------------" << std::endl;
}

void printClients(const std::vector<Client>& clients) {
    if (clients.empty()) {
        std::cout << "Клиенты не найдены" << std::endl;
        return;
    }
    for (const auto& client : clients) {
        printClient(client);
    }
}

int main() {
    //Весь проект и соединение с PostgreSQL используют UTF-8.
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);

    try {
        //Читаем подключения из config.ini.
        std::string connString = getConnectionString();

        std::cout << "|Подключение к базе данных.|" << std::endl;
        std::cout << "Чтение параметров из config.ini..." << std::endl;
        ClientManager manager(connString);
        std::cout << "Подключение успешно! Структура БД создана." << std::endl << std::endl;

        std::cout << "|Добавление клиента.|" << std::endl;
        int id1 = manager.addClient("Иван", "Петров", "ivan@mail.ru");
        std::cout << "Добавлен клиент с ID: " << id1 << std::endl;

        int id2 = manager.addClient("Мария", "Иванова", "maria@mail.ru");
        std::cout << "Добавлен клиент с ID: " << id2 << std::endl;

        int id3 = manager.addClient("Петр", "Сидоров", "petr@mail.ru");
        std::cout << "Добавлен клиент с ID: " << id3 << std::endl << std::endl;

        std::cout << "|Добавление телефонов.|" << std::endl;
        manager.addPhone(id1, "+7-999-111-2233");
        manager.addPhone(id1, "+7-999-111-2244");
        manager.addPhone(id2, "+7-999-222-3344");
        std::cout << "Телефоны добавлены." << std::endl << std::endl;

        std::cout << "|Все клиенты.|" << std::endl;
        auto allClients = manager.getAllClients();
        printClients(allClients);

        std::cout << "|Поиск клиента.|" << std::endl;
        std::cout << "Поиск по 'Иван':" << std::endl;
        auto found = manager.findClients("Иван");
        printClients(found);

        std::cout << "Поиск по '999-111':" << std::endl;
        found = manager.findClients("999-111");
        printClients(found);

        std::cout << "|Обновление клиента.|" << std::endl;
        std::cout << "Обновляем клиента с ID " << id2 << std::endl;
        manager.updateClient(id2, "Мария", "Иванова-Петрова", "maria.new@mail.ru");
        auto client = manager.getClient(id2);
        if (client) {
            printClient(*client);
        }

        std::cout << "|Удаление телефона.|" << std::endl;
        std::cout << "Удаляем телефон +7-999-111-2244 у клиента " << id1 << std::endl;
        manager.deletePhone(id1, "+7-999-111-2244");
        client = manager.getClient(id1);
        if (client) {
            printClient(*client);
        }

        std::cout << "|Удаление клиента.|" << std::endl;
        std::cout << "Удаляем клиента с ID " << id3 << std::endl;
        manager.deleteClient(id3);
        std::cout << "Все клиенты после удаления:" << std::endl;
        allClients = manager.getAllClients();
        printClients(allClients);

        std::cout << "|Демонстрация завершена.|" << std::endl;
    }
    catch (const pqxx::sql_error& e) {
        std::cerr << "Ошибка базы данных: " << e.what() << std::endl;

        std::cerr << "SQL запрос: " << e.query() << std::endl;

        //Специфические ошибки.
        std::string errorMsg = e.what();
        if (errorMsg.find("duplicate key") != std::string::npos) {
            std::cerr << "Нарушение уникальности - возможно, такой email или телефон уже существует" << std::endl;
        }
        else if (errorMsg.find("foreign key") != std::string::npos) {
            std::cerr << "Ошибка внешнего ключа - возможно, клиент не найден" << std::endl;
        }

        std::cerr << "\nПроверьте параметры в config.ini!" << std::endl;
        return 1;
    }
    catch (const std::runtime_error& e) {
        //Пользовательские ошибоки.
        std::cerr << "Ошибка: " << e.what() << std::endl;
        return 1;
    }
    catch (const std::exception& e) {
        //Остальные ошибоки.
        std::cerr << "Неизвестная ошибка: " << e.what() << std::endl;
        return 1;
    }

    system("pause");
    return 0;
}