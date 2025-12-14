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

#include "phonebook.h"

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

    PhoneBook phonebook;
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
