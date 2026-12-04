#include "gui/MainWindow.h"
#include "gui/ContactDialog.h"

#include <QAction>
#include <QHeaderView>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QTableWidget>
#include <QToolButton>
#include <QVBoxLayout>

MainWindow::MainWindow(PhoneBookManager& book, const QString& storage)
    : book_(book), storage_(storage), table_(new QTableWidget(0, 7, this)),
      search_(new QLineEdit(this)), edit_(new QPushButton("Изменить", this)),
      remove_(new QPushButton("Удалить", this)) {
    setWindowTitle("Телефонный справочник");
    resize(1080, 550);

    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    auto* toolbar = new QHBoxLayout;
    layout->addLayout(toolbar);
    auto* add = new QPushButton("Добавить контакт", this);
    toolbar->addWidget(add);
    toolbar->addWidget(edit_);
    toolbar->addWidget(remove_);
    toolbar->addSpacing(14);
    search_->setPlaceholderText("Поиск контактов");
    search_->setClearButtonEnabled(true);
    toolbar->addWidget(search_, 1);

    QStringList headers;
    auto* menuButton = new QToolButton(this);
    menuButton->setText("Поля поиска");
    menuButton->setPopupMode(QToolButton::InstantPopup);
    auto* menu = new QMenu(menuButton);
    for (std::size_t index = 0; index < searchFields_.size(); ++index) {
        const auto label = QString::fromUtf8(fieldNames[index]);
        headers << label;
        auto* action = menu->addAction(label);
        action->setCheckable(true);
        action->setChecked(true);
        searchFields_[index] = action;
        connect(action, &QAction::toggled, this, &MainWindow::refresh);
    }
    menuButton->setMenu(menu);
    toolbar->addWidget(menuButton);

    table_->setHorizontalHeaderLabels(headers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setAlternatingRowColors(true);
    table_->verticalHeader()->hide();
    auto* header = table_->horizontalHeader();
    header->setSectionsClickable(true);
    header->setSortIndicatorShown(true);
    header->setSortIndicator(static_cast<int>(Field::LastName), Qt::AscendingOrder);
    header->setStretchLastSection(true);
    table_->setColumnWidth(static_cast<int>(Field::Address), 175);
    table_->setColumnWidth(static_cast<int>(Field::Email), 160);
    layout->addWidget(table_, 1);
    setCentralWidget(central);

    connect(add, &QPushButton::clicked, this, [this] { editContact(false); });
    connect(edit_, &QPushButton::clicked, this, [this] { editContact(true); });
    connect(remove_, &QPushButton::clicked, this, &MainWindow::deleteContact);
    connect(search_, &QLineEdit::textChanged, this, &MainWindow::refresh);
    connect(header, &QHeaderView::sortIndicatorChanged, this, &MainWindow::refresh);
    connect(table_, &QTableWidget::cellDoubleClicked, this, [this] { editContact(true); });
    connect(table_, &QTableWidget::itemSelectionChanged, this, [this] {
        const auto enabled = selectedId().has_value();
        edit_->setEnabled(enabled);
        remove_->setEnabled(enabled);
    });
    reload();
}

std::optional<ContactId> MainWindow::selectedId() const {
    const auto rows = table_->selectionModel()->selectedRows();
    if (rows.isEmpty()) {
        return std::nullopt;
    }
    return table_->item(rows.first().row(), 0)->data(Qt::UserRole).toLongLong();
}

void MainWindow::reload() {
    const auto previous = selectedId();
    std::vector<Field> fields;
    for (std::size_t index = 0; index < searchFields_.size(); ++index) {
        if (searchFields_[index]->isChecked()) {
            fields.push_back(static_cast<Field>(index));
        }
    }
    const auto* header = table_->horizontalHeader();
    const auto sortField = static_cast<Field>(header->sortIndicatorSection());
    const auto results = book_.find(search_->text().toStdString(), fields, sortField,
                                    header->sortIndicatorOrder() == Qt::AscendingOrder);

    table_->clearSelection();
    table_->clearContents();
    table_->setRowCount(static_cast<int>(results.size()));
    int selectedRow = -1;
    int row = 0;
    for (const auto& contact : results) {
        for (int column = 0; column < table_->columnCount(); ++column) {
            const auto text = QString::fromStdString(PhoneBookManager::display(contact, static_cast<Field>(column)));
            auto* item = new QTableWidgetItem(text);
            item->setToolTip(text);
            item->setData(Qt::UserRole, QVariant::fromValue(static_cast<qlonglong>(contact.id)));
            table_->setItem(row, column, item);
        }
        if (previous && contact.id == *previous) {
            selectedRow = row;
        }
        ++row;
    }

    if (selectedRow >= 0) {
        table_->selectRow(selectedRow);
    }
    edit_->setEnabled(selectedRow >= 0);
    remove_->setEnabled(selectedRow >= 0);
    statusBar()->showMessage(QString("Хранилище: %1　 |　 Контактов: %2").arg(storage_).arg(results.size()));
}

void MainWindow::refresh() {
    try {
        reload();
    } catch (const std::exception& error) {
        showError(error);
    }
}

void MainWindow::showError(const std::exception& error) {
    QMessageBox::critical(this, "Ошибка справочника", QString::fromUtf8(error.what()));
}

void MainWindow::editContact(bool existing) {
    try {
        Contact contact;
        if (existing) {
            const auto id = selectedId();
            if (!id) {
                return;
            }
            contact = book_.get(*id);
        }
        ContactDialog dialog(std::move(contact), this);
        while (dialog.exec() == QDialog::Accepted) {
            try {
                if (existing) {
                    book_.update(dialog.contact());
                } else {
                    book_.add(dialog.contact());
                }
            } catch (const std::exception& error) {
                showError(error);
                continue;
            }
            refresh();
            break;
        }
    } catch (const std::exception& error) {
        showError(error);
    }
}

void MainWindow::deleteContact() {
    const auto id = selectedId();
    if (!id) {
        return;
    }
    QMessageBox confirmation(QMessageBox::Question, "Удаление контакта", "Удалить выбранный контакт?",
                             QMessageBox::NoButton, this);
    const auto* confirm = confirmation.addButton("Удалить", QMessageBox::AcceptRole);
    auto* cancel = confirmation.addButton("Отмена", QMessageBox::RejectRole);
    confirmation.setDefaultButton(cancel);
    confirmation.exec();
    if (confirmation.clickedButton() != confirm) {
        return;
    }
    try {
        book_.remove(*id);
        refresh();
    } catch (const std::exception& error) {
        showError(error);
    }
}
