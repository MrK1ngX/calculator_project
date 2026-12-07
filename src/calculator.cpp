#include "calculator.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <numbers>
#include <sstream>
#include <stdexcept>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace calc {
namespace {
double finite(double value) {
    if (!std::isfinite(value)) throw std::runtime_error("Результат вне области действительных чисел или переполнение");
    return value;
}
bool validName(const std::string& name) {
    return !name.empty() && name.size() <= 32 && name[0] >= 'a' && name[0] <= 'z' &&
        std::all_of(name.begin(), name.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'; });
}
}

Operation::Operation(int arity, std::string description, std::string formula)
    : arity_(arity), description_(std::move(description)), formula_(std::move(formula)) {}

class BuiltinOperation final : public Operation {
public:
    using Action = std::function<double(const std::vector<double>&)>;

    BuiltinOperation(int arity, std::string description, Action action)
        : Operation(arity, std::move(description)), action_(std::move(action)) {}

private:
    double execute(const Calculator&, const std::vector<double>& args, int) const override {
        return action_(args);
    }

    const Action action_;
};

class FormulaOperation final : public Operation {
public:
    FormulaOperation(int arity, std::string formula)
        : Operation(arity, "Пользовательская формула", std::move(formula)) {}

private:
    double execute(const Calculator& calculator, const std::vector<double>& args, int depth) const override {
        std::map<std::string, double> variables{{"x", args[0]}};
        if (arity() == 2) variables["y"] = args[1];
        return calculator.parse(formula(), variables, depth + 1, false);
    }
};

class Parser {
    const Calculator& calculator;
    const std::string& text;
    const std::map<std::string, double>& variables;
    size_t pos = 0;
    int depth;
    int nesting = 0;
    bool checkOnly;
    struct Guard {
        int& nesting;
        explicit Guard(int& n) : nesting(n) {
            if (++nesting > 128) throw std::runtime_error("Слишком глубокая вложенность выражения");
        }
        ~Guard() { --nesting; }
    };
    void space() { while (pos < text.size() && std::isspace(static_cast<unsigned char>(text[pos]))) ++pos; }
    bool take(char c) { space(); if (pos < text.size() && text[pos] == c) { ++pos; return true; } return false; }
    [[noreturn]] void error(const std::string& message) const {
        throw std::runtime_error(message + " (позиция " + std::to_string(pos + 1) + ")");
    }
    double sum() {
        double value = product();
        for (;;) {
            if (take('+')) { auto b = product(); value = checkOnly ? 0 : finite(value + b); }
            else if (take('-')) { auto b = product(); value = checkOnly ? 0 : finite(value - b); }
            else return value;
        }
    }
    double product() {
        double value = unary();
        for (;;) {
            if (take('*')) { auto b = unary(); value = checkOnly ? 0 : finite(value * b); }
            else if (take('/')) {
                double b = unary();
                if (!checkOnly && b == 0) error("Деление на ноль");
                value = checkOnly ? 0 : finite(value / b);
            } else if (take('%')) {
                double b = unary();
                if (!checkOnly && b == 0) error("Остаток от деления на ноль");
                value = checkOnly ? 0 : finite(std::fmod(value, b));
            } else return value;
        }
    }
    double unary() {
        Guard guard(nesting);
        if (take('+')) return unary();
        if (take('-')) return -unary();
        return power();
    }
    double power() {
        double value = primary();
        if (take('^')) { double b = unary(); value = checkOnly ? 0 : finite(std::pow(value, b)); }
        return value;
    }
    double primary() {
        space();
        if (take('(')) {
            double value = sum();
            if (!take(')')) error("Ожидалась закрывающая скобка");
            return value;
        }
        if (pos >= text.size()) error("Ожидалось число или функция");
        if (std::isdigit(static_cast<unsigned char>(text[pos])) || text[pos] == '.') {
            size_t start = pos;
            bool digits = false;
            while (pos < text.size() && std::isdigit(static_cast<unsigned char>(text[pos]))) { ++pos; digits = true; }
            if (pos < text.size() && text[pos] == '.') {
                ++pos;
                while (pos < text.size() && std::isdigit(static_cast<unsigned char>(text[pos]))) { ++pos; digits = true; }
            }
            if (!digits) error("Некорректное число");
            if (pos < text.size() && (text[pos] == 'e' || text[pos] == 'E')) {
                ++pos;
                if (pos < text.size() && (text[pos] == '+' || text[pos] == '-')) ++pos;
                size_t exponentStart = pos;
                while (pos < text.size() && std::isdigit(static_cast<unsigned char>(text[pos]))) ++pos;
                if (exponentStart == pos) error("Некорректный порядок числа");
            }
            std::istringstream input(text.substr(start, pos - start));
            input.imbue(std::locale::classic());
            double result = 0;
            if (!(input >> result)) error("Число слишком велико или некорректно");
            return finite(result);
        }
        size_t start = pos;
        while (pos < text.size() && (std::isalnum(static_cast<unsigned char>(text[pos])) || text[pos] == '_')) ++pos;
        if (start == pos) error("Недопустимый символ");
        std::string name = text.substr(start, pos - start);
        if (!take('(')) {
            auto variable = variables.find(name);
            if (variable != variables.end()) return variable->second;
            if (name == "pi") return std::numbers::pi;
            if (name == "e") return std::numbers::e;
            error("Неизвестная переменная " + name);
        }
        auto op = calculator.operations_.find(name);
        if (op == calculator.operations_.end()) error("Неизвестная операция " + name);
        std::vector<double> args;
        if (!take(')')) {
            do {
                args.push_back(sum());
                if (args.size() > 2) error("Слишком много аргументов");
            } while (take(','));
            if (!take(')')) error("Ожидалась запятая или закрывающая скобка");
        }
        if (static_cast<int>(args.size()) != op->second->arity()) error("Неверное число аргументов у " + name);
        if (checkOnly) return 0;
        return finite(op->second->execute(calculator, args, depth));
    }
public:
    Parser(const Calculator& c, const std::string& s, const std::map<std::string, double>& v, int d, bool check)
        : calculator(c), text(s), variables(v), depth(d), checkOnly(check) {}
    double run() {
        if (text.size() > 4096) error("Выражение длиннее 4096 символов");
        if (depth > 32) error("Слишком глубокая цепочка пользовательских операций");
        double result = sum(); space();
        if (pos != text.size()) error("Лишние символы в выражении");
        return result;
    }
};

Calculator::Calculator() {
    auto unary = [this](std::string name, std::string description, auto fn) {
        operations_.emplace(std::move(name), std::make_shared<BuiltinOperation>(1, std::move(description),
            [fn](const std::vector<double>& a) { return fn(a[0]); }));
    };
    auto binary = [this](std::string name, std::string description, auto fn) {
        operations_.emplace(std::move(name), std::make_shared<BuiltinOperation>(2, std::move(description),
            [fn](const std::vector<double>& a) { return fn(a[0], a[1]); }));
    };
    unary("sqrt", "Квадратный корень", [](double x) { return std::sqrt(x); });
    unary("abs", "Модуль числа", [](double x) { return std::abs(x); });
    unary("sin", "Синус в радианах", [](double x) { return std::sin(x); });
    unary("cos", "Косинус в радианах", [](double x) { return std::cos(x); });
    unary("ln", "Натуральный логарифм", [](double x) { return std::log(x); });
    unary("log", "Десятичный логарифм", [](double x) { return std::log10(x); });
    unary("exp", "Экспонента", [](double x) { return std::exp(x); });
    unary("floor", "Округление вниз", [](double x) { return std::floor(x); });
    unary("ceil", "Округление вверх", [](double x) { return std::ceil(x); });
    binary("pow", "Возведение в степень", [](double x, double y) { return std::pow(x, y); });
    binary("min", "Минимум двух чисел", [](double x, double y) { return std::min(x, y); });
    binary("max", "Максимум двух чисел", [](double x, double y) { return std::max(x, y); });
}
double Calculator::parse(const std::string& s, const std::map<std::string, double>& v, int d, bool check) const {
    return Parser(*this, s, v, d, check).run();
}
double Calculator::evaluate(const std::string& expression) const { return parse(expression, {}, 0, false); }
void Calculator::addFormula(const std::string& name, int arity, const std::string& formula) {
    if (!validName(name) || name == "x" || name == "y" || name == "pi" || name == "e")
        throw std::runtime_error("Имя: до 32 латинских букв, цифр и _, первая буква строчная; x, y, pi, e зарезервированы");
    if (operations_.contains(name)) throw std::runtime_error("Операция с таким именем уже существует");
    if (arity != 1 && arity != 2) throw std::runtime_error("Операция должна иметь один или два аргумента");
    if (formula.empty() || formula.find_first_of("\t\r\n") != std::string::npos)
        throw std::runtime_error("Формула должна быть непустой строкой без табуляции");
    std::map<std::string, double> vars{{"x", 1}};
    if (arity == 2) vars["y"] = 1;
    parse(formula, vars, 0, true);
    operations_.emplace(name, std::make_shared<FormulaOperation>(arity, formula));
    customOrder_.push_back(name);
}
void Calculator::removeFormula(const std::string& name) {
    auto op = operations_.find(name);
    if (op == operations_.end() || op->second->formula().empty()) throw std::runtime_error("Выберите пользовательскую операцию");
    auto backup = op->second;
    operations_.erase(op);
    try {
        for (const auto& other : customOrder_) {
            if (other == name) continue;
            const auto& item = operations_.at(other);
            std::map<std::string, double> vars{{"x", 1}};
            if (item->arity() == 2) vars["y"] = 1;
            parse(item->formula(), vars, 0, true);
        }
    } catch (...) {
        operations_.emplace(name, backup);
        throw std::runtime_error("Операция используется другой пользовательской формулой");
    }
    std::erase(customOrder_, name);
}
void Calculator::save(const std::filesystem::path& path) const {
    auto temp = path; temp += ".tmp";
    {
        std::ofstream output(temp, std::ios::binary | std::ios::trunc);
        if (!output) throw std::runtime_error("Не удалось открыть файл операций для записи");
        for (const auto& name : customOrder_) {
            const auto& item = operations_.at(name);
            output << name << '\t' << item->arity() << '\t' << item->formula() << '\n';
        }
        output.flush();
        if (!output) throw std::runtime_error("Ошибка записи файла операций");
    }
    std::error_code ec;
#ifdef _WIN32
    if (!MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        ec = std::error_code(static_cast<int>(GetLastError()), std::system_category());
#else
    std::filesystem::rename(temp, path, ec);
#endif
    if (ec) throw std::runtime_error("Не удалось сохранить файл операций: " + ec.message());
    std::filesystem::remove(temp, ec);
}
void Calculator::load(const std::filesystem::path& path) {
    if (!std::filesystem::exists(path)) return;
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Не удалось прочитать файл операций");
    Calculator candidate = *this;
    std::string line;
    size_t count = 0;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        if (++count > 256) throw std::runtime_error("В файле больше 256 операций");
        auto a = line.find('\t');
        auto b = a == std::string::npos ? a : line.find('\t', a + 1);
        if (a == std::string::npos || b == std::string::npos || (line.substr(a+1, b-a-1) != "1" && line.substr(a+1, b-a-1) != "2"))
            throw std::runtime_error("Неверный формат файла операций");
        candidate.addFormula(line.substr(0, a), line[a+1] - '0', line.substr(b+1));
    }
    if (input.bad()) throw std::runtime_error("Ошибка чтения файла операций");
    *this = std::move(candidate);
}
std::string Calculator::format(double value) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::setprecision(15) << (value == 0 ? 0 : value);
    return out.str();
}
}
