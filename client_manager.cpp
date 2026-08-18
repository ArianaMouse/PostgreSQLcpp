#include "client_manager.h"
#include <iostream>
#include <sstream>

ClientManager::ClientManager(const std::string& connectionString)
    : conn(connectionString) {
    initDatabase();
}

void ClientManager::createTables() {
    pqxx::work txn(conn);

    txn.exec(
        "CREATE TABLE IF NOT EXISTS clients ("
        "    id SERIAL PRIMARY KEY,"
        "    first_name VARCHAR(100) NOT NULL,"
        "    last_name VARCHAR(100) NOT NULL,"
        "    email VARCHAR(255) UNIQUE NOT NULL"
        ")"
    );

    txn.exec(
        "CREATE TABLE IF NOT EXISTS phones ("
        "    id SERIAL PRIMARY KEY,"
        "    client_id INTEGER NOT NULL REFERENCES clients(id) ON DELETE CASCADE,"
        "    phone VARCHAR(20) NOT NULL,"
        "    UNIQUE(client_id, phone)"
        ")"
    );

    txn.exec("CREATE INDEX IF NOT EXISTS idx_clients_email ON clients(email)");
    txn.exec("CREATE INDEX IF NOT EXISTS idx_clients_name ON clients(first_name, last_name)");
    txn.exec("CREATE INDEX IF NOT EXISTS idx_phones_phone ON phones(phone)");

    txn.commit();
}

void ClientManager::initDatabase() {
    try {
        createTables();
    }
    catch (const pqxx::sql_error& e) {
        std::cerr << "Ошибка создания таблиц: " << e.what() << std::endl;
        throw;
    }
}

bool ClientManager::clientExists(int clientId) {
    pqxx::work txn(conn);
    std::string query = "SELECT id FROM clients WHERE id = " + txn.quote(clientId);
    pqxx::result result = txn.exec(query);
    return !result.empty();
}

int ClientManager::addClient(const std::string& firstName,
    const std::string& lastName,
    const std::string& email) {
    try {
        pqxx::work txn(conn);

        std::string query =
            "INSERT INTO clients (first_name, last_name, email) "
            "VALUES (" + txn.quote(firstName) + ", " +
            txn.quote(lastName) + ", " +
            txn.quote(email) + ") "
            "RETURNING id";

        pqxx::result result = txn.exec(query);
        txn.commit();

        return result[0][0].as<int>();
    }
    catch (const pqxx::sql_error& e) {
        std::cerr << "Ошибка добавления клиента: " << e.what() << std::endl;
        return -1;
    }
}

bool ClientManager::addPhone(int clientId, const std::string& phone) {
    try {
        if (!clientExists(clientId)) {
            std::cerr << "Клиент с ID " << clientId << " не найден" << std::endl;
            return false;
        }

        pqxx::work txn(conn);
        std::string query =
            "INSERT INTO phones (client_id, phone) VALUES (" +
            txn.quote(clientId) + ", " +
            txn.quote(phone) + ")";
        txn.exec(query);
        txn.commit();
        return true;
    }
    catch (const pqxx::sql_error& e) {
        if (std::string(e.what()).find("duplicate key") != std::string::npos) {
            std::cerr << "Этот телефон уже существует у клиента" << std::endl;
        }
        else {
            std::cerr << "Ошибка добавления телефона: " << e.what() << std::endl;
        }
        return false;
    }
}

bool ClientManager::updateClient(int clientId,
    const std::string& firstName,
    const std::string& lastName,
    const std::string& email) {
    try {
        if (!clientExists(clientId)) {
            std::cerr << "Клиент с ID " << clientId << " не найден" << std::endl;
            return false;
        }

        pqxx::work txn(conn);
        std::string query =
            "UPDATE clients SET "
            "first_name = " + txn.quote(firstName) + ", "
            "last_name = " + txn.quote(lastName) + ", "
            "email = " + txn.quote(email) + " "
            "WHERE id = " + txn.quote(clientId);
        txn.exec(query);
        txn.commit();
        return true;
    }
    catch (const pqxx::sql_error& e) {
        std::cerr << "Ошибка обновления клиента: " << e.what() << std::endl;
        return false;
    }
}

