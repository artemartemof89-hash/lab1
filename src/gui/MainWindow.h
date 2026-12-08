#pragma once

#include "core/PhoneBookManager.h"

#include <QMainWindow>
#include <array>
#include <exception>

class QAction;
class QLineEdit;
class QPushButton;
class QTableWidget;

class MainWindow final : public QMainWindow {
public:
    MainWindow(PhoneBookManager& book, const QString& storage);

private:
    void reload();
    void refresh();
    std::optional<ContactId> selectedId() const;
    void editContact(bool existing);
    void deleteContact();
    void showError(const std::exception& error);

    PhoneBookManager& book_;
    QString storage_;
    QTableWidget* table_;
    QLineEdit* search_;
    QPushButton* edit_;
    QPushButton* remove_;
    std::array<QAction*, 7> searchFields_{};
};
