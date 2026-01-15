#include "database.h"
#include <QSqlRecord>

DatabaseManager::DatabaseManager() {}

DatabaseManager::~DatabaseManager() {
    if (database.isOpen()) {
        database.close();
    }
}

bool DatabaseManager::connectToDatabase(const QString& host, const QString& databaseName,
                                        const QString& username, const QString& password) {
    database = QSqlDatabase::addDatabase("QPSQL");
    database.setHostName(host);
    database.setDatabaseName(databaseName);
    database.setUserName(username);
    database.setPassword(password);
    database.setPort(5432);

    if (!database.open()) {
        QMessageBox::critical(nullptr, "Ошибка",
                              "Не удалось подключиться к базе данных:\n" + database.lastError().text());
        return false;
    }

    return true;
}

void DatabaseManager::disconnect() {
    if (database.isOpen()) {
        database.close();
    }
}

bool DatabaseManager::createTables() {
    QSqlQuery query(database);

    // Создаем таблицу contacts
    QString createContactsTable = R"(
        CREATE TABLE IF NOT EXISTS contacts (
            id SERIAL PRIMARY KEY,
            last_name VARCHAR(100) NOT NULL,
            first_name VARCHAR(100) NOT NULL,
            middle_name VARCHAR(100),
            address TEXT,
            birth_date VARCHAR(10),
            email VARCHAR(100) NOT NULL UNIQUE,
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
        )
    )";

    if (!query.exec(createContactsTable)) {
        QMessageBox::critical(nullptr, "Ошибка",
                              "Не удалось создать таблицу contacts:\n" + query.lastError().text());
        return false;
    }

    // Создаем таблицу phone_numbers
    QString createPhonesTable = R"(
        CREATE TABLE IF NOT EXISTS phone_numbers (
            id SERIAL PRIMARY KEY,
            contact_id INTEGER REFERENCES contacts(id) ON DELETE CASCADE,
            phone_number VARCHAR(20) NOT NULL,
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
        )
    )";

    if (!query.exec(createPhonesTable)) {
        QMessageBox::critical(nullptr, "Ошибка",
                              "Не удалось создать таблицу phone_numbers:\n" + query.lastError().text());
        return false;
    }

    return true;
}
bool DatabaseManager::isConnected() {
    return database.isOpen();
}
bool DatabaseManager::saveContact(const Contact& contact) {
    QSqlQuery query(database);

    // Вставляем контакт
    query.prepare("INSERT INTO contacts (last_name, first_name, middle_name, address, birth_date, email) "
                  "VALUES (:last_name, :first_name, :middle_name, :address, :birth_date, :email)");

    query.bindValue(":last_name", QString::fromStdString(contact.getLastName()));
    query.bindValue(":first_name", QString::fromStdString(contact.getFirstName()));
    query.bindValue(":middle_name", QString::fromStdString(contact.getMiddleName()));
    query.bindValue(":address", QString::fromStdString(contact.getAddress()));
    query.bindValue(":birth_date", QString::fromStdString(contact.getBirthDate()));
    query.bindValue(":email", QString::fromStdString(contact.getEmail()));

    if (!query.exec()) {
        QMessageBox::critical(nullptr, "Ошибка",
                              "Не удалось сохранить контакт:\n" + query.lastError().text());
        return false;
    }

    // Получаем ID нового контакта
    int contactId = query.lastInsertId().toInt();

    // Вставляем телефонные номера
    const auto& phones = contact.getPhoneNumbers();
    for (const auto& phone : phones) {
        QSqlQuery phoneQuery(database);
        phoneQuery.prepare("INSERT INTO phone_numbers (contact_id, phone_number) VALUES (:contact_id, :phone_number)");
        phoneQuery.bindValue(":contact_id", contactId);
        phoneQuery.bindValue(":phone_number", QString::fromStdString(phone));
        phoneQuery.exec();
    }

    return true;
}

std::vector<Contact> DatabaseManager::getAllContacts() {
    std::vector<Contact> contacts;
    QSqlQuery query(database);

    query.prepare(R"(
        SELECT c.id, c.last_name, c.first_name, c.middle_name, c.address, c.birth_date, c.email,
               STRING_AGG(p.phone_number, ', ') as phones
        FROM contacts c
        LEFT JOIN phone_numbers p ON c.id = p.contact_id
        GROUP BY c.id, c.last_name, c.first_name, c.middle_name, c.address, c.birth_date, c.email
        ORDER BY c.last_name, c.first_name
    )");

    if (!query.exec()) {
        QMessageBox::critical(nullptr, "Ошибка",
                              "Не удалось загрузить контакты:\n" + query.lastError().text());
        return contacts;
    }

    while (query.next()) {
        std::string lastName = query.value("last_name").toString().toStdString();
        std::string firstName = query.value("first_name").toString().toStdString();
        std::string middleName = query.value("middle_name").toString().toStdString();
        std::string address = query.value("address").toString().toStdString();
        std::string birthDate = query.value("birth_date").toString().toStdString();
        std::string email = query.value("email").toString().toStdString();

        std::string phonesStr = query.value("phones").toString().toStdString();
        std::vector<std::string> phoneNumbers;

        if (!phonesStr.empty()) {
            // Разделяем телефоны по запятой
            size_t start = 0;
            size_t end = phonesStr.find(", ");
            while (end != std::string::npos) {
                phoneNumbers.push_back(phonesStr.substr(start, end - start));
                start = end + 2;
                end = phonesStr.find(", ", start);
            }
            phoneNumbers.push_back(phonesStr.substr(start));
        }

        Contact contact(firstName, lastName, middleName, address, birthDate, email,
                        phoneNumbers.empty() ? "" : phoneNumbers[0]);

        // Добавляем остальные телефоны
        for (size_t i = 1; i < phoneNumbers.size(); ++i) {
            contact.addPhoneNumber(phoneNumbers[i]);
        }

        contacts.push_back(contact);
    }

    return contacts;
}

