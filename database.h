#ifndef DATABASE_H
#define DATABASE_H

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <vector>
#include "contact.h"

class DatabaseManager {
public:
    DatabaseManager();
    ~DatabaseManager();

    bool connectToDatabase(const QString& host, const QString& databaseName,
                           const QString& username, const QString& password);
    void disconnect();

    bool createTables();
    bool isConnected();
    bool saveContact(const Contact& contact);
    std::vector<Contact> getAllContacts();
    bool updateContact(int id, const Contact& contact);
    bool deleteContact(int id);
    std::vector<Contact> searchContacts(const QString& query);
    void sortContactsByField(int fieldIndex);

private:
    QSqlDatabase database;
    int getNextId();
};

#endif // DATABASE_H
