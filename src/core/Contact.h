#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

using ContactId = std::int64_t;

enum class PhoneType { Work, Home, Service };
inline constexpr const char* phoneTypeNames[] = {"Рабочий", "Домашний", "Служебный"};

struct PhoneNumber {
    PhoneType type;
    std::string number;
};

struct Date {
    int year;
    int month;
    int day;

    bool operator<(const Date& other) const {
        return std::tie(year, month, day) < std::tie(other.year, other.month, other.day);
    }
};

struct Contact {
    ContactId id{};
    std::string firstName;
    std::string lastName;
    std::string middleName;
    std::string address;
    std::optional<Date> birthDate;
    std::string email;
    std::vector<PhoneNumber> phones;
};

enum class Field { FirstName, LastName, MiddleName, Address, BirthDate, Email, Phones };
inline constexpr const char* fieldNames[] = {
    "Имя", "Фамилия", "Отчество", "Адрес", "Дата рождения", "Email", "Телефоны"
};
