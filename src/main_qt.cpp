#include "calculator.hpp"

#include <QApplication>
#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QShortcut>
#include <QStandardPaths>
#include <QVBoxLayout>
#include <QVariant>
#include <QWidget>

#include <filesystem>
#include <stdexcept>

namespace {

constexpr auto calculatorStyle = R"(
    QWidget#calculator { background: #0f172a; }
    QWidget { color: #ecf2fb; font: 14px "Segoe UI"; }
    QFrame#operationsPanel { background: #182336; border-radius: 12px; }
    QLabel#title { font-size: 30px; font-weight: 600; }
    QLabel#sectionTitle { color: #9aadc4; font-weight: 600; }
    QLabel#error { color: #ffaaaa; }
    QLineEdit, QComboBox, QListWidget {
        background: #222f43; border: 1px solid #394b63;
        border-radius: 6px; padding: 6px 9px;
        selection-background-color: #426183; selection-color: #ffffff;
    }
    QLineEdit#result {
        color: #46d3b2; font-size: 29px; font-weight: 600;
        background: transparent; padding-left: 0; border: 1px solid transparent;
    }
    QLineEdit:focus, QComboBox:focus, QListWidget:focus { border-color: #46d3b2; }
    QLineEdit#result:focus { border-color: #394b63; }
    QComboBox QAbstractItemView {
        background: #222f43; color: #ecf2fb;
        selection-background-color: #426183; selection-color: #ffffff;
    }
    QPushButton {
        background: #222f43; border: 1px solid transparent;
        border-radius: 6px; padding: 6px 9px;
    }
    QPushButton:hover { background: #30425a; }
    QPushButton:pressed { background: #3a526e; }
    QPushButton:focus { border-color: #9aadc4; }
    QPushButton[primary="true"] { background: #46d3b2; color: #0f172a; font-weight: 600; }
    QPushButton[primary="true"]:hover { background: #6de0c6; }
    QPushButton[primary="true"]:pressed { background: #2fad92; }
    QPushButton[primary="true"]:focus { border-color: #ecf2fb; }
    QPushButton:disabled { color: #9aadc4; background: #222f43; }
)";

std::filesystem::path userStoragePath() {
    const auto location = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    if (location.isEmpty()) return {};
#ifdef _WIN32
    const std::filesystem::path base(location.toStdWString());
#else
    const std::filesystem::path base = std::filesystem::u8path(location.toUtf8().toStdString());
#endif
    return base / "ExtensibleCalculator" / "operations.tsv";
}

QLabel* sectionTitle(const QString& text) {
    auto* label = new QLabel(text);
    label->setObjectName("sectionTitle");
    return label;
}

QPushButton* button(const QString& text, bool primary = false) {
    auto* control = new QPushButton(text);
    control->setProperty("primary", primary);
    control->setMinimumHeight(38);
    return control;
}

class CalculatorWindow final : public QWidget {
public:
    explicit CalculatorWindow(std::filesystem::path storage);

private:
    void addCalculatorControls(QVBoxLayout& layout);
    void addOperationControls(QFrame& panel);
    void refreshOperations(const QString& selected = {});
    void insertText(const QString& text);
    void insertOperation();
    void calculate();
    void addFormula();
    void removeFormula();
    void saveFormulas() const;

    calc::Calculator engine_;
    std::filesystem::path storage_;
    QLineEdit* expression_ = nullptr;
    QLineEdit* result_ = nullptr;
    QComboBox* operations_ = nullptr;
    QListWidget* history_ = nullptr;
    QLineEdit* name_ = nullptr;
    QComboBox* arity_ = nullptr;
    QLineEdit* formula_ = nullptr;
    QLabel* status_ = nullptr;
    QLabel* error_ = nullptr;
};

CalculatorWindow::CalculatorWindow(std::filesystem::path storage) : storage_(std::move(storage)) {
    setObjectName("calculator");
    setWindowTitle(QStringLiteral("Калькулятор — расширяемые операции"));
    setStyleSheet(QLatin1String(calculatorStyle));
    resize(960, 660);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(26, 19, 26, 16);
    root->setSpacing(13);

    auto* title = new QLabel(QStringLiteral("Калькулятор"));
    title->setObjectName("title");
    root->addWidget(title);

    auto* columns = new QHBoxLayout;
    columns->setSpacing(24);
    auto* calculatorLayout = new QVBoxLayout;
    calculatorLayout->setSpacing(8);
    addCalculatorControls(*calculatorLayout);
    columns->addLayout(calculatorLayout, 1);
    auto* panel = new QFrame;
    panel->setObjectName("operationsPanel");
    panel->setMinimumWidth(310);
    panel->setMaximumWidth(360);
    addOperationControls(*panel);
    columns->addWidget(panel, 0, Qt::AlignTop);
    root->addLayout(columns, 1);

    status_ = new QLabel;
    error_ = new QLabel;
    error_->setObjectName("error");
    for (auto* message : {status_, error_}) {
        message->setTextFormat(Qt::PlainText);
        message->setWordWrap(true);
        message->hide();
        root->addWidget(message);
    }
    connect(expression_, &QLineEdit::returnPressed, this, &CalculatorWindow::calculate);
    auto* escape = new QShortcut(QKeySequence(Qt::Key_Escape), expression_);
    escape->setContext(Qt::WidgetShortcut);
    connect(escape, &QShortcut::activated, this, [this] {
        expression_->clear();
        error_->hide();
        status_->setText(QStringLiteral("Поле очищено"));
        status_->show();
    });

    try {
        if (storage_.empty()) throw std::runtime_error("Не найден каталог данных пользователя");
        engine_.load(storage_);
    } catch (const std::exception& exception) {
        error_->setText(QStringLiteral("Файл операций не загружен: ") + QString::fromUtf8(exception.what()));
        error_->show();
    }
    refreshOperations();
    expression_->setFocus();
}

void CalculatorWindow::addCalculatorControls(QVBoxLayout& layout) {
    expression_ = new QLineEdit(QStringLiteral("(12 + 8) * 3"));
    expression_->setObjectName("expression");
    expression_->setMaxLength(4096);
    expression_->setMinimumHeight(43);
    auto* expressionLabel = sectionTitle(QStringLiteral("ВЫРАЖЕНИЕ"));
    expressionLabel->setBuddy(expression_);
    layout.addWidget(expressionLabel);
    layout.addWidget(expression_);

    result_ = new QLineEdit("0");
    result_->setObjectName("result");
    result_->setReadOnly(true);
    result_->setMinimumHeight(47);
    auto* resultLabel = sectionTitle(QStringLiteral("РЕЗУЛЬТАТ"));
    resultLabel->setBuddy(result_);
    layout.addSpacing(5);
    layout.addWidget(resultLabel);
    layout.addWidget(result_);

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
        status_->hide();
        error_->hide();
        expression_->setFocus();
    });
    auto* backspace = button(QStringLiteral("Удалить"));
    connect(backspace, &QPushButton::clicked, this, [this] {
        expression_->backspace();
        expression_->setFocus();
    });
    auto* evaluate = button(QStringLiteral("Вычислить  ="), true);
    evaluate->setObjectName("evaluate");
    connect(evaluate, &QPushButton::clicked, this, &CalculatorWindow::calculate);
    keypad->addWidget(clear, 4, 0);
    keypad->addWidget(backspace, 4, 1);
    keypad->addWidget(evaluate, 4, 2, 1, 3);
    layout.addLayout(keypad);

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
        error_->hide();
        status_->setText(QStringLiteral("История очищена"));
        status_->show();
    });
    historyHeader->addWidget(clearHistory);
    layout.addLayout(historyHeader);
    layout.addWidget(history_, 1);
}

void CalculatorWindow::addOperationControls(QFrame& panel) {
    auto* layout = new QVBoxLayout(&panel);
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
    connect(insert, &QPushButton::clicked, this, &CalculatorWindow::insertOperation);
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
    connect(add, &QPushButton::clicked, this, &CalculatorWindow::addFormula);
    layout->addWidget(add);
    auto* remove = button(QStringLiteral("Удалить выбранную свою операцию"));
    remove->setObjectName("removeOperation");
    connect(remove, &QPushButton::clicked, this, &CalculatorWindow::removeFormula);
    layout->addWidget(remove);
}

void CalculatorWindow::refreshOperations(const QString& selected) {
    operations_->clear();
    for (const auto& [name, operation] : engine_.operations()) {
        const auto key = QString::fromStdString(name);
        auto label = key + (operation->arity() == 1 ? "(x)" : "(x, y)");
        if (!operation->formula().empty()) label += QStringLiteral("  · своя");
        operations_->addItem(label, key);
        operations_->setItemData(operations_->count() - 1, label, Qt::ToolTipRole);
    }
    if (const int index = operations_->findData(selected); index >= 0) {
        operations_->setCurrentIndex(index);
    }
}

void CalculatorWindow::insertText(const QString& text) {
    expression_->insert(text);
    expression_->setFocus();
}

void CalculatorWindow::insertOperation() {
    const auto name = operations_->currentData().toString();
    const auto operation = engine_.operations().find(name.toStdString());
    if (operation == engine_.operations().end()) return;

    const auto prefix = name + '(';
    const auto placeholder = operation->second->arity() == 1 ? "0)" : "0, 0)";
    const auto start = expression_->hasSelectedText()
        ? expression_->selectionStart() : expression_->cursorPosition();
    const auto templateText = prefix + placeholder;
    const auto available = expression_->maxLength() - expression_->text().size()
        + expression_->selectedText().size();
    if (templateText.size() > available) return;
    insertText(templateText);
    expression_->setSelection(start + prefix.size(), 1);
}

void CalculatorWindow::calculate() {
    status_->hide();
    try {
        const auto input = expression_->text();
        const auto value = engine_.evaluate(input.toStdString());
        const auto answer = QString::fromStdString(calc::Calculator::format(value));
        result_->setText(answer);

        auto* item = new QListWidgetItem(input + " = " + answer);
        item->setData(Qt::UserRole, input);
        history_->insertItem(0, item);
        if (history_->count() > 100) delete history_->takeItem(100);
        error_->hide();
    } catch (const std::exception& exception) {
        error_->setText(QString::fromUtf8(exception.what()));
        error_->show();
    }
}

void CalculatorWindow::saveFormulas() const {
    if (storage_.empty()) throw std::runtime_error("Не найден каталог данных пользователя");
    std::filesystem::create_directories(storage_.parent_path());
    engine_.save(storage_);
}

void CalculatorWindow::addFormula() {
    const auto name = name_->text();
    auto backup = engine_;
    try {
        engine_.addFormula(name.toStdString(), arity_->currentData().toInt(), formula_->text().toStdString());
        if (engine_.operations().size() > 268) {
            throw std::runtime_error("Допускается не более 256 пользовательских операций");
        }
        saveFormulas();
    } catch (const std::exception& exception) {
        engine_ = std::move(backup);
        status_->hide();
        error_->setText(QString::fromUtf8(exception.what()));
        error_->show();
        return;
    }
    refreshOperations(name);
    error_->hide();
    status_->setText(QStringLiteral("Операция добавлена и сохранена. Используйте её имя в выражении."));
    status_->show();
}

void CalculatorWindow::removeFormula() {
    auto backup = engine_;
    try {
        engine_.removeFormula(operations_->currentData().toString().toStdString());
        saveFormulas();
    } catch (const std::exception& exception) {
        engine_ = std::move(backup);
        status_->hide();
        error_->setText(QString::fromUtf8(exception.what()));
        error_->show();
        return;
    }
    refreshOperations();
    error_->hide();
    status_->setText(QStringLiteral("Операция удалена."));
    status_->show();
}

}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setStyle("Fusion");
    CalculatorWindow window(userStoragePath());
    window.show();
    return app.exec();
}
