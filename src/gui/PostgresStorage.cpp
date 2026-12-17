#include "PostgresStorage.h"

#include <QDate>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

PostgresStorage::PostgresStorage(const QString& host, int port, const QString& dbName,
                                 const QString& user, const QString& password) {
    db_ = QSqlDatabase::addDatabase("QPSQL");
    db_.setHostName(host);
    db_.setPort(port);
    db_.setDatabaseName(dbName);
    db_.setUserName(user);
    db_.setPassword(password);

    if (!db_.open()) {
        error_ = db_.lastError().text();
        return;
    }

    QSqlQuery q(db_);
    q.exec("CREATE TABLE IF NOT EXISTS contacts ("
           "id SERIAL PRIMARY KEY, "
           "last_name TEXT NOT NULL, first_name TEXT NOT NULL, middle_name TEXT, "
           "address TEXT, birth_date DATE, email TEXT NOT NULL)");
    q.exec("CREATE TABLE IF NOT EXISTS phones ("
           "id SERIAL PRIMARY KEY, "
           "contact_id INTEGER NOT NULL REFERENCES contacts(id) ON DELETE CASCADE, "
           "type TEXT NOT NULL, number TEXT NOT NULL)");
}

bool PostgresStorage::run(QSqlQuery& query) {
    if (query.exec()) return true;
    error_ = query.lastError().text();
    db_.rollback();
    return false;
}

std::vector<Contact> PostgresStorage::loadAll() {
    std::vector<Contact> contacts;

    QSqlQuery q(db_);
    q.exec("SELECT id, last_name, first_name, middle_name, address, birth_date, email "
           "FROM contacts ORDER BY id");
    while (q.next()) {
        Contact c;
        c.id = q.value(0).toInt();
        c.lastName = q.value(1).toString().toStdString();
        c.firstName = q.value(2).toString().toStdString();
        c.middleName = q.value(3).toString().toStdString();
        c.address = q.value(4).toString().toStdString();
        QDate birth = q.value(5).toDate();
        if (birth.isValid()) c.birthDate = birth.toString("yyyy-MM-dd").toStdString();
        c.email = q.value(6).toString().toStdString();
        contacts.push_back(c);
    }

    QSqlQuery p(db_);
    p.exec("SELECT contact_id, type, number FROM phones ORDER BY id");
    while (p.next()) {
        int contactId = p.value(0).toInt();
        for (Contact& c : contacts) {
            if (c.id == contactId) {
                c.phones.push_back({p.value(1).toString().toStdString(),
                                    p.value(2).toString().toStdString()});
                break;
            }
        }
    }
    return contacts;
}

bool PostgresStorage::savePhones(int contactId, const std::vector<Phone>& phones) {
    for (const Phone& phone : phones) {
        QSqlQuery q(db_);
        q.prepare("INSERT INTO phones (contact_id, type, number) VALUES (?, ?, ?)");
        q.addBindValue(contactId);
        q.addBindValue(QString::fromStdString(phone.type));
        q.addBindValue(QString::fromStdString(phone.number));
        if (!run(q)) return false;
    }
    return true;
}

bool PostgresStorage::add(Contact& c) {
    db_.transaction();

    QSqlQuery q(db_);
    q.prepare("INSERT INTO contacts (last_name, first_name, middle_name, address, birth_date, email) "
              "VALUES (?, ?, ?, ?, ?, ?) RETURNING id");
    q.addBindValue(QString::fromStdString(c.lastName));
    q.addBindValue(QString::fromStdString(c.firstName));
    q.addBindValue(QString::fromStdString(c.middleName));
    q.addBindValue(QString::fromStdString(c.address));
    q.addBindValue(c.birthDate.empty() ? QVariant()
                                       : QVariant(QDate::fromString(QString::fromStdString(c.birthDate), Qt::ISODate)));
    q.addBindValue(QString::fromStdString(c.email));
    if (!run(q) || !q.next()) return false;

    c.id = q.value(0).toInt();
    if (!savePhones(c.id, c.phones)) return false;
    return db_.commit();
}

bool PostgresStorage::update(const Contact& c) {
    db_.transaction();

    QSqlQuery q(db_);
    q.prepare("UPDATE contacts SET last_name=?, first_name=?, middle_name=?, address=?, "
              "birth_date=?, email=? WHERE id=?");
    q.addBindValue(QString::fromStdString(c.lastName));
    q.addBindValue(QString::fromStdString(c.firstName));
    q.addBindValue(QString::fromStdString(c.middleName));
    q.addBindValue(QString::fromStdString(c.address));
    q.addBindValue(c.birthDate.empty() ? QVariant()
                                       : QVariant(QDate::fromString(QString::fromStdString(c.birthDate), Qt::ISODate)));
    q.addBindValue(QString::fromStdString(c.email));
    q.addBindValue(c.id);
    if (!run(q)) return false;

    // проще всего удалить старые телефоны и записать новые
    QSqlQuery del(db_);
    del.prepare("DELETE FROM phones WHERE contact_id=?");
    del.addBindValue(c.id);
    if (!run(del)) return false;

    if (!savePhones(c.id, c.phones)) return false;
    return db_.commit();
}

bool PostgresStorage::remove(int id) {
    QSqlQuery q(db_);
    q.prepare("DELETE FROM contacts WHERE id=?");   // телефоны удалятся каскадом
    q.addBindValue(id);
    if (q.exec()) return true;
    error_ = q.lastError().text();
    return false;
}
