#pragma once
#include <QDialog>
#include "Contact.h"

class QLineEdit;
class QDateEdit;
class QTableWidget;

// Окно добавления / редактирования контакта
class ContactDialog : public QDialog {
    Q_OBJECT
public:
    explicit ContactDialog(const Contact& contact, QWidget* parent = nullptr);
    Contact contact() const { return result_; }

private slots:
    void onAddPhone();
    void onRemovePhone();
    void onAccept();

private:
    void appendPhoneRow(const QString& type, const QString& number);

    QLineEdit* lastNameEdit_;
    QLineEdit* firstNameEdit_;
    QLineEdit* middleNameEdit_;
    QLineEdit* addressEdit_;
    QLineEdit* emailEdit_;
    QDateEdit* birthEdit_;
    QTableWidget* phonesTable_;
    Contact result_;
};
