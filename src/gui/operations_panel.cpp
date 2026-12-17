#include "gui/operations_panel.hpp"
#include "gui/controls.hpp"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QVBoxLayout>

namespace gui {

OperationsPanel::OperationsPanel(QWidget* parent) : QFrame(parent) {
    setObjectName("operationsPanel");
    setMinimumWidth(310);
    setMaximumWidth(360);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(17, 15, 17, 17);
    layout->setSpacing(9);

    auto* operationRow = new QHBoxLayout;
    operations_ = new QComboBox;
    operations_->setObjectName("operations");
    operations_->setMinimumContentsLength(12);
    operations_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    operations_->setMinimumHeight(38);
    auto* insert = button(QStringLiteral("Вставить"));
    insert->setObjectName("insertOperation");
    connect(insert, &QPushButton::clicked, this, [this] {
        if (operations_->currentIndex() < 0) return;
        emit insertRequested(operations_->currentData().toString(),
                             operations_->currentData(Qt::UserRole + 1).toInt());
    });
    operationRow->addWidget(operations_, 1);
    operationRow->addWidget(insert);
    layout->addWidget(sectionTitle(QStringLiteral("ОПЕРАЦИИ")));
    layout->addLayout(operationRow);

    auto* nameRow = new QHBoxLayout;
    name_ = new QLineEdit("square");
    name_->setObjectName("operationName");
    name_->setAccessibleName(QStringLiteral("Имя операции"));
    name_->setMaxLength(32);
    arity_ = new QComboBox;
    arity_->setObjectName("arity");
    arity_->setAccessibleName(QStringLiteral("Число аргументов"));
    arity_->addItem(QStringLiteral("1 арг."), 1);
    arity_->addItem(QStringLiteral("2 арг."), 2);
    nameRow->addWidget(name_, 1);
    nameRow->addWidget(arity_);
    layout->addSpacing(8);
    layout->addWidget(new QLabel(QStringLiteral("Новая операция")));
    layout->addLayout(nameRow);

    formula_ = new QLineEdit("x^2");
    formula_->setObjectName("formula");
    formula_->setMaxLength(4096);
    auto* formulaLabel = sectionTitle(QStringLiteral("Формула через x и y"));
    formulaLabel->setBuddy(formula_);
    layout->addWidget(formulaLabel);
    layout->addWidget(formula_);
    auto* add = button(QStringLiteral("+ Добавить операцию"), true);
    add->setObjectName("addOperation");
    connect(add, &QPushButton::clicked, this, [this] {
        emit addRequested(name_->text(), arity_->currentData().toInt(), formula_->text());
    });
    layout->addWidget(add);
    auto* remove = button(QStringLiteral("Удалить выбранную свою операцию"));
    remove->setObjectName("removeOperation");
    connect(remove, &QPushButton::clicked, this, [this] {
        emit removeRequested(operations_->currentData().toString());
    });
    layout->addWidget(remove);
}

void OperationsPanel::refresh(const calc::OperationRegistry::Entries& operations, const QString& selected) {
    operations_->clear();
    for (const auto& [name, operation] : operations) {
        const auto key = QString::fromStdString(name);
        auto label = key + (operation->arity() == 1 ? "(x)" : "(x, y)");
        if (operation->isFormula()) label += QStringLiteral("  · своя");
        operations_->addItem(label, key);
        const int index = operations_->count() - 1;
        operations_->setItemData(index, label, Qt::ToolTipRole);
        operations_->setItemData(index, operation->arity(), Qt::UserRole + 1);
    }
    if (const int index = operations_->findData(selected); index >= 0) {
        operations_->setCurrentIndex(index);
    }
}

}
