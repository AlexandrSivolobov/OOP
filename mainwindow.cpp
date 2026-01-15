#include "mainwindow.h"
#include <QHeaderView>
#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <QFileDialog>
#include <QDebug> // Добавлен для отладки

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    // Подключаемся к базе данных PostgreSQL
    if (!dbManager.connectToDatabase("localhost", "phonebook_db", "postgres", "r14kop0")) {
        QMessageBox::warning(this, "Предупреждение",
                             "Не удалось подключиться к базе данных PostgreSQL.\n"
                             "Данные будут сохраняться только в текстовый файл.");
        qDebug() << "❌ Не удалось подключиться к базе данных";
    } else {
        qDebug() << "✅ Подключение к базе данных успешно";

        // Создаем таблицы если они не существуют
        if (!dbManager.createTables()) {
            QMessageBox::warning(this, "Ошибка", "Не удалось создать таблицы в базе данных!");
            qDebug() << "❌ Не удалось создать таблицы";
        } else {
            qDebug() << "✅ Таблицы созданы успешно";

            // Загружаем контакты из базы данных при запуске (если таблица не пустая)
            auto dbContacts = dbManager.getAllContacts();
            qDebug() << "📊 Количество контактов в базе данных:" << static_cast<int>(dbContacts.size());

            if (!dbContacts.empty()) {
                phonebook = PhoneBook();
                for (const auto& contact : dbContacts) {
                    phonebook.addContact(contact);
                }
                qDebug() << "✅ Контакты загружены из базы данных";
            } else {
                qDebug() << "ℹ️ База данных пуста";
            }
        }
    }

    setupUI();
    populateTable();
}

MainWindow::~MainWindow()
{
}

void MainWindow::setupUI()
{
    // Основной виджет
    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    // Таблица контактов
    tableWidget = new QTableWidget(0, 7, this);
    tableWidget->setHorizontalHeaderLabels({
        "Фамилия", "Имя", "Отчество", "Адрес",
        "Дата рождения", "Email", "Телефоны"
    });
    tableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableWidget->setSelectionMode(QAbstractItemView::SingleSelection);

    // Поля формы
    lastNameEdit = new QLineEdit(this);
    firstNameEdit = new QLineEdit(this);
    middleNameEdit = new QLineEdit(this);
    addressEdit = new QLineEdit(this);
    birthDateEdit = new QLineEdit(this);
    emailEdit = new QLineEdit(this);
    phoneEdit = new QLineEdit(this);

    // Выпадающий список для сортировки
    sortFieldCombo = new QComboBox(this);
    sortFieldCombo->addItems({
        "Фамилия", "Имя", "Отчество", "Email", "Адрес", "Дата рождения", "Телефон"
    });

    // Поля поиска
    searchEdit = new QLineEdit(this);

    // Кнопки
    addButton = new QPushButton("Добавить", this);
    editButton = new QPushButton("Редактировать", this);
    deleteButton = new QPushButton("Удалить", this);
    saveButton = new QPushButton("Сохранить в файл", this);
    loadButton = new QPushButton("Загрузить из файла", this);
    searchButton = new QPushButton("Поиск", this);
    sortButton = new QPushButton("Сортировать", this);

    // Дизайн формы
    QGridLayout* formLayout = new QGridLayout();
    formLayout->addWidget(new QLabel("Фамилия:"), 0, 0);
    formLayout->addWidget(lastNameEdit, 0, 1);
    formLayout->addWidget(new QLabel("Имя:"), 0, 2);
    formLayout->addWidget(firstNameEdit, 0, 3);
    formLayout->addWidget(new QLabel("Отчество:"), 1, 0);
    formLayout->addWidget(middleNameEdit, 1, 1);
    formLayout->addWidget(new QLabel("Адрес:"), 1, 2);
    formLayout->addWidget(addressEdit, 1, 3);
    formLayout->addWidget(new QLabel("Дата рождения:"), 2, 0);
    formLayout->addWidget(birthDateEdit, 2, 1);
    formLayout->addWidget(new QLabel("Email:"), 2, 2);
    formLayout->addWidget(emailEdit, 2, 3);
    formLayout->addWidget(new QLabel("Телефон:"), 3, 0);
    formLayout->addWidget(phoneEdit, 3, 1, 1, 3);

    // Кнопки управления
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addWidget(addButton);
    buttonLayout->addWidget(editButton);
    buttonLayout->addWidget(deleteButton);

    // Кнопки файла
    QHBoxLayout* fileLayout = new QHBoxLayout();
    fileLayout->addWidget(saveButton);
    fileLayout->addWidget(loadButton);

    // Поиск и сортировка
    QHBoxLayout* searchSortLayout = new QHBoxLayout();
    searchSortLayout->addWidget(new QLabel("Поиск:"));
    searchSortLayout->addWidget(searchEdit);
    searchSortLayout->addWidget(searchButton);
    searchSortLayout->addWidget(new QLabel("Сортировка по:"));
    searchSortLayout->addWidget(sortFieldCombo);
    searchSortLayout->addWidget(sortButton);

    // Основной layout
    QVBoxLayout* mainLayout = new QVBoxLayout();
    mainLayout->addLayout(formLayout);
    mainLayout->addLayout(buttonLayout);
    mainLayout->addLayout(searchSortLayout);
    mainLayout->addWidget(tableWidget);
    mainLayout->addLayout(fileLayout);

    centralWidget->setLayout(mainLayout);

    // Подключение сигналов и слотов
    connect(addButton, &QPushButton::clicked, this, &MainWindow::onAddContact);
    connect(editButton, &QPushButton::clicked, this, &MainWindow::onEditContact);
    connect(deleteButton, &QPushButton::clicked, this, &MainWindow::onDeleteContact);
    connect(saveButton, &QPushButton::clicked, this, &MainWindow::onSaveToFile);
    connect(loadButton, &QPushButton::clicked, this, &MainWindow::onLoadFromFile);
    connect(searchButton, &QPushButton::clicked, this, &MainWindow::onSearch);
    connect(sortButton, &QPushButton::clicked, this, &MainWindow::onSort);
    connect(tableWidget, &QTableWidget::itemSelectionChanged,
            this, &MainWindow::onTableSelectionChanged);

    setWindowTitle("Телефонный справочник");
    resize(1000, 700);
}

