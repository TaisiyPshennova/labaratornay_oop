#pragma once
#include <string>

// Все check-функции: убирают лишние пробелы прямо в строке s
// и возвращают true, если данные корректны.
namespace Validator {

std::string trim(const std::string& s);
std::string toLower(const std::string& s);   // работает и для русских букв

bool checkName(std::string& s);       // фамилия, имя, отчество
bool checkAddress(std::string& s);
bool checkPhone(std::string& s);
bool checkEmail(std::string& s);
bool checkBirthDate(std::string& s);  // формат ГГГГ-ММ-ДД

}
