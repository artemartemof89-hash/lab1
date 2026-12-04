#include "cli/ConsoleUI.h"
#include "core/ContactValidator.h"

#include <charconv>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {
struct EndOfInput {};

std::string prompt(const std::string& label) {
    std::cout << label;
    std::string value;
    if (!std::getline(std::cin, value)) {
        throw EndOfInput{};
    }
    return value;
}

ContactId number(const std::string& text) {
    ContactId value{};
    const auto end = text.data() + text.size();
    const auto parsed = std::from_chars(text.data(), end, value);
    if (parsed.ec != std::errc{} || parsed.ptr != end || value <= 0) {
        throw std::invalid_argument("Введите положительное целое число.");
    }
    return value;
}

std::string editField(const char* label, const std::string& current, bool editing) {
    std::string value = prompt(std::string(label) + (editing ? " [" + current + "]: " : ": "));
    if (editing && value.empty()) {
        return current;
    }
    return editing && value == "-" ? std::string{} : value;
}

void printFieldOptions() {
    for (int index = 0; index < 7; ++index) {
        std::cout << index + 1 << ". " << fieldNames[index] << '\n';
    }
}

Field parseField(const std::string& input) {
    const auto index = number(input);
    if (index > 7) {
        throw std::invalid_argument("Номер поля должен быть от 1 до 7.");
    }
    return static_cast<Field>(index - 1);
}
}

ConsoleUI::ConsoleUI(PhoneBookManager& book) : book_(book) {}

Contact ConsoleUI::readContact(Contact contact) {
    const bool editing = contact.id != 0;
    if (editing) {
        std::cout << "Enter оставляет текущее значение, дефис очищает необязательное поле.\n";
    }
    contact.firstName = editField("Имя", contact.firstName, editing);
    contact.lastName = editField("Фамилия", contact.lastName, editing);
    contact.middleName = editField("Отчество", contact.middleName, editing);
    contact.address = editField("Адрес", contact.address, editing);
    contact.birthDate = ContactValidator::parseDate(editField(
        "Дата рождения (ДД.ММ.ГГГГ)", ContactValidator::formatDate(contact.birthDate), editing));
    contact.email = editField("Email", contact.email, editing);

    if (editing) {
        std::cout << "Текущие телефоны: " << PhoneBookManager::display(contact, Field::Phones) << '\n';
        const auto choice = prompt("Введите 1, чтобы заново заполнить телефоны, или Enter, чтобы оставить их: ");
        if (choice.empty()) {
            return contact;
        }
        if (choice != "1") {
            throw std::invalid_argument("Введите 1 или нажмите Enter.");
        }
    }

    contact.phones.clear();
    for (;;) {
        const auto phone = prompt("Телефон (Enter завершает список): ");
        if (phone.empty()) {
            break;
        }
        const auto type = number(prompt("Тип (1 — рабочий, 2 — домашний, 3 — служебный): "));
        if (type > 3) {
            throw std::invalid_argument("Тип телефона должен быть от 1 до 3.");
        }
        contact.phones.push_back({static_cast<PhoneType>(type - 1), phone});
    }
    return contact;
}

void ConsoleUI::showContacts(bool search) {
    std::string query;
    std::vector<Field> fields;
    printFieldOptions();
    if (search) {
        query = prompt("Строка поиска: ");
        std::istringstream selection(prompt("Номера полей через пробел (Enter — все): "));
        for (std::string field; selection >> field;) {
            fields.push_back(parseField(field));
        }
        if (fields.empty()) {
            for (int index = 0; index < 7; ++index) {
                fields.push_back(static_cast<Field>(index));
            }
        }
    }
    const auto sortInput = prompt("Поле сортировки (Enter — фамилия): ");
    const auto sortField = sortInput.empty() ? Field::LastName : parseField(sortInput);
    const auto order = prompt("Порядок (1 — по убыванию, Enter — по возрастанию): ");
    if (order != "" && order != "1") {
        throw std::invalid_argument("Введите 1 или нажмите Enter.");
    }

    const auto contacts = book_.find(query, fields, sortField, order.empty());
    if (contacts.empty()) {
        std::cout << "Контакты не найдены.\n";
    }
    for (const auto& contact : contacts) {
        std::cout << "\nID: " << contact.id << '\n';
        for (int index = 0; index < 7; ++index) {
            std::cout << fieldNames[index] << ": "
                      << PhoneBookManager::display(contact, static_cast<Field>(index)) << '\n';
        }
    }
}

void ConsoleUI::run() {
    for (;;) {
        try {
            const auto action = prompt(
                "\n1. Список  2. Поиск  3. Добавить  4. Изменить  5. Удалить  0. Выход\n> ");
            if (action == "0") {
                return;
            }
            if (action == "1" || action == "2") {
                showContacts(action == "2");
            } else if (action == "3") {
                const auto id = book_.add(readContact({}));
                std::cout << "Добавлен контакт №" << id << ".\n";
            } else if (action == "4") {
                const auto id = number(prompt("ID контакта: "));
                book_.update(readContact(book_.get(id)));
                std::cout << "Контакт изменён.\n";
            } else if (action == "5") {
                const auto id = number(prompt("ID контакта: "));
                book_.remove(id);
                std::cout << "Контакт удалён.\n";
            } else {
                std::cout << "Выберите пункт меню от 0 до 5.\n";
            }
        } catch (const EndOfInput&) {
            return;
        } catch (const std::exception& error) {
            std::cerr << "Ошибка: " << error.what() << '\n';
        }
    }
}