void MainWindow::populateTable()
{
    tableWidget->setRowCount(0);
    const auto& contacts = phonebook.getContacts();

    for (const auto& contact : contacts) {
        int row = tableWidget->rowCount();
        tableWidget->insertRow(row);

        tableWidget->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(contact.getLastName())));
        tableWidget->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(contact.getFirstName())));
        tableWidget->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(contact.getMiddleName())));
        tableWidget->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(contact.getAddress())));
        tableWidget->setItem(row, 4, new QTableWidgetItem(QString::fromStdString(contact.getBirthDate())));
        tableWidget->setItem(row, 5, new QTableWidgetItem(QString::fromStdString(contact.getEmail())));

        // Объединяем все телефонные номера
        QString phones;
        const auto& phoneNumbers = contact.getPhoneNumbers();
        for (size_t i = 0; i < phoneNumbers.size(); ++i) {
            phones += QString::fromStdString(phoneNumbers[i]);
            if (i < phoneNumbers.size() - 1) {
                phones += ", ";
            }
        }
        tableWidget->setItem(row, 6, new QTableWidgetItem(phones));
    }
}

void MainWindow::clearForm()
{
    lastNameEdit->clear();
    firstNameEdit->clear();
    middleNameEdit->clear();
    addressEdit->clear();
    birthDateEdit->clear();
    emailEdit->clear();
    phoneEdit->clear();
    currentEditIndex = -1;
    addButton->setText("Добавить");
}

bool MainWindow::validateForm()
{
    if (lastNameEdit->text().isEmpty() || firstNameEdit->text().isEmpty() ||
        emailEdit->text().isEmpty() || phoneEdit->text().isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Обязательные поля не заполнены!");
        return false;
    }

    // Здесь можно добавить дополнительную валидацию
    return true;
}

void MainWindow::updateContactFromForm(Contact& contact)
{
    contact.setLastName(lastNameEdit->text().toStdString());
    contact.setFirstName(firstNameEdit->text().toStdString());
    contact.setMiddleName(middleNameEdit->text().toStdString());
    contact.setAddress(addressEdit->text().toStdString());
    contact.setBirthDate(birthDateEdit->text().toStdString());
    contact.setEmail(emailEdit->text().toStdString());

    // Очищаем старые телефоны и добавляем новый
    // В реальном приложении нужно было бы поддерживать несколько телефонов
    contact = Contact(
        firstNameEdit->text().toStdString(),
        lastNameEdit->text().toStdString(),
        middleNameEdit->text().toStdString(),
        addressEdit->text().toStdString(),
        birthDateEdit->text().toStdString(),
        emailEdit->text().toStdString(),
        phoneEdit->text().toStdString()
        );
}

void MainWindow::fillFormFromContact(const Contact& contact)
{
    lastNameEdit->setText(QString::fromStdString(contact.getLastName()));
    firstNameEdit->setText(QString::fromStdString(contact.getFirstName()));
    middleNameEdit->setText(QString::fromStdString(contact.getMiddleName()));
    addressEdit->setText(QString::fromStdString(contact.getAddress()));
    birthDateEdit->setText(QString::fromStdString(contact.getBirthDate()));
    emailEdit->setText(QString::fromStdString(contact.getEmail()));

    if (!contact.getPhoneNumbers().empty()) {
        phoneEdit->setText(QString::fromStdString(contact.getPhoneNumbers()[0]));
    } else {
        phoneEdit->clear();
    }
}

