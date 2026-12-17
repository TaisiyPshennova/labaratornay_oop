#include "MainWindow.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include "ContactDialog.h"

MainWindow::MainWindow(IStorage* storage, QWidget* parent)
    : QMainWindow(parent), storage_(storage) {
    setWindowTitle("Телефонный справочник");

    searchEdit_ = new QLineEdit;
    searchEdit_->setPlaceholderText("Поиск по всем полям...");
    QPushButton* addBtn = new QPushButton("Добавить");
    QPushButton* editBtn = new QPushButton("Изменить");
    QPushButton* deleteBtn = new QPushButton("Удалить");

    QHBoxLayout* top = new QHBoxLayout;
    top->addWidget(searchEdit_, 1);
    top->addWidget(addBtn);
    top->addWidget(editBtn);
    top->addWidget(deleteBtn);

    table_ = new QTableWidget(0, 7);
    table_->setHorizontalHeaderLabels({"Фамилия", "Имя", "Отчество", "Адрес",
                                       "Дата рождения", "Email", "Телефоны"});
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->horizontalHeader()->setStretchLastSection(true);
    table_->setSortingEnabled(true);   // сортировка по клику на заголовок

    QWidget* central = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(central);
    layout->addLayout(top);
    layout->addWidget(table_);
    setCentralWidget(central);

    connect(addBtn, &QPushButton::clicked, this, &MainWindow::onAdd);
    connect(editBtn, &QPushButton::clicked, this, &MainWindow::onEdit);
    connect(deleteBtn, &QPushButton::clicked, this, &MainWindow::onDelete);
    connect(table_, &QTableWidget::cellDoubleClicked, this, [this]() { onEdit(); });
    connect(searchEdit_, &QLineEdit::textChanged, this, &MainWindow::onSearchChanged);

    reload();
}

void MainWindow::reload() {
    contacts_ = storage_->loadAll();

    // На время заполнения сортировку выключаем, иначе строки "прыгают"
    table_->setSortingEnabled(false);
    table_->setRowCount(0);
    table_->setRowCount(static_cast<int>(contacts_.size()));

    for (int row = 0; row < static_cast<int>(contacts_.size()); ++row) {
        const Contact& c = contacts_[row];

        QStringList phones;
        for (const Phone& p : c.phones)
            phones << QString("%1: %2").arg(QString::fromStdString(p.type),
                                            QString::fromStdString(p.number));

        QStringList values = {QString::fromStdString(c.lastName),
                              QString::fromStdString(c.firstName),
                              QString::fromStdString(c.middleName),
                              QString::fromStdString(c.address),
                              QString::fromStdString(c.birthDate),
                              QString::fromStdString(c.email),
                              phones.join(", ")};
        for (int col = 0; col < values.size(); ++col)
            table_->setItem(row, col, new QTableWidgetItem(values[col]));

        table_->item(row, 0)->setData(Qt::UserRole, c.id);   // прячем id в первой ячейке
    }

    table_->setSortingEnabled(true);
    onSearchChanged(searchEdit_->text());
}

Contact* MainWindow::selectedContact() {
    int row = table_->currentRow();
    if (row < 0 || !table_->item(row, 0)) return nullptr;

    int id = table_->item(row, 0)->data(Qt::UserRole).toInt();
    for (Contact& c : contacts_)
        if (c.id == id) return &c;
    return nullptr;
}

void MainWindow::onAdd() {
    ContactDialog dialog(Contact(), this);
    if (dialog.exec() != QDialog::Accepted) return;

    Contact c = dialog.contact();
    if (!storage_->add(c))
        QMessageBox::critical(this, "Ошибка", "Не удалось сохранить контакт.");
    reload();
}

void MainWindow::onEdit() {
    Contact* selected = selectedContact();
    if (!selected) {
        QMessageBox::information(this, "Изменить", "Сначала выберите контакт в таблице.");
        return;
    }

    ContactDialog dialog(*selected, this);
    if (dialog.exec() != QDialog::Accepted) return;

    if (!storage_->update(dialog.contact()))
        QMessageBox::critical(this, "Ошибка", "Не удалось сохранить изменения.");
    reload();
}

void MainWindow::onDelete() {
    Contact* selected = selectedContact();
    if (!selected) {
        QMessageBox::information(this, "Удалить", "Сначала выберите контакт в таблице.");
        return;
    }

    if (QMessageBox::question(this, "Удаление", "Удалить выбранный контакт?") != QMessageBox::Yes)
        return;

    if (!storage_->remove(selected->id))
        QMessageBox::critical(this, "Ошибка", "Не удалось удалить контакт.");
    reload();
}

// Поиск сразу по всем столбцам: строка видна, если запрос есть хотя бы в одной ячейке
void MainWindow::onSearchChanged(const QString& text) {
    QString query = text.trimmed();
    for (int row = 0; row < table_->rowCount(); ++row) {
        bool match = query.isEmpty();
        for (int col = 0; col < table_->columnCount() && !match; ++col) {
            QTableWidgetItem* item = table_->item(row, col);
            if (item && item->text().contains(query, Qt::CaseInsensitive)) match = true;
        }
        table_->setRowHidden(row, !match);
    }
}
