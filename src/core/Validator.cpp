#include "Validator.h"

#include <algorithm>
#include <codecvt>
#include <ctime>
#include <locale>
#include <regex>

#if defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif

namespace {

// Русские буквы в UTF-8 занимают 2 байта, поэтому для имён
// переводим строку в wstring и используем wregex.
std::wstring toWide(const std::string& s) {
    try {
        std::wstring_convert<std::codecvt_utf8<wchar_t>> conv;
        return conv.from_bytes(s);
    } catch (...) {
        return L"";
    }
}

std::string toUtf8(const std::wstring& w) {
    std::wstring_convert<std::codecvt_utf8<wchar_t>> conv;
    return conv.to_bytes(w);
}

}  // namespace

namespace Validator {

std::string trim(const std::string& s) {
    const char* spaces = " \t\r\n";
    size_t begin = s.find_first_not_of(spaces);
    if (begin == std::string::npos) return "";
    size_t end = s.find_last_not_of(spaces);
    return s.substr(begin, end - begin + 1);
}

std::string toLower(const std::string& s) {
    std::wstring w = toWide(s);
    for (wchar_t& c : w) {
        if (c >= L'A' && c <= L'Z') c += 32;
        else if (c >= 0x410 && c <= 0x42F) c += 32;   // А-Я -> а-я
        else if (c == 0x401) c = 0x451;               // Ё -> ё
    }
    return toUtf8(w);
}

// Начинается с буквы, дальше буквы/цифры/пробел/дефис, на дефис не заканчивается
bool checkName(std::string& s) {
    s = trim(s);
    static const std::wregex re(
        L"^[A-Za-zА-Яа-яЁё]([A-Za-zА-Яа-яЁё0-9 \\-]*[A-Za-zА-Яа-яЁё0-9])?$");
    return std::regex_match(toWide(s), re);
}

// Адрес — любой текст, но без символа '|' (он разделитель в файле)
bool checkAddress(std::string& s) {
    s = trim(s);
    static const std::regex re("^[^|]*$");
    return std::regex_match(s, re);
}

// +78121234567, 88121234567, +7(812)1234567, 8(812)1234567,
// +7(812)123-45-67, 8(812)123-45-67
bool checkPhone(std::string& s) {
    s = trim(s);
    static const std::regex re(R"(^(\+7|8)(\d{10}|\(\d{3}\)(\d{7}|\d{3}-\d{2}-\d{2}))$)");
    return std::regex_match(s, re);
}

bool checkEmail(std::string& s) {
    // убираем вообще все пробелы (в том числе вокруг @)
    s.erase(std::remove_if(s.begin(), s.end(),
                           [](unsigned char c) { return std::isspace(c); }),
            s.end());
    static const std::regex re(R"(^[A-Za-z0-9]+@[A-Za-z0-9]+(\.[A-Za-z0-9]+)*$)");
    return std::regex_match(s, re);
}

bool checkBirthDate(std::string& s) {
    s = trim(s);
    static const std::regex re(R"(^(\d{4})-(\d{2})-(\d{2})$)");
    std::smatch m;
    if (!std::regex_match(s, m, re)) return false;

    int year = std::stoi(m[1]);
    int month = std::stoi(m[2]);
    int day = std::stoi(m[3]);

    if (year < 1900 || month < 1 || month > 12 || day < 1) return false;

    static const int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    int maxDay = daysInMonth[month - 1];
    if (month == 2 && leap) maxDay = 29;
    if (day > maxDay) return false;

    // дата должна быть меньше текущей
    std::time_t t = std::time(nullptr);
    std::tm* now = std::localtime(&t);
    int today = (now->tm_year + 1900) * 10000 + (now->tm_mon + 1) * 100 + now->tm_mday;
    return year * 10000 + month * 100 + day < today;
}

}  // namespace Validator