void MainWindow::onAddContact()
{
    if (!validateForm()) return;

    try {
        Contact contact(
            firstNameEdit->text().toStdString(),
            lastNameEdit->text().toStdString(),
            middleNameEdit->text().toStdString(),
            addressEdit->text().toStdString(),
            birthDateEdit->text().toStdString(),
            emailEdit->text().toStdString(),
            phoneEdit->text().toStdString()
            );

        // Сохраняем в файл
        phonebook.addContact(contact);
        phonebook.saveToFile("contacts.txt");

        // Сохраняем в базу данных
        if (dbManager.isConnected()) {
            bool success = dbManager.saveContact(contact);
            if (success) {
                qDebug() << "✅ Контакт успешно сохранен в базу данных";
                QMessageBox::information(this, "Успех", "Контакт успешно добавлен!\nФайл: ✓\nБаза данных: ✓");
            } else {
                qDebug() << "❌ Ошибка сохранения в базу данных";
                QMessageBox::warning(this, "Ошибка", "Контакт добавлен в файл, но не сохранен в базу данных!");
            }
        } else {
            qDebug() << "ℹ️ База данных не подключена, сохранение только в файл";
            QMessageBox::information(this, "Успех", "Контакт успешно добавлен!\nФайл: ✓\nБаза данных: ✗ (не подключена)");
        }

        populateTable();
        clearForm();
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Ошибка", QString::fromStdString(e.what()));
        qDebug() << "❌ Исключение при добавлении контакта:" << e.what();
    }
}

void MainWindow::onEditContact()
{
    if (currentEditIndex == -1) {
        QMessageBox::warning(this, "Ошибка", "Выберите контакт для редактирования!");
        return;
    }

    if (!validateForm()) return;

    try {
        Contact contact(
            firstNameEdit->text().toStdString(),
            lastNameEdit->text().toStdString(),
            middleNameEdit->text().toStdString(),
            addressEdit->text().toStdString(),
            birthDateEdit->text().toStdString(),
            emailEdit->text().toStdString(),
            phoneEdit->text().toStdString()
            );

        // Обновляем в файле
        phonebook.editContact(currentEditIndex, contact);
        phonebook.saveToFile("contacts.txt");

        // Обновляем в базе данных
        if (dbManager.isConnected()) {
            // Получаем ID контакта из базы данных (нужно реализовать метод для получения ID)
            // Для упрощения можно перезагрузить все контакты из БД или использовать временный подход
            bool success = dbManager.updateContact(currentEditIndex + 1, contact); // предполагая, что ID = index + 1
            if (success) {
                qDebug() << "✅ Контакт успешно обновлен в базе данных";
                QMessageBox::information(this, "Успех", "Контакт успешно обновлен!\nФайл: ✓\nБаза данных: ✓");
            } else {
                qDebug() << "❌ Ошибка обновления в базе данных";
                QMessageBox::warning(this, "Ошибка", "Контакт обновлен в файле, но не в базе данных!");
            }
        } else {
            qDebug() << "ℹ️ База данных не подключена, обновление только в файл";
            QMessageBox::information(this, "Успех", "Контакт успешно обновлен!\nФайл: ✓\nБаза данных: ✗ (не подключена)");
        }

        populateTable();
        clearForm();
    } catch ( const std::exception& e) {
        QMessageBox::warning(this, "Ошибка", QString::fromStdString(e.what()));
        qDebug() << "❌ Исключение при редактировании контакта:" << e.what();
    }
}

void MainWindow::onDeleteContact()
{
    if (currentEditIndex == -1) {
        QMessageBox::warning(this, "Ошибка", "Выберите контакт для удаления!");
        return;
    }

    int result = QMessageBox::question(this, "Подтверждение",
                                       "Вы уверены, что хотите удалить контакт?",
                                       QMessageBox::Yes | QMessageBox::No);

    if (result == QMessageBox::Yes) {
        // Удаляем из файла
        phonebook.removeContact(currentEditIndex);
        phonebook.saveToFile("contacts.txt");

        // Удаляем из базы данных
        if (dbManager.isConnected()) {
            bool success = dbManager.deleteContact(currentEditIndex + 1); // предполагая, что ID = index + 1
            if (success) {
                qDebug() << "✅ Контакт успешно удален из базы данных";
                QMessageBox::information(this, "Успех", "Контакт успешно удален!\nФайл: ✓\nБаза данных: ✓");
            } else {
                qDebug() << "❌ Ошибка удаления из базы данных";
                QMessageBox::warning(this, "Ошибка", "Контакт удален из файла, но не из базы данных!");
            }
        } else {
            qDebug() << "ℹ️ База данных не подключена, удаление только из файла";
            QMessageBox::information(this, "Успех", "Контакт успешно удален!\nФайл: ✓\nБаза данных: ✗ (не подключена)");
        }

        populateTable();
        clearForm();
    }
}

