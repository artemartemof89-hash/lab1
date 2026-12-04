#pragma once

#include "core/ContactRepository.h"
#include <filesystem>

class FileContactRepository final : public ContactRepository {
public:
    explicit FileContactRepository(std::filesystem::path path);
    std::vector<Contact> loadAll() const override;
    ContactId add(Contact contact) override;
    void update(const Contact& contact) override;
    void remove(ContactId id) override;

private:
    void save(const std::vector<Contact>& contacts) const;
    std::filesystem::path path_;
};
