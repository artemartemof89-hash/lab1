#include "core/ContactValidator.h"

#include <algorithm>
#include <codecvt>
#include <ctime>
#include <iomanip>
#include <locale>
#include <regex>
#include <sstream>
#include <stdexcept>

namespace {
const std::locale& textLocale() {
    static const std::locale locale = [] {
        for (const char* name : {"C.UTF-8", "en_US.UTF-8", ".UTF-8", ""}) {
            try {
                std::locale candidate(name);
                if (std::use_facet<std::ctype<wchar_t>>(candidate).is(std::ctype_base::alpha, L'Я')) {
                    return candidate;
                }
            } catch (const std::runtime_error&) {
            }
        }
        throw std::runtime_error("Нужна системная локаль UTF-8.");
    }();
    return locale;
}

using Utf8 = std::wstring_convert<std::codecvt_utf8<wchar_t>>;

std::wstring decode(const std::string& value) {
    Utf8 utf8;
    auto decoded = utf8.from_bytes(value);
    if (utf8.converted() != value.size()) {
        throw std::invalid_argument("Некорректная строка UTF-8.");
    }
    return decoded;
}

std::string trim(const std::string& value) {
    const auto decoded = decode(value);
    const auto& ctype = std::use_facet<std::ctype<wchar_t>>(textLocale());
    const auto isContent = [&](wchar_t character) {
        return !ctype.is(std::ctype_base::space, character);
    };
    const auto first = std::find_if(decoded.begin(), decoded.end(), isContent);
    const auto last = std::find_if(decoded.rbegin(), decoded.rend(), isContent).base();
    return first < last ? Utf8{}.to_bytes(std::wstring(first, last))
                        : std::string{};
}

std::wregex textPattern(const wchar_t* pattern) {
    std::wregex regex;
    regex.imbue(textLocale());
    regex.assign(pattern);
    return regex;
}

void checkName(std::string& value, bool required, const char* error) {
    static const auto pattern = textPattern(L"[[:alpha:]]([[:alpha:]0-9 -]*[[:alpha:]0-9])?");
    value = trim(value);
    if ((required || !value.empty()) && !std::regex_match(decode(value), pattern)) {
        throw std::invalid_argument(error);
    }
}

void checkDate(const Date& date) {
    const auto [year, month, day] = date;
    constexpr int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    if (year < 1 || year > 9999 || month < 1 || month > 12 || day < 1 ||
        day > days[month - 1] + (month == 2 && leap)) {
        throw std::invalid_argument("Дата рождения не существует.");
    }
    const auto now = std::time(nullptr);
    const auto* local = std::localtime(&now);
    if (!local || !(date < Date{local->tm_year + 1900, local->tm_mon + 1, local->tm_mday})) {
        throw std::invalid_argument("Дата рождения должна быть раньше сегодняшней.");
    }
}
}

void ContactValidator::normalize(Contact& contact) {
    checkName(contact.firstName, true, "Некорректное имя.");
    checkName(contact.lastName, true, "Некорректная фамилия.");
    checkName(contact.middleName, false, "Некорректное отчество.");

    static const auto addressPattern = textPattern(L"[[:alnum:] .,/№()'«»#-]*");
    contact.address = trim(contact.address);
    if (!std::regex_match(decode(contact.address), addressPattern)) {
        throw std::invalid_argument("Некорректный адрес.");
    }

    static const std::regex emailPattern(R"([A-Za-z0-9]+@[A-Za-z0-9]+(\.[A-Za-z0-9]+)*)");
    contact.email = trim(contact.email);
    const auto at = contact.email.find('@');
    if (at != std::string::npos) {
        contact.email = trim(contact.email.substr(0, at)) + "@" + trim(contact.email.substr(at + 1));
    }
    if (!std::regex_match(contact.email, emailPattern)) {
        throw std::invalid_argument("Некорректный email.");
    }

    if (contact.birthDate) {
        checkDate(*contact.birthDate);
    }
    if (contact.phones.empty()) {
        throw std::invalid_argument("Укажите хотя бы один телефон.");
    }

    static const std::regex phonePattern(R"((\+7|8)([0-9]{10}|\([0-9]{3}\)([0-9]{7}|[0-9]{3}-[0-9]{2}-[0-9]{2})))");
    for (auto& phone : contact.phones) {
        const auto type = static_cast<int>(phone.type);
        phone.number = trim(phone.number);
        if (type < 0 || type > 2 || !std::regex_match(phone.number, phonePattern)) {
            throw std::invalid_argument("Некорректный телефон: " + phone.number);
        }
    }
}

std::optional<Date> ContactValidator::parseDate(const std::string& value) {
    static const std::regex pattern(R"(([0-9]{2})\.([0-9]{2})\.([0-9]{4}))");
    const auto cleaned = trim(value);
    if (cleaned.empty()) {
        return std::nullopt;
    }
    std::smatch parts;
    if (!std::regex_match(cleaned, parts, pattern)) {
        throw std::invalid_argument("Введите дату в формате ДД.ММ.ГГГГ.");
    }
    const Date date{std::stoi(parts[3]), std::stoi(parts[2]), std::stoi(parts[1])};
    checkDate(date);
    return date;
}

std::string ContactValidator::formatDate(const std::optional<Date>& date) {
    if (!date) {
        return {};
    }
    std::ostringstream stream;
    stream << std::setfill('0') << std::setw(2) << date->day << '.'
           << std::setw(2) << date->month << '.' << std::setw(4) << date->year;
    return stream.str();
}

std::string ContactValidator::fold(const std::string& value) {
    auto wide = decode(value);
    if (!wide.empty()) {
        std::use_facet<std::ctype<wchar_t>>(textLocale()).tolower(wide.data(), wide.data() + wide.size());
    }
    return Utf8{}.to_bytes(wide);
}
