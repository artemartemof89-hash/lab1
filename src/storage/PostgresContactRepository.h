#pragma once

#include "core/ContactRepository.h"

#include <QSqlDatabase>

class PostgresContactRepository final : public ContactRepository {
public:
    PostgresContactRepository();
    ~PostgresContactRepository() override;
    PostgresContactRepository(const PostgresContactRepository&) = delete;
    PostgresContactRepository& operator=(const PostgresContactRepository&) = delete;

    std::vector<Contact> loadAll() const override;
    ContactId add(Contact contact) override;
    void update(const Contact& contact) override;
    void remove(ContactId id) override;

private:
    void initialize();
    void insertPhones(const Contact& contact) const;
    void disconnect();
    QString connectionName_;
    QSqlDatabase database_;
};