bool DatabaseManager::updateContact(int id, const Contact& contact) {
    QSqlQuery query(database);

    query.prepare("UPDATE contacts SET last_name = :last_name, first_name = :first_name, "
                  "middle_name = :middle_name, address = :address, birth_date = :birth_date, "
                  "email = :email WHERE id = :id");

    query.bindValue(":last_name", QString::fromStdString(contact.getLastName()));
    query.bindValue(":first_name", QString::fromStdString(contact.getFirstName()));
    query.bindValue(":middle_name", QString::fromStdString(contact.getMiddleName()));
    query.bindValue(":address", QString::fromStdString(contact.getAddress()));
    query.bindValue(":birth_date", QString::fromStdString(contact.getBirthDate()));
    query.bindValue(":email", QString::fromStdString(contact.getEmail()));
    query.bindValue(":id", id);

    if (!query.exec()) {
        QMessageBox::critical(nullptr, "Ошибка",
                              "Не удалось обновить контакт:\n" + query.lastError().text());
        return false;
    }

    // Удаляем старые телефоны и добавляем новые
    QSqlQuery deletePhonesQuery(database);
    deletePhonesQuery.prepare("DELETE FROM phone_numbers WHERE contact_id = :contact_id");
    deletePhonesQuery.bindValue(":contact_id", id);
    deletePhonesQuery.exec();

    const auto& phones = contact.getPhoneNumbers();
    for (const auto& phone : phones) {
        QSqlQuery phoneQuery(database);
        phoneQuery.prepare("INSERT INTO phone_numbers (contact_id, phone_number) VALUES (:contact_id, :phone_number)");
        phoneQuery.bindValue(":contact_id", id);
        phoneQuery.bindValue(":phone_number", QString::fromStdString(phone));
        phoneQuery.exec();
    }

    return true;
}

bool DatabaseManager::deleteContact(int id) {
    QSqlQuery query(database);
    query.prepare("DELETE FROM contacts WHERE id = :id");
    query.bindValue(":id", id);

    if (!query.exec()) {
        QMessageBox::critical(nullptr, "Ошибка",
                              "Не удалось удалить контакт:\n" + query.lastError().text());
        return false;
    }

    return true;
}

std::vector<Contact> DatabaseManager::searchContacts(const QString& queryStr) {
    std::vector<Contact> contacts;
    QSqlQuery query(database);

    query.prepare(R"(
        SELECT c.id, c.last_name, c.first_name, c.middle_name, c.address, c.birth_date, c.email,
               STRING_AGG(p.phone_number, ', ') as phones
        FROM contacts c
        LEFT JOIN phone_numbers p ON c.id = p.contact_id
        WHERE c.last_name ILIKE :search OR c.first_name ILIKE :search OR
              c.middle_name ILIKE :search OR c.email ILIKE :search
        GROUP BY c.id, c.last_name, c.first_name, c.middle_name, c.address, c.birth_date, c.email
        ORDER BY c.last_name, c.first_name
    )");

    query.bindValue(":search", "%" + queryStr + "%");

    if (!query.exec()) {
        return contacts;
    }

    while (query.next()) {
        std::string lastName = query.value("last_name").toString().toStdString();
        std::string firstName = query.value("first_name").toString().toStdString();
        std::string middleName = query.value("middle_name").toString().toStdString();
        std::string address = query.value("address").toString().toStdString();
        std::string birthDate = query.value("birth_date").toString().toStdString();
        std::string email = query.value("email").toString().toStdString();

        std::string phonesStr = query.value("phones").toString().toStdString();
        std::vector<std::string> phoneNumbers;

        if (!phonesStr.empty()) {
            size_t start = 0;
            size_t end = phonesStr.find(", ");
            while (end != std::string::npos) {
                phoneNumbers.push_back(phonesStr.substr(start, end - start));
                start = end + 2;
                end = phonesStr.find(", ", start);
            }
            phoneNumbers.push_back(phonesStr.substr(start));
        }

        Contact contact(firstName, lastName, middleName, address, birthDate, email,
                        phoneNumbers.empty() ? "" : phoneNumbers[0]);

        for (size_t i = 1; i < phoneNumbers.size(); ++i) {
            contact.addPhoneNumber(phoneNumbers[i]);
        }

        contacts.push_back(contact);
    }

    return contacts;
}
