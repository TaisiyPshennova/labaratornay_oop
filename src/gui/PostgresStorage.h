#pragma once
#include <QSqlDatabase>
#include <QString>
#include "IStorage.h"

// Хранит контакты в PostgreSQL: таблица contacts + таблица phones (связь 1 ко многим)
class PostgresStorage : public IStorage {
public:
    PostgresStorage(const QString& host, int port, const QString& dbName,
                    const QString& user, const QString& password);

    bool isOpen() const { return db_.isOpen(); }
    QString lastError() const { return error_; }

    std::vector<Contact> loadAll() override;
    bool add(Contact& contact) override;
    bool update(const Contact& contact) override;
    bool remove(int id) override;

private:
    bool run(QSqlQuery& query);                          // exec + запоминание ошибки
    bool savePhones(int contactId, const std::vector<Phone>& phones);

    QSqlDatabase db_;
    QString error_;
};
