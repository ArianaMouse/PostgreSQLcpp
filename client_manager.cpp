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
    // Исключения просто пролетают наверх
    createTables();
}

int ClientManager::addClient(const std::string& firstName,
    const std::string& lastName,
    const std::string& email) {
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

bool ClientManager::addPhone(int clientId, const std::string& phone) {
    pqxx::work txn(conn);
    std::string query =
        "INSERT INTO phones (client_id, phone) VALUES (" +
        txn.quote(clientId) + ", " +
        txn.quote(phone) + ")";
    txn.exec(query);
    txn.commit();
    return true;
}

bool ClientManager::updateClient(int clientId,
    const std::string& firstName,
    const std::string& lastName,
    const std::string& email) {
    pqxx::work txn(conn);
    std::string query =
        "UPDATE clients SET "
        "first_name = " + txn.quote(firstName) + ", "
        "last_name = " + txn.quote(lastName) + ", "
        "email = " + txn.quote(email) + " "
        "WHERE id = " + txn.quote(clientId);

    pqxx::result result = txn.exec(query);
    txn.commit();

    // Если ни одна запись не была обновлена - клиент не найден
    if (result.affected_rows() == 0) {
        throw std::runtime_error("Клиент с ID " + std::to_string(clientId) + " не найден");
    }

    return true;
}

bool ClientManager::deletePhone(int clientId, const std::string& phone) {
    pqxx::work txn(conn);
    std::string query =
        "DELETE FROM phones "
        "WHERE client_id = " + txn.quote(clientId) +
        " AND phone = " + txn.quote(phone);

    pqxx::result result = txn.exec(query);
    txn.commit();

    if (result.affected_rows() == 0) {
        throw std::runtime_error("Телефон не найден у клиента с ID " + std::to_string(clientId));
    }

    return true;
}

bool ClientManager::deleteClient(int clientId) {
    pqxx::work txn(conn);
    std::string query = "DELETE FROM clients WHERE id = " + txn.quote(clientId);

    pqxx::result result = txn.exec(query);
    txn.commit();

    if (result.affected_rows() == 0) {
        throw std::runtime_error("Клиент с ID " + std::to_string(clientId) + " не найден");
    }

    return true;
}

std::vector<Client> ClientManager::findClients(const std::string& searchTerm) {
    std::vector<Client> clients;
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

    return clients;
}

std::vector<Client> ClientManager::getAllClients() {
    std::vector<Client> clients;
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

    return clients;
}

std::optional<Client> ClientManager::getClient(int clientId) {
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