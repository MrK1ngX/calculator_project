#include "calculator_window.hpp"

#include <QComboBox>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QShortcut>
#include <QVBoxLayout>

#include <exception>
#include <utility>

namespace gui {

CalculatorWindow::CalculatorWindow(std::filesystem::path file) : calculator_(std::move(file)) {
    setWindowTitle("Калькулятор");
    resize(850, 530);
    setStyleSheet("QWidget { background: #0f172a; color: #ecf2fb; font: 14px 'Segoe UI'; }"
                  "QLineEdit, QComboBox, QListWidget, QPushButton { background: #222f43; padding: 6px; }"
                  "QPushButton:pressed { background: #39516a; }"
                  "QLineEdit#result { color: #46d3b2; font-size: 24px; }"
                  "QLabel#error { color: #ffaaaa; }");

    auto* layout = new QHBoxLayout(this);
    auto* calculatorPanel = new QVBoxLayout;
    auto* operationsPanel = new QVBoxLayout;
    layout->addLayout(calculatorPanel, 2);
    layout->addLayout(operationsPanel, 1);
    makeCalculator(calculatorPanel);
    makeOperations(operationsPanel);

    try {
        calculator_.load();
    } catch (const std::exception& e) {
        error_->setText(QString::fromUtf8(e.what()));
        error_->show();
    }
    refreshOperations();
    expression_->setFocus();
}

void CalculatorWindow::makeCalculator(QVBoxLayout* layout) {
    expression_ = new QLineEdit("(12 + 8) * 3");
    expression_->setObjectName("expression");
    expression_->setMaxLength(4096);
    result_ = new QLineEdit("0");
    result_->setObjectName("result");
    result_->setReadOnly(true);
    layout->addWidget(new QLabel("Выражение"));
    layout->addWidget(expression_);
    layout->addWidget(new QLabel("Результат"));
    layout->addWidget(result_);

    auto* keyboard = new QGridLayout;
    const QStringList keys{"7", "8", "9", "/", "(", "4", "5", "6", "*", ")",
                           "1", "2", "3", "-", "^", "0", ".", ",", "+", "pi"};
    for (int i = 0; i < keys.size(); ++i) {
        QString key = keys[i];
        auto* button = new QPushButton(key);
        keyboard->addWidget(button, i / 5, i % 5);
        connect(button, &QPushButton::clicked, this, [this, key] {
            expression_->insert(key);
            expression_->setFocus();
        });
    }
    auto* clear = new QPushButton("C");
    auto* backspace = new QPushButton("Удалить");
    auto* evaluate = new QPushButton("Вычислить");
    clear->setObjectName("clear");
    evaluate->setObjectName("evaluate");
    keyboard->addWidget(clear, 4, 0);
    keyboard->addWidget(backspace, 4, 1);
    keyboard->addWidget(evaluate, 4, 2, 1, 3);
    layout->addLayout(keyboard);

    history_ = new QListWidget;
    history_->setObjectName("history");
    auto* clearHistory = new QPushButton("Очистить историю");
    clearHistory->setObjectName("clearHistory");
    layout->addWidget(history_);
    layout->addWidget(clearHistory);
    error_ = new QLabel;
    error_->setObjectName("error");
    error_->setTextFormat(Qt::PlainText);
    error_->setWordWrap(true);
    error_->hide();
    layout->addWidget(error_);
    connect(clear, &QPushButton::clicked, this, [this] {
        expression_->clear();
        result_->setText("0");
        error_->hide();
        expression_->setFocus();
    });
    connect(backspace, &QPushButton::clicked, this, [this] {
        expression_->backspace();
        expression_->setFocus();
    });
    connect(evaluate, &QPushButton::clicked, this, &CalculatorWindow::calculate);
    connect(expression_, &QLineEdit::returnPressed, this, &CalculatorWindow::calculate);
    auto* escape = new QShortcut(QKeySequence(Qt::Key_Escape), expression_);
    escape->setContext(Qt::WidgetShortcut);
    connect(escape, &QShortcut::activated, expression_, &QLineEdit::clear);
    connect(clearHistory, &QPushButton::clicked, history_, &QListWidget::clear);
    connect(history_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
        expression_->setText(item->data(Qt::UserRole).toString());
        expression_->selectAll();
        expression_->setFocus();
    });
}

