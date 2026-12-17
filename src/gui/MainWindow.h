#pragma once
#include <QMainWindow>
#include <vector>
#include "Contact.h"
#include "IStorage.h"

class QTableWidget;
class QLineEdit;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(IStorage* storage, QWidget* parent = nullptr);

private slots:
    void onAdd();
    void onEdit();
    void onDelete();
    void onSearchChanged(const QString& text);

private:
    void reload();                  // заново читает данные из хранилища
    Contact* selectedContact();     // выбранный контакт или nullptr

    IStorage* storage_;
    std::vector<Contact> contacts_;
    QTableWidget* table_;
    QLineEdit* searchEdit_;
};
