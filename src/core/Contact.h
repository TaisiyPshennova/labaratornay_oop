#pragma once
#include <string>
#include <vector>

// Один телефонный номер контакта
struct Phone {
    std::string type;    // "рабочий", "домашний" или "служебный"
    std::string number;
};

inline const std::vector<std::string> PHONE_TYPES = {"рабочий", "домашний", "служебный"};

// Один контакт справочника
struct Contact {
    int id = 0;               // 0 = контакт ещё не сохранён
    std::string lastName;     // Фамилия
    std::string firstName;    // Имя
    std::string middleName;   // Отчество (необязательно)
    std::string address;      // Адрес (необязательно)
    std::string birthDate;    // Дата рождения "ГГГГ-ММ-ДД" (необязательно)
    std::string email;
    std::vector<Phone> phones;
};
