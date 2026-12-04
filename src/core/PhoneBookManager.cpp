#include "core/PhoneBookManager.h"
#include "core/ContactValidator.h"

#include <algorithm>
#include <stdexcept>

PhoneBookManager::PhoneBookManager(ContactRepository& repository) : repository_(repository) {}

ContactId PhoneBookManager::add(Contact contact) {
    ContactValidator::normalize(contact);
    return repository_.add(std::move(contact));
}

void PhoneBookManager::update(Contact contact) {
    ContactValidator::normalize(contact);
    repository_.update(contact);
}

void PhoneBookManager::remove(ContactId id) {
    repository_.remove(id);
}

Contact PhoneBookManager::get(ContactId id) const {
    for (auto& contact : repository_.loadAll()) {
        if (contact.id == id) {
            return std::move(contact);
        }
    }
    throw std::invalid_argument("Контакт не найден.");
}

std::vector<Contact> PhoneBookManager::find(const std::string& query, const std::vector<Field>& fields,
                                            Field sortField, bool ascending) const {
    auto contacts = repository_.loadAll();
    const auto term = ContactValidator::fold(query);
    if (!term.empty()) {
        contacts.erase(std::remove_if(contacts.begin(), contacts.end(), [&](const Contact& contact) {
            return std::none_of(fields.begin(), fields.end(), [&](Field field) {
                return ContactValidator::fold(display(contact, field)).find(term) != std::string::npos;
            });
        }), contacts.end());
    }

    std::stable_sort(contacts.begin(), contacts.end(), [&](const Contact& left, const Contact& right) {
        const auto& first = ascending ? left : right;
        const auto& second = ascending ? right : left;
        if (sortField == Field::BirthDate) {
            return first.birthDate < second.birthDate;
        }
        return ContactValidator::fold(display(first, sortField)) <
               ContactValidator::fold(display(second, sortField));
    });
    return contacts;
}

std::string PhoneBookManager::display(const Contact& contact, Field field) {
    switch (field) {
        case Field::FirstName: return contact.firstName;
        case Field::LastName: return contact.lastName;
        case Field::MiddleName: return contact.middleName;
        case Field::Address: return contact.address;
        case Field::BirthDate: return ContactValidator::formatDate(contact.birthDate);
        case Field::Email: return contact.email;
        case Field::Phones: {
            std::string result;
            for (const auto& phone : contact.phones) {
                if (!result.empty()) {
                    result += ", ";
                }
                result += std::string(phoneTypeNames[static_cast<int>(phone.type)]) + ": " + phone.number;
            }
            return result;
        }
    }
    return {};
}
