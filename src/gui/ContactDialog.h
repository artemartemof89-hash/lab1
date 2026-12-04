#pragma once

#include "core/Contact.h"

#include <QDialog>
#include <array>

class QLineEdit;
class QTableWidget;

class ContactDialog final : public QDialog {
public:
    explicit ContactDialog(Contact contact, QWidget* parent = nullptr);
    const Contact& contact() const;

protected:
    void accept() override;

private:
    void addPhone(PhoneType type, const std::string& number);

    Contact contact_;
    std::array<QLineEdit*, 6> inputs_{};
    QTableWidget* phones_;
};
