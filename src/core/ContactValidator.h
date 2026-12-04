#pragma once

#include "core/Contact.h"

class ContactValidator {
public:
    // Throws std::invalid_argument if a field fails validation.
    static void normalize(Contact& contact);
    static std::optional<Date> parseDate(const std::string& value);
    static std::string formatDate(const std::optional<Date>& date);
    static std::string fold(const std::string& value);
};
