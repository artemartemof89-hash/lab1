#include "storage/FileContactRepository.h"
#include "core/ContactValidator.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <unordered_set>

namespace {
auto byId(std::vector<Contact>& contacts, ContactId id) {
    return std::find_if(contacts.begin(), contacts.end(),
                        [id](const Contact& contact) { return contact.id == id; });
}

[[noreturn]] void malformed() {
    throw std::runtime_error("Файл контактов повреждён или имеет неизвестный формат.");
}
}

FileContactRepository::FileContactRepository(std::filesystem::path path) : path_(std::move(path)) {}

std::vector<Contact> FileContactRepository::loadAll() const {
    std::ifstream input(path_);
    if (!input) {
        if (!std::filesystem::exists(path_)) {
            return {};
        }
        throw std::runtime_error("Не удалось открыть файл контактов.");
    }

    std::string line;
    if (!std::getline(input, line) || line != "PHONEBOOK 1") {
        malformed();
    }

    std::vector<Contact> contacts;
    std::unordered_set<ContactId> ids;
    while (std::getline(input, line)) {
        std::istringstream row(line);
        Contact contact;
        std::string birthday;
        std::size_t count{};
        if (!(row >> contact.id >> std::quoted(contact.firstName) >> std::quoted(contact.lastName)
                  >> std::quoted(contact.middleName) >> std::quoted(contact.address)
                  >> std::quoted(birthday) >> std::quoted(contact.email) >> count) ||
            contact.id <= 0 || !ids.insert(contact.id).second || count > line.size()) {
            malformed();
        }
        for (std::size_t index = 0; index < count; ++index) {
            int type{};
            std::string number;
            if (!(row >> type >> std::quoted(number)) || type < 0 || type > 2) {
                malformed();
            }
            contact.phones.push_back({static_cast<PhoneType>(type), number});
        }
        if (!(row >> std::ws).eof()) {
            malformed();
        }
        contact.birthDate = ContactValidator::parseDate(birthday);
        ContactValidator::normalize(contact);
        contacts.push_back(std::move(contact));
    }
    if (input.bad() || !input.eof()) {
        throw std::runtime_error("Ошибка чтения файла контактов.");
    }
    return contacts;
}

void FileContactRepository::save(const std::vector<Contact>& contacts) const {
    auto temporary = path_;
    temporary += ".tmp";
    try {
        std::ofstream output(temporary);
        output.exceptions(std::ios::failbit | std::ios::badbit);
        output << "PHONEBOOK 1\n";
        for (const auto& contact : contacts) {
            output << contact.id << ' ' << std::quoted(contact.firstName) << ' '
                   << std::quoted(contact.lastName) << ' ' << std::quoted(contact.middleName) << ' '
                   << std::quoted(contact.address) << ' '
                   << std::quoted(ContactValidator::formatDate(contact.birthDate)) << ' '
                   << std::quoted(contact.email) << ' ' << contact.phones.size();
            for (const auto& phone : contact.phones) {
                output << ' ' << static_cast<int>(phone.type) << ' ' << std::quoted(phone.number);
            }
            output << '\n';
        }
        output.close();
        std::filesystem::rename(temporary, path_);
    } catch (const std::exception&) {
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        throw std::runtime_error("Не удалось сохранить файл контактов.");
    }
}

ContactId FileContactRepository::add(Contact contact) {
    auto contacts = loadAll();
    for (const auto& current : contacts) {
        contact.id = std::max(contact.id, current.id);
    }
    if (contact.id == std::numeric_limits<ContactId>::max()) {
        throw std::runtime_error("Закончились идентификаторы контактов.");
    }
    ++contact.id;
    contacts.push_back(std::move(contact));
    save(contacts);
    return contacts.back().id;
}

void FileContactRepository::update(const Contact& contact) {
    auto contacts = loadAll();
    const auto entry = byId(contacts, contact.id);
    if (entry == contacts.end()) {
        throw std::invalid_argument("Контакт не найден.");
    }
    *entry = contact;
    save(contacts);
}

void FileContactRepository::remove(ContactId id) {
    auto contacts = loadAll();
    const auto entry = byId(contacts, id);
    if (entry == contacts.end()) {
        throw std::invalid_argument("Контакт не найден.");
    }
    contacts.erase(entry);
    save(contacts);
}
