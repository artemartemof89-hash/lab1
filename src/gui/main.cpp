#include "gui/MainWindow.h"
#include "storage/FileContactRepository.h"
#include "storage/PostgresContactRepository.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QMessageBox>
#include <memory>
#include <stdexcept>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("phonebook-gui");

    QCommandLineParser parser;
    parser.setApplicationDescription("Телефонный справочник с выбором хранилища");
    parser.addHelpOption();
    const QCommandLineOption storageOption("storage", "Хранилище: file или postgres.", "mode", "file");
    const QCommandLineOption fileOption("file", "Путь к файлу контактов.", "path", "contacts.db.txt");
    parser.addOptions({storageOption, fileOption});
    parser.process(app);

    try {
        std::unique_ptr<ContactRepository> repository;
        const QString storage = parser.value(storageOption);
        if (storage == "file") {
            repository = std::make_unique<FileContactRepository>(
                std::filesystem::u8path(parser.value(fileOption).toStdString()));
        } else if (storage == "postgres") {
            repository = std::make_unique<PostgresContactRepository>();
        } else {
            throw std::invalid_argument("Допустимые значения --storage: file и postgres.");
        }
        PhoneBookManager book(*repository);
        MainWindow window(book, storage == "file" ? "файл" : "PostgreSQL");
        window.show();
        return app.exec();
    } catch (const std::exception& error) {
        QMessageBox::critical(nullptr, "Не удалось открыть справочник", QString::fromUtf8(error.what()));
        return 1;
    }
}
