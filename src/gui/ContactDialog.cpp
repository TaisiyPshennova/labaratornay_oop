#include "ContactDialog.h"

#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include "Validator.h"

ContactDialog::ContactDialog(const Contact& contact, QWidget* parent)
    : QDialog(parent), result_(contact) {
    setWindowTitle(contact.id == 0 ? "Новый контакт" : "Редактирование контакта");

    lastNameEdit_ = new QLineEdit(QString::fromStdString(contact.lastName));
    firstNameEdit_ = new QLineEdit(QString::fromStdString(contact.firstName));
    middleNameEdit_ = new QLineEdit(QString::fromStdString(contact.middleName));
    addressEdit_ = new QLineEdit(QString::fromStdString(contact.address));
    emailEdit_ = new QLineEdit(QString::fromStdString(contact.email));

    // Дата рождения: минимальная дата показывается как "не указана"
    birthEdit_ = new QDateEdit;
    birthEdit_->setCalendarPopup(true);
    birthEdit_->setDisplayFormat("yyyy-MM-dd");
    birthEdit_->setMinimumDate(QDate(1900, 1, 1));
    birthEdit_->setMaximumDate(QDate::currentDate().addDays(-1));
    birthEdit_->setSpecialValueText("не указана");
    if (contact.birthDate.empty())
        birthEdit_->setDate(birthEdit_->minimumDate());
    else
        birthEdit_->setDate(QDate::fromString(QString::fromStdString(contact.birthDate), Qt::ISODate));

    QFormLayout* form = new QFormLayout;
    form->addRow("Фамилия *", lastNameEdit_);
    form->addRow("Имя *", firstNameEdit_);
    form->addRow("Отчество", middleNameEdit_);
    form->addRow("Адрес", addressEdit_);
    form->addRow("Дата рождения", birthEdit_);
    form->addRow("Email *", emailEdit_);

    // Таблица телефонов
    phonesTable_ = new QTableWidget(0, 2);
    phonesTable_->setHorizontalHeaderLabels({"Тип", "Номер"});
    phonesTable_->horizontalHeader()->setStretchLastSection(true);
    phonesTable_->setSelectionBehavior(QAbstractItemView::SelectRows);

    for (const Phone& p : contact.phones)
        appendPhoneRow(QString::fromStdString(p.type), QString::fromStdString(p.number));
    if (contact.phones.empty()) appendPhoneRow(QString::fromStdString(PHONE_TYPES[0]), "");

    QPushButton* addPhoneBtn = new QPushButton("Добавить номер");
    QPushButton* removePhoneBtn = new QPushButton("Удалить номер");
    connect(addPhoneBtn, &QPushButton::clicked, this, &ContactDialog::onAddPhone);
    connect(removePhoneBtn, &QPushButton::clicked, this, &ContactDialog::onRemovePhone);

    QHBoxLayout* phoneButtons = new QHBoxLayout;
    phoneButtons->addWidget(addPhoneBtn);
    phoneButtons->addWidget(removePhoneBtn);

    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &ContactDialog::onAccept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(phonesTable_);
    layout->addLayout(phoneButtons);
    layout->addWidget(buttons);
    resize(450, 450);
}

void ContactDialog::appendPhoneRow(const QString& type, const QString& number) {
    int row = phonesTable_->rowCount();
    phonesTable_->insertRow(row);

    QComboBox* combo = new QComboBox;
    for (const std::string& t : PHONE_TYPES) combo->addItem(QString::fromStdString(t));
    combo->setCurrentText(type);
    phonesTable_->setCellWidget(row, 0, combo);
    phonesTable_->setItem(row, 1, new QTableWidgetItem(number));
}

void ContactDialog::onAddPhone() {
    appendPhoneRow(QString::fromStdString(PHONE_TYPES[0]), "");
}

void ContactDialog::onRemovePhone() {
    int row = phonesTable_->currentRow();
    if (row >= 0) phonesTable_->removeRow(row);
}

void ContactDialog::onAccept() {
    auto error = [this](const QString& message) {
        QMessageBox::warning(this, "Ошибка ввода", message);
    };

    Contact c = result_;

    c.lastName = lastNameEdit_->text().toStdString();
    if (!Validator::checkName(c.lastName)) {
        error("Фамилия: только буквы, цифры, пробел и дефис; должна начинаться с буквы и не заканчиваться дефисом.");
        return;
    }

    c.firstName = firstNameEdit_->text().toStdString();
    if (!Validator::checkName(c.firstName)) {
        error("Имя: только буквы, цифры, пробел и дефис; должно начинаться с буквы и не заканчиваться дефисом.");
        return;
    }

    c.middleName = Validator::trim(middleNameEdit_->text().toStdString());
    if (!c.middleName.empty() && !Validator::checkName(c.middleName)) {
        error("Отчество: только буквы, цифры, пробел и дефис; должно начинаться с буквы и не заканчиваться дефисом.");
        return;
    }

    c.address = addressEdit_->text().toStdString();
    if (!Validator::checkAddress(c.address)) {
        error("Адрес не должен содержать символ |.");
        return;
    }

    c.birthDate.clear();
    if (birthEdit_->date() != birthEdit_->minimumDate()) {
        c.birthDate = birthEdit_->date().toString("yyyy-MM-dd").toStdString();
        if (!Validator::checkBirthDate(c.birthDate)) {
            error("Некорректная дата рождения.");
            return;
        }
    }

    c.email = emailEdit_->text().toStdString();
    if (!Validator::checkEmail(c.email)) {
        error("Email должен быть вида name@domain.com (латинские буквы и цифры).");
        return;
    }

    c.phones.clear();
    for (int row = 0; row < phonesTable_->rowCount(); ++row) {
        std::string number = phonesTable_->item(row, 1)->text().toStdString();
        if (Validator::trim(number).empty()) continue;   // пустые строки пропускаем
        if (!Validator::checkPhone(number)) {
            error(QString("Неверный номер в строке %1.\nПримеры: +78121234567, 8(812)123-45-67").arg(row + 1));
            return;
        }
        QComboBox* combo = qobject_cast<QComboBox*>(phonesTable_->cellWidget(row, 0));
        c.phones.push_back({combo->currentText().toStdString(), number});
    }
    if (c.phones.empty()) {
        error("Нужно указать хотя бы один телефон.");
        return;
    }

    result_ = c;
    accept();
}