void CalculatorWindow::makeOperations(QVBoxLayout* layout) {
    operations_ = new QComboBox;
    operations_->setObjectName("operations");
    auto* insert = new QPushButton("Вставить");
    insert->setObjectName("insertOperation");
    name_ = new QLineEdit("square");
    name_->setObjectName("operationName");
    name_->setMaxLength(32);
    arity_ = new QComboBox;
    arity_->setObjectName("arity");
    arity_->addItem("1 аргумент", 1);
    arity_->addItem("2 аргумента", 2);
    formula_ = new QLineEdit("x^2");
    formula_->setObjectName("formula");
    formula_->setMaxLength(4096);
    auto* add = new QPushButton("Добавить операцию");
    add->setObjectName("addOperation");
    auto* remove = new QPushButton("Удалить свою операцию");
    remove->setObjectName("removeOperation");

    layout->addWidget(new QLabel("Операции"));
    layout->addWidget(operations_);
    layout->addWidget(insert);
    layout->addWidget(new QLabel("Новая операция"));
    layout->addWidget(name_);
    layout->addWidget(arity_);
    layout->addWidget(formula_);
    layout->addWidget(add);
    layout->addWidget(remove);
    layout->addStretch();
    connect(insert, &QPushButton::clicked, this, &CalculatorWindow::insertOperation);
    connect(add, &QPushButton::clicked, this, &CalculatorWindow::addFormula);
    connect(remove, &QPushButton::clicked, this, &CalculatorWindow::removeFormula);
}

void CalculatorWindow::calculate() {
    try {
        QString text = expression_->text();
        double value = calculator_.evaluate(text.toStdString());
        QString answer = QString::number(value == 0 ? 0 : value, 'g', 15);
        result_->setText(answer);
        auto* item = new QListWidgetItem(text + " = " + answer);
        item->setData(Qt::UserRole, text);
        history_->insertItem(0, item);
        if (history_->count() > 100) delete history_->takeItem(100);
        error_->hide();
    } catch (const std::exception& e) {
        error_->setText(QString::fromUtf8(e.what()));
        error_->show();
    }
}

void CalculatorWindow::addFormula() {
    try {
        calculator_.addFormula(name_->text().toStdString(), arity_->currentData().toInt(),
                               formula_->text().toStdString());
        refreshOperations(name_->text());
        error_->hide();
    } catch (const std::exception& e) {
        error_->setText(QString::fromUtf8(e.what()));
        error_->show();
    }
}

void CalculatorWindow::removeFormula() {
    try {
        calculator_.removeFormula(operations_->currentData().toString().toStdString());
        refreshOperations();
        error_->hide();
    } catch (const std::exception& e) {
        error_->setText(QString::fromUtf8(e.what()));
        error_->show();
    }
}

void CalculatorWindow::refreshOperations(const QString& selected) {
    operations_->clear();
    for (const auto& entry : calculator_.operations()) {
        QString name = QString::fromStdString(entry.first);
        const auto& operation = entry.second;
        QString label = name + (operation->arity() == 1 ? "(x)" : "(x, y)");
        if (!operation->formula().empty()) label += " · своя";
        operations_->addItem(label, name);
    }
    int index = operations_->findData(selected);
    if (index >= 0) operations_->setCurrentIndex(index);
}

void CalculatorWindow::insertOperation() {
    QString name = operations_->currentData().toString();
    const auto* operation = calculator_.findOperation(name.toStdString());
    if (!operation) return;
    QString text = name + (operation->arity() == 1 ? "(0)" : "(0, 0)");
    int start = expression_->selectionStart();
    if (start < 0) start = expression_->cursorPosition();
    int available = expression_->maxLength() - expression_->text().size()
                    + expression_->selectedText().size();
    if (text.size() > available) return;
    expression_->insert(text);
    expression_->setSelection(start + name.size() + 1, 1);
    expression_->setFocus();
}

}
