#include "cli/ConsoleUI.h"
#include "storage/FileContactRepository.h"

#include <iostream>
#include <string_view>

int main(int argc, char* argv[]) {
    if (argc > 2 || (argc == 2 && std::string_view(argv[1]) == "--help")) {
        std::cout << "Использование: phonebook [файл-контактов]\n";
        return argc > 2 ? 1 : 0;
    }
    FileContactRepository repository(argc == 2 ? argv[1] : "contacts.db.txt");
    PhoneBookManager book(repository);
    ConsoleUI(book).run();
}