void MainWindow::onSearch()
{
    QString query = searchEdit->text();
    if (query.isEmpty()) {
        populateTable();
        return;
    }

    // Сначала пытаемся выполнить поиск в базе данных
    if (dbManager.isConnected()) {
        auto searchResults = dbManager.searchContacts(query);
        qDebug() << "🔍 Найдено контактов в базе данных:" << static_cast<int>(searchResults.size());
        phonebook = PhoneBook();
        for (const auto& contact : searchResults) {
            phonebook.addContact(contact);
        }
    } else {
        // Если нет подключения к БД, ищем в файле
        PhoneBook searchResults;
        const auto& contacts = phonebook.getContacts();

        for (const auto& contact : contacts) {
            if (QString::fromStdString(contact.getLastName()).contains(query, Qt::CaseInsensitive) ||
                QString::fromStdString(contact.getFirstName()).contains(query, Qt::CaseInsensitive) ||
                QString::fromStdString(contact.getMiddleName()).contains(query, Qt::CaseInsensitive) ||
                QString::fromStdString(contact.getEmail()).contains(query, Qt::CaseInsensitive)) {
                searchResults.addContact(contact);
            }
        }
        phonebook = searchResults;
        qDebug() << "🔍 Найдено контактов в файле:" << static_cast<int>(searchResults.size());
    }

    populateTable();
}

void MainWindow::onSort()
{
    int fieldIndex = sortFieldCombo->currentIndex();

    // Сортируем в файле
    phonebook.sortByField(fieldIndex);
    phonebook.saveToFile("contacts.txt");

    // Сортируем в базе данных (если подключена)
    if (dbManager.isConnected()) {
        // Реализация сортировки в базе данных через SQL ORDER BY
        // Это потребует изменения метода populateTable для загрузки отсортированных данных из БД
    }

    populateTable();
}

void MainWindow::onSaveToFile()
{
    QString filename = QFileDialog::getSaveFileName(
        this, "Сохранить контакты", "contacts.txt", "Text Files (*.txt)"
        );

    if (!filename.isEmpty()) {
        if (filename.right(4) != ".txt") {
            filename += ".txt";
        }

        QFile file(filename);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл для записи!");
            return;
        }

        QTextStream out(&file);
        const auto& contacts = phonebook.getContacts();
        for (const auto& contact : contacts) {
            out << QString::fromStdString(contact.toString()) << "\n";
        }

        file.close();
        QMessageBox::information(this, "Успех", "Контакты успешно сохранены!");
    }
}

void MainWindow::onLoadFromFile()
{
    QString filename = QFileDialog::getOpenFileName(
        this, "Загрузить контакты", "", "Text Files (*.txt)"
        );

    if (!filename.isEmpty()) {
        QFile file(filename);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл для чтения!");
            return;
        }

        phonebook = PhoneBook(); // Очищаем текущие контакты в памяти

        QTextStream in(&file);
        while (!in.atEnd()) {
            QString line = in.readLine();
            if (!line.trimmed().isEmpty()) {
                Contact contact;
                try {
                    contact.fromString(line.toStdString());
                    phonebook.addContact(contact);
                } catch (const std::exception& e) {
                    // Игнорируем некорректные строки
                }
            }
        }

        file.close();

        // Сохраняем загруженные контакты в базу данных
        if (dbManager.isConnected()) {
            // ❌ НЕ ОЧИЩАЕМ всю базу данных!
            // ✅ Просто добавляем новые контакты

            const auto& contacts = phonebook.getContacts();
            qDebug() << "💾 Добавляем" << static_cast<int>(contacts.size()) << "контактов в базу данных";

            for (const auto& contact : contacts) {
                dbManager.saveContact(contact);
            }
            qDebug() << "✅ Контакты из файла добавлены в базу данных";
        }

        populateTable();
        clearForm();
        QMessageBox::information(this, "Успех", "Контакты успешно загружены!");
    }
}

void MainWindow::onTableSelectionChanged()
{
    QList<QTableWidgetSelectionRange> selection = tableWidget->selectedRanges();
    if (selection.isEmpty()) {
        clearForm();
        return;
    }

    int row = selection.first().topRow();
    if (row >= 0 && row < static_cast<int>(phonebook.getContacts().size())) {
        currentEditIndex = row;
        fillFormFromContact(phonebook.getContacts()[row]);
        addButton->setText("Добавить");
    }
}
