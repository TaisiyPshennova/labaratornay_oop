#pragma once
#include <string>
#include <vector>
#include "IStorage.h"

// Хранит контакты в текстовом файле, одна строка = один контакт:
// id|фамилия|имя|отчество|адрес|дата|email|тип:номер;тип:номер
class FileStorage : public IStorage {
public:
    explicit FileStorage(const std::string& path);

    std::vector<Contact> loadAll() override;
    bool add(Contact& contact) override;
    bool update(const Contact& contact) override;
    bool remove(int id) override;

private:
    bool save();   // перезаписывает файл целиком

    std::string path_;
    std::vector<Contact> contacts_;
    int nextId_ = 1;
};
