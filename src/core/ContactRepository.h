#pragma once

#include "core/Contact.h"

class ContactRepository {
public:
    virtual ~ContactRepository() = default;
    virtual std::vector<Contact> loadAll() const = 0;
    virtual ContactId add(Contact contact) = 0;
    virtual void update(const Contact& contact) = 0;
    virtual void remove(ContactId id) = 0;
};
