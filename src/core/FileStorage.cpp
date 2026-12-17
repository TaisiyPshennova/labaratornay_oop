#include "FileStorage.h"

#include <algorithm>
#include <fstream>

namespace {

std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> parts;
    std::string current;
    for (char ch : s) {
        if (ch == sep) {
            parts.push_back(current);
            current.clear();
        } else {
            current += ch;
        }
    }
    parts.push_back(current);
    return parts;
}

}  // namespace

FileStorage::FileStorage(const std::string& path) : path_(path) {
    std::ifstream in(path_);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::vector<std::string> f = split(line, '|');
        if (f.size() < 8) continue;   // битая строка пропускаем

        try {
            Contact c;
            c.id = std::stoi(f[0]);
            c.lastName = f[1];
            c.firstName = f[2];
            c.middleName = f[3];
            c.address = f[4];
            c.birthDate = f[5];
            c.email = f[6];
            for (const std::string& item : split(f[7], ';')) {
                std::vector<std::string> kv = split(item, ':');
                if (kv.size() == 2) c.phones.push_back({kv[0], kv[1]});
            }
            contacts_.push_back(c);
            nextId_ = std::max(nextId_, c.id + 1);
        } catch (...) {
            // строка с неверным id — пропускаем
        }
    }
}

std::vector<Contact> FileStorage::loadAll() {
    return contacts_;
}

bool FileStorage::add(Contact& contact) {
    contact.id = nextId_++;
    contacts_.push_back(contact);
    return save();
}

bool FileStorage::update(const Contact& contact) {
    for (Contact& c : contacts_) {
        if (c.id == contact.id) {
            c = contact;
            return save();
        }
    }
    return false;
}

bool FileStorage::remove(int id) {
    auto it = std::remove_if(contacts_.begin(), contacts_.end(),
                             [id](const Contact& c) { return c.id == id; });
    if (it == contacts_.end()) return false;
    contacts_.erase(it, contacts_.end());
    return save();
}

bool FileStorage::save() {
    std::ofstream out(path_);
    if (!out) return false;
    for (const Contact& c : contacts_) {
        out << c.id << '|' << c.lastName << '|' << c.firstName << '|' << c.middleName << '|'
            << c.address << '|' << c.birthDate << '|' << c.email << '|';
        for (size_t i = 0; i < c.phones.size(); ++i) {
            if (i > 0) out << ';';
            out << c.phones[i].type << ':' << c.phones[i].number;
        }
        out << '\n';
    }
    return out.good();
}
