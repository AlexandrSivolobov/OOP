#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTableWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QFileDialog>
#include <QMessageBox>

// Подключаем Qt SQL модули
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>

// Подключаем оба класса: PhoneBook (для файлов) и DatabaseManager (для БД)
#include "phonebook.h"
#include "database.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onAddContact();
    void onEditContact();
    void onDeleteContact();
    void onSearch();
    void onSort();
    void onSaveToFile();
    void onLoadFromFile();
    void onTableSelectionChanged();

private:
    void setupUI();
    void populateTable();
    void clearForm();
    bool validateForm();
    void updateContactFromForm(Contact& contact);
    void fillFormFromContact(const Contact& contact);

    // Оба хранилища данных
    PhoneBook phonebook;        // Для работы с текстовыми файлами
    DatabaseManager dbManager;  // Для работы с PostgreSQL

    QTableWidget* tableWidget;

    // Поля формы
    QLineEdit* lastNameEdit;
    QLineEdit* firstNameEdit;
    QLineEdit* middleNameEdit;
    QLineEdit* addressEdit;
    QLineEdit* birthDateEdit;
    QLineEdit* emailEdit;
    QLineEdit* phoneEdit;

    QComboBox* sortFieldCombo;
    QLineEdit* searchEdit;

    QPushButton* addButton;
    QPushButton* editButton;
    QPushButton* deleteButton;
    QPushButton* saveButton;
    QPushButton* loadButton;
    QPushButton* searchButton;
    QPushButton* sortButton;

    int currentEditIndex = -1;
};

#endif // MAINWINDOW_H
