#pragma once

#include "core/PhoneBookManager.h"

class ConsoleUI {
public:
    explicit ConsoleUI(PhoneBookManager& book);
    void run();

private:
    Contact readContact(Contact contact);
    void showContacts(bool search);

    PhoneBookManager& book_;
};
