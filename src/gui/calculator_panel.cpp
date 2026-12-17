#include "gui/calculator_panel.hpp"
#include "gui/controls.hpp"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QShortcut>
#include <QVBoxLayout>

namespace gui {

CalculatorPanel::CalculatorPanel(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    expression_ = new QLineEdit(QStringLiteral("(12 + 8) * 3"));
    expression_->setObjectName("expression");
    expression_->setMaxLength(4096);
    expression_->setMinimumHeight(43);
    auto* expressionLabel = sectionTitle(QStringLiteral("ВЫРАЖЕНИЕ"));
    expressionLabel->setBuddy(expression_);
    layout->addWidget(expressionLabel);
    layout->addWidget(expression_);

    result_ = new QLineEdit("0");
    result_->setObjectName("result");
    result_->setReadOnly(true);
    result_->setMinimumHeight(47);
    auto* resultLabel = sectionTitle(QStringLiteral("РЕЗУЛЬТАТ"));
    resultLabel->setBuddy(result_);
    layout->addSpacing(5);
    layout->addWidget(resultLabel);
    layout->addWidget(result_);

    const QStringList keys{"7", "8", "9", "/", "(", "4", "5", "6", "*", ")",
                           "1", "2", "3", "-", "^", "0", ".", ",", "+", "pi"};
    auto* keypad = new QGridLayout;
    keypad->setSpacing(8);
    for (int col = 0; col < 5; ++col) keypad->setColumnStretch(col, 1);
    for (int index = 0; index < keys.size(); ++index) {
        const auto key = keys[index];
        auto* control = button(key);
        connect(control, &QPushButton::clicked, this, [this, key] { insertText(key); });
        keypad->addWidget(control, index / 5, index % 5);
    }

    auto* clear = button("C");
    clear->setObjectName("clear");
    connect(clear, &QPushButton::clicked, this, [this] {
        expression_->clear();
        result_->setText("0");
        emit statusChanged({});
        expression_->setFocus();
    });
    auto* backspace = button(QStringLiteral("Удалить"));
    connect(backspace, &QPushButton::clicked, this, [this] {
        expression_->backspace();
        expression_->setFocus();
    });
    auto* evaluate = button(QStringLiteral("Вычислить  ="), true);
    evaluate->setObjectName("evaluate");
    connect(evaluate, &QPushButton::clicked, this, &CalculatorPanel::requestCalculation);
    keypad->addWidget(clear, 4, 0);
    keypad->addWidget(backspace, 4, 1);
    keypad->addWidget(evaluate, 4, 2, 1, 3);
    layout->addLayout(keypad);

    history_ = new QListWidget;
    history_->setObjectName("history");
    history_->setMinimumHeight(90);
    history_->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    connect(history_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
        expression_->setText(item->data(Qt::UserRole).toString());
        expression_->selectAll();
        expression_->setFocus();
    });
    auto* historyHeader = new QHBoxLayout;
    historyHeader->addWidget(new QLabel(QStringLiteral("История вычислений")));
    historyHeader->addStretch();
    auto* clearHistory = button(QStringLiteral("Очистить"));
    clearHistory->setObjectName("clearHistory");
    connect(clearHistory, &QPushButton::clicked, this, [this] {
        history_->clear();
        emit statusChanged(QStringLiteral("История очищена"));
    });
    historyHeader->addWidget(clearHistory);
    layout->addLayout(historyHeader);
    layout->addWidget(history_, 1);
    setFocusProxy(expression_);
    connect(expression_, &QLineEdit::returnPressed, this, &CalculatorPanel::requestCalculation);
    auto* escape = new QShortcut(QKeySequence(Qt::Key_Escape), expression_);
    escape->setContext(Qt::WidgetShortcut);
    connect(escape, &QShortcut::activated, this, [this] {
        expression_->clear();
        emit statusChanged(QStringLiteral("Поле очищено"));
    });
}

void CalculatorPanel::requestCalculation() {
    emit calculationRequested(expression_->text());
}

void CalculatorPanel::showResult(const QString& expression, const QString& answer) {
    result_->setText(answer);
    auto* item = new QListWidgetItem(expression + " = " + answer);
    item->setData(Qt::UserRole, expression);
    history_->insertItem(0, item);
    if (history_->count() > 100) delete history_->takeItem(100);
}

void CalculatorPanel::insertText(const QString& text) {
    expression_->insert(text);
    expression_->setFocus();
}

void CalculatorPanel::insertOperation(const QString& name, int arity) {
    const auto prefix = name + '(';
    const auto placeholder = arity == 1 ? "0)" : "0, 0)";
    const auto start = expression_->hasSelectedText()
        ? expression_->selectionStart() : expression_->cursorPosition();
    const auto templateText = prefix + placeholder;
    const auto available = expression_->maxLength() - expression_->text().size()
        + expression_->selectedText().size();
    if (templateText.size() > available) return;
    insertText(templateText);
    expression_->setSelection(start + prefix.size(), 1);
}

}