bool ClientManager::deletePhone(int clientId, const std::string& phone) {
    try {
        if (!clientExists(clientId)) {
            std::cerr << "Клиент с ID " << clientId << " не найден" << std::endl;
            return false;
        }

        pqxx::work txn(conn);
        std::string query =
            "DELETE FROM phones "
            "WHERE client_id = " + txn.quote(clientId) +
            " AND phone = " + txn.quote(phone);
        txn.exec(query);
        txn.commit();
        return true;
    }
    catch (const pqxx::sql_error& e) {
        std::cerr << "Ошибка удаления телефона: " << e.what() << std::endl;
        return false;
    }
}

bool ClientManager::deleteClient(int clientId) {
    try {
        if (!clientExists(clientId)) {
            std::cerr << "Клиент с ID " << clientId << " не найден" << std::endl;
            return false;
        }

        pqxx::work txn(conn);
        std::string query = "DELETE FROM clients WHERE id = " + txn.quote(clientId);
        txn.exec(query);
        txn.commit();
        return true;
    }
    catch (const pqxx::sql_error& e) {
        std::cerr << "Ошибка удаления клиента: " << e.what() << std::endl;
        return false;
    }
}

std::vector<Client> ClientManager::findClients(const std::string& searchTerm) {
    std::vector<Client> clients;

    try {
        pqxx::work txn(conn);

        std::string query =
            "SELECT DISTINCT c.id, c.first_name, c.last_name, c.email "
            "FROM clients c "
            "LEFT JOIN phones p ON c.id = p.client_id "
            "WHERE c.first_name ILIKE " + txn.quote("%" + searchTerm + "%") +
            " OR c.last_name ILIKE " + txn.quote("%" + searchTerm + "%") +
            " OR c.email ILIKE " + txn.quote("%" + searchTerm + "%") +
            " OR p.phone ILIKE " + txn.quote("%" + searchTerm + "%");

        pqxx::result result = txn.exec(query);

        for (const auto& row : result) {
            Client client;
            client.id = row["id"].as<int>();
            client.firstName = row["first_name"].as<std::string>();
            client.lastName = row["last_name"].as<std::string>();
            client.email = row["email"].as<std::string>();

            std::string phonesQuery = "SELECT phone FROM phones WHERE client_id = " + txn.quote(client.id);
            pqxx::result phonesResult = txn.exec(phonesQuery);

            for (const auto& phoneRow : phonesResult) {
                client.phones.push_back(phoneRow["phone"].as<std::string>());
            }

            clients.push_back(client);
        }

    }
    catch (const pqxx::sql_error& e) {
        std::cerr << "Ошибка поиска клиентов: " << e.what() << std::endl;
    }

    return clients;
}

std::vector<Client> ClientManager::getAllClients() {
    std::vector<Client> clients;

    try {
        pqxx::work txn(conn);
        pqxx::result result = txn.exec(
            "SELECT id, first_name, last_name, email FROM clients ORDER BY id"
        );

        for (const auto& row : result) {
            Client client;
            client.id = row["id"].as<int>();
            client.firstName = row["first_name"].as<std::string>();
            client.lastName = row["last_name"].as<std::string>();
            client.email = row["email"].as<std::string>();

            std::string phonesQuery = "SELECT phone FROM phones WHERE client_id = " + txn.quote(client.id);
            pqxx::result phonesResult = txn.exec(phonesQuery);

            for (const auto& phoneRow : phonesResult) {
                client.phones.push_back(phoneRow["phone"].as<std::string>());
            }

            clients.push_back(client);
        }

    }
    catch (const pqxx::sql_error& e) {
        std::cerr << "Ошибка получения клиентов: " << e.what() << std::endl;
    }

    return clients;
}

std::optional<Client> ClientManager::getClient(int clientId) {
    try {
        pqxx::work txn(conn);
        std::string query = "SELECT id, first_name, last_name, email FROM clients WHERE id = " + txn.quote(clientId);
        pqxx::result result = txn.exec(query);

        if (result.empty()) {
            return std::nullopt;
        }

        Client client;
        client.id = result[0]["id"].as<int>();
        client.firstName = result[0]["first_name"].as<std::string>();
        client.lastName = result[0]["last_name"].as<std::string>();
        client.email = result[0]["email"].as<std::string>();

        std::string phonesQuery = "SELECT phone FROM phones WHERE client_id = " + txn.quote(client.id);
        pqxx::result phonesResult = txn.exec(phonesQuery);

        for (const auto& phoneRow : phonesResult) {
            client.phones.push_back(phoneRow["phone"].as<std::string>());
        }

        return client;

    }
    catch (const pqxx::sql_error& e) {
        std::cerr << "Ошибка получения клиента: " << e.what() << std::endl;
        return std::nullopt;
    }
}