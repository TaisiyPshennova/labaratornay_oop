// Задача 1: консольный телефонный справочник без Qt, данные хранятся в файле.
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "FileStorage.h"
#include "Validator.h"

using CheckFn = bool (*)(std::string&);

std::string readLine() {
    std::string line;
    if (!std::getline(std::cin, line)) std::exit(0);   // конец ввода
    return line;
}

// Спрашивает поле, пока пользователь не введёт корректное значение.
// current != "" -> пустой ввод оставляет старое значение (для редактирования).
// Для необязательных полей "-" очищает значение.
std::string askField(const std::string& label, CheckFn check, bool required,
                     const std::string& current = "") {
    while (true) {
        std::cout << label;
        if (!current.empty()) std::cout << " [" << current << "]";
        std::cout << ": ";

        std::string s = Validator::trim(readLine());
        if (s.empty()) {
            if (!current.empty()) return current;
            if (!required) return "";
            std::cout << "Это поле обязательно.\n";
            continue;
        }
        if (!required && s == "-") return "";
        if (check(s)) return s;
        std::cout << "Неверный формат, попробуйте ещё раз.\n";
    }
}

std::vector<Phone> askPhones() {
    std::vector<Phone> phones;
    while (true) {
        std::cout << "Тип номера (1 - рабочий, 2 - домашний, 3 - служебный): ";
        std::string t = Validator::trim(readLine());
        if (t != "1" && t != "2" && t != "3") {
            std::cout << "Введите 1, 2 или 3.\n";
            continue;
        }
        Phone p;
        p.type = PHONE_TYPES[t[0] - '1'];
        p.number = askField("Номер", Validator::checkPhone, true);
        phones.push_back(p);

        std::cout << "Добавить ещё номер? (y/n): ";
        if (Validator::trim(readLine()) != "y") break;
    }
    return phones;
}

std::string phonesToString(const Contact& c) {
    std::string result;
    for (const Phone& p : c.phones) {
        if (!result.empty()) result += ", ";
        result += p.type + ": " + p.number;
    }
    return result;
}

void printContacts(const std::vector<Contact>& list) {
    if (list.empty()) {
        std::cout << "Ничего нет.\n";
        return;
    }
    for (const Contact& c : list) {
        std::cout << "[" << c.id << "] " << c.lastName << " " << c.firstName << " "
                  << c.middleName << "\n"
                  << "    адрес: " << c.address << "\n"
                  << "    дата рождения: " << c.birthDate << "\n"
                  << "    email: " << c.email << "\n"
                  << "    телефоны: " << phonesToString(c) << "\n";
    }
}

void addContact(IStorage& storage) {
    Contact c;
    c.lastName = askField("Фамилия", Validator::checkName, true);
    c.firstName = askField("Имя", Validator::checkName, true);
    c.middleName = askField("Отчество (Enter - пропустить)", Validator::checkName, false);
    c.address = askField("Адрес (Enter - пропустить)", Validator::checkAddress, false);
    c.birthDate = askField("Дата рождения ГГГГ-ММ-ДД (Enter - пропустить)",
                           Validator::checkBirthDate, false);
    c.email = askField("Email", Validator::checkEmail, true);
    c.phones = askPhones();

    if (storage.add(c)) std::cout << "Контакт добавлен.\n";
    else std::cout << "Ошибка записи в файл!\n";
}

int askId() {
    std::cout << "Введите id контакта: ";
    try {
        return std::stoi(readLine());
    } catch (...) {
        return -1;
    }
}

void editContact(IStorage& storage) {
    int id = askId();
    for (Contact c : storage.loadAll()) {
        if (c.id != id) continue;

        std::cout << "Enter - оставить значение без изменений, \"-\" - очистить необязательное поле.\n";
        c.lastName = askField("Фамилия", Validator::checkName, true, c.lastName);
        c.firstName = askField("Имя", Validator::checkName, true, c.firstName);
        c.middleName = askField("Отчество", Validator::checkName, false, c.middleName);
        c.address = askField("Адрес", Validator::checkAddress, false, c.address);
        c.birthDate = askField("Дата рождения ГГГГ-ММ-ДД", Validator::checkBirthDate, false, c.birthDate);
        c.email = askField("Email", Validator::checkEmail, true, c.email);

        std::cout << "Заменить телефоны? (y/n): ";
        if (Validator::trim(readLine()) == "y") c.phones = askPhones();

        storage.update(c);
        std::cout << "Контакт изменён.\n";
        return;
    }
    std::cout << "Контакт с таким id не найден.\n";
}

void deleteContact(IStorage& storage) {
    int id = askId();
    if (storage.remove(id)) std::cout << "Контакт удалён.\n";
    else std::cout << "Контакт с таким id не найден.\n";
}

void sortContacts(IStorage& storage) {
    std::cout << "Сортировать по: 1 - фамилии, 2 - имени, 3 - email, 4 - дате рождения: ";
    std::string choice = Validator::trim(readLine());

    std::vector<Contact> list = storage.loadAll();
    auto key = [&](const Contact& c) {
        if (choice == "2") return Validator::toLower(c.firstName);
        if (choice == "3") return Validator::toLower(c.email);
        if (choice == "4") return c.birthDate;   // ГГГГ-ММ-ДД сортируется как строка
        return Validator::toLower(c.lastName);
    };
    std::sort(list.begin(), list.end(),
              [&](const Contact& a, const Contact& b) { return key(a) < key(b); });
    printContacts(list);
}

bool contains(const std::string& text, const std::string& query) {
    return Validator::toLower(text).find(query) != std::string::npos;
}

void searchContacts(IStorage& storage) {
    std::cout << "Что искать (ищем в имени, фамилии, отчестве, адресе, email и телефонах): ";
    std::string query = Validator::toLower(Validator::trim(readLine()));

    std::vector<Contact> found;
    for (const Contact& c : storage.loadAll()) {
        if (contains(c.lastName, query) || contains(c.firstName, query) ||
            contains(c.middleName, query) || contains(c.address, query) ||
            contains(c.email, query) || contains(phonesToString(c), query)) {
            found.push_back(c);
        }
    }
    printContacts(found);
}

int main() {
    FileStorage storage("contacts.txt");

    while (true) {
        std::cout << "\n=== Телефонный справочник ===\n"
                     "1 - показать все\n2 - добавить\n3 - изменить\n4 - удалить\n"
                     "5 - сортировка\n6 - поиск\n0 - выход\n> ";
        std::string cmd = Validator::trim(readLine());

        if (cmd == "1") printContacts(storage.loadAll());
        else if (cmd == "2") addContact(storage);
        else if (cmd == "3") editContact(storage);
        else if (cmd == "4") deleteContact(storage);
        else if (cmd == "5") sortContacts(storage);
        else if (cmd == "6") searchContacts(storage);
        else if (cmd == "0") break;
        else std::cout << "Неизвестная команда.\n";
    }
    return 0;
}
