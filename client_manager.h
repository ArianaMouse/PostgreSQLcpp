#pragma once

#include <iostream>
#include <pqxx/pqxx>
#include <string>
#include <vector>
#include <map>
#include <optional>

struct Client {
    int id;
    std::string firstName;
    std::string lastName;
    std::string email;
    std::vector<std::string> phones;
};

class ClientManager {
private:
    pqxx::connection conn;

    void createTables();
    bool clientExists(int clientId);

public:
    ClientManager(const std::string& connectionString);
    void initDatabase();
    int addClient(const std::string& firstName, const std::string& lastName, const std::string& email);
    bool addPhone(int clientId, const std::string& phone);
    bool updateClient(int clientId, const std::string& firstName, const std::string& lastName, const std::string& email);
    bool deletePhone(int clientId, const std::string& phone);
    bool deleteClient(int clientId);
    std::vector<Client> findClients(const std::string& searchTerm);
    std::vector<Client> getAllClients();
    std::optional<Client> getClient(int clientId);
    ~ClientManager() = default;
};