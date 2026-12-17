// Задача 2: версия с графическим интерфейсом.
// Где хранить данные (файл или PostgreSQL) — решает файл config.ini рядом с программой.
#include <QApplication>
#include <QMessageBox>
#include <QSettings>
#include <memory>

#include "FileStorage.h"
#include "MainWindow.h"
#include "PostgresStorage.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    QSettings config(QCoreApplication::applicationDirPath() + "/config.ini", QSettings::IniFormat);
    QString type = config.value("storage/type", "file").toString().toLower();

    std::unique_ptr<IStorage> storage;
    if (type == "postgres") {
        auto pg = std::make_unique<PostgresStorage>(
            config.value("postgres/host", "localhost").toString(),
            config.value("postgres/port", 5432).toInt(),
            config.value("postgres/database", "phonebook").toString(),
            config.value("postgres/user", "postgres").toString(),
            config.value("postgres/password", "").toString());
        if (!pg->isOpen()) {
            QMessageBox::critical(nullptr, "Ошибка базы данных",
                                  "Не удалось подключиться к PostgreSQL:\n" + pg->lastError());
            return 1;
        }
        storage = std::move(pg);
    } else {
        storage = std::make_unique<FileStorage>(
            config.value("file/path", "contacts.txt").toString().toStdString());
    }

    MainWindow window(storage.get());
    window.resize(1100, 500);
    window.show();
    return app.exec();
}
