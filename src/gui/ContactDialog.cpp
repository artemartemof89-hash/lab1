#include "gui/ContactDialog.h"
#include "core/ContactValidator.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

ContactDialog::ContactDialog(Contact contact, QWidget* parent)
    : QDialog(parent), contact_(std::move(contact)), phones_(new QTableWidget(0, 3, this)) {
    setWindowTitle(contact_.id ? "Редактирование контакта" : "Новый контакт");
    resize(520, 460);

    auto* layout = new QVBoxLayout(this);
    auto* form = new QFormLayout;
    layout->addLayout(form);

    const QStringList labels = {"Имя *", "Фамилия *", "Отчество", "Адрес", "Дата рождения", "Email *"};
    const std::array<std::string, 6> values = {
        contact_.firstName, contact_.lastName, contact_.middleName, contact_.address,
        ContactValidator::formatDate(contact_.birthDate), contact_.email
    };
    for (std::size_t index = 0; index < inputs_.size(); ++index) {
        inputs_[index] = new QLineEdit(QString::fromStdString(values[index]), this);
        form->addRow(labels[static_cast<qsizetype>(index)], inputs_[index]);
    }
    inputs_[4]->setPlaceholderText("ДД.ММ.ГГГГ");

    phones_->setHorizontalHeaderLabels({"Тип", "Телефон *", ""});
    phones_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    phones_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    phones_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    phones_->verticalHeader()->hide();
    phones_->setSelectionMode(QAbstractItemView::SingleSelection);
    layout->addWidget(phones_);

    auto* buttons = new QHBoxLayout;
    auto* add = new QPushButton("Добавить номер", this);
    add->setAutoDefault(false);
    buttons->addWidget(add);
    buttons->addStretch();
    layout->addLayout(buttons);
    connect(add, &QPushButton::clicked, this, [this] {
        addPhone(PhoneType::Work, {});
        auto* editor = phones_->cellWidget(phones_->rowCount() - 1, 1);
        editor->setFocus();
    });

    for (const auto& phone : contact_.phones) {
        addPhone(phone.type, phone.number);
    }
    if (contact_.phones.empty()) {
        addPhone(PhoneType::Work, {});
    }

    auto* actions = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    actions->button(QDialogButtonBox::Save)->setText("Сохранить");
    actions->button(QDialogButtonBox::Cancel)->setText("Отмена");
    connect(actions, &QDialogButtonBox::accepted, this, &ContactDialog::accept);
    connect(actions, &QDialogButtonBox::rejected, this, &ContactDialog::reject);
    layout->addWidget(actions);
    inputs_[0]->setFocus();
}

void ContactDialog::addPhone(PhoneType type, const std::string& number) {
    const int row = phones_->rowCount();
    phones_->insertRow(row);
    auto* types = new QComboBox(phones_);
    for (const auto* label : phoneTypeNames) {
        types->addItem(QString::fromUtf8(label));
    }
    types->setCurrentIndex(static_cast<int>(type));
    phones_->setCellWidget(row, 0, types);
    auto* editor = new QLineEdit(QString::fromStdString(number), phones_);
    editor->setPlaceholderText("+7(812)123-45-67");
    phones_->setCellWidget(row, 1, editor);
    auto* remove = new QPushButton("Удалить", phones_);
    remove->setAutoDefault(false);
    phones_->setCellWidget(row, 2, remove);
    connect(remove, &QPushButton::clicked, this, [this, remove] {
        for (int candidate = 0; candidate < phones_->rowCount(); ++candidate) {
            if (phones_->cellWidget(candidate, 2) == remove) {
                phones_->removeRow(candidate);
                break;
            }
        }
    });
}

const Contact& ContactDialog::contact() const {
    return contact_;
}

void ContactDialog::accept() {
    try {
        Contact updated;
        updated.id = contact_.id;
        updated.firstName = inputs_[0]->text().toStdString();
        updated.lastName = inputs_[1]->text().toStdString();
        updated.middleName = inputs_[2]->text().toStdString();
        updated.address = inputs_[3]->text().toStdString();
        updated.birthDate = ContactValidator::parseDate(inputs_[4]->text().toStdString());
        updated.email = inputs_[5]->text().toStdString();
        for (int row = 0; row < phones_->rowCount(); ++row) {
            const auto* type = qobject_cast<QComboBox*>(phones_->cellWidget(row, 0));
            const auto* number = qobject_cast<QLineEdit*>(phones_->cellWidget(row, 1));
            updated.phones.push_back({static_cast<PhoneType>(type->currentIndex()),
                                      number->text().toStdString()});
        }
        ContactValidator::normalize(updated);
        contact_ = std::move(updated);
        QDialog::accept();
    } catch (const std::exception& error) {
        QMessageBox::warning(this, "Проверьте данные", QString::fromUtf8(error.what()));
    }
}
