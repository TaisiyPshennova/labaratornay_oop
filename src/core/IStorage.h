#pragma once
#include <vector>
#include "Contact.h"

// Общий интерфейс хранилища. Программе всё равно, где лежат данные:
// в файле или в базе данных — она работает только через эти 4 метода.
class IStorage {
public:
    virtual ~IStorage() = default;

    virtual std::vector<Contact> loadAll() = 0;
    virtual bool add(Contact& contact) = 0;          // присваивает contact.id
    virtual bool update(const Contact& contact) = 0;
    virtual bool remove(int id) = 0;
};
