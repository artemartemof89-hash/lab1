#pragma once

#include "core/ContactRepository.h"

class PhoneBookManager {
public:
    explicit PhoneBookManager(ContactRepository& repository);

    ContactId add(Contact contact);
    void update(Contact contact);
    void remove(ContactId id);
    Contact get(ContactId id) const;

    std::vector<Contact> find(const std::string& query, const std::vector<Field>& fields,
                              Field sortField, bool ascending) const;
    static std::string display(const Contact& contact, Field field);

private:
    ContactRepository& repository_;
};
