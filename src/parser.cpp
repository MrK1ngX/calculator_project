#include "parser.hpp"
#include "calculator.hpp"

#include <cctype>
#include <cmath>
#include <locale>
#include <numbers>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

namespace calc {
namespace {

double finite(double value) {
    if (!std::isfinite(value)) {
        throw std::runtime_error("Результат вне области действительных чисел или переполнение");
    }
    return value;
}

}

Parser::Parser(const Calculator& calculator, const std::string& expression,
               std::span<const double> arguments, int depth)
    : calculator_(calculator), text_(expression), arguments_(arguments), depth_(depth) {}

std::vector<std::string> Parser::validate(const Calculator& calculator,
                                          const std::string& formula, int arity) {
    if (arity != 1 && arity != 2) throw std::invalid_argument("Неверное число аргументов");
    const std::vector<double> placeholders(arity);
    Parser parser(calculator, formula, placeholders);
    parser.checkOnly_ = true;
    parser.run();
    return std::move(parser.dependencies_);
}

double Parser::run() {
    if (text_.size() > 4096) error("Выражение длиннее 4096 символов");
    if (depth_ > 32) error("Слишком глубокая цепочка пользовательских операций");

    const double result = sum();
    skipSpaces();
    if (position_ != text_.size()) error("Лишние символы в выражении");
    return result;
}

void Parser::skipSpaces() {
    while (position_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[position_]))) {
        ++position_;
    }
}

bool Parser::take(char symbol) {
    skipSpaces();
    if (position_ == text_.size() || text_[position_] != symbol) return false;
    ++position_;
    return true;
}

bool Parser::readDigits() {
    const auto start = position_;
    while (position_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[position_]))) {
        ++position_;
    }
    return position_ != start;
}

void Parser::error(const std::string& message) const {
    throw std::runtime_error(message + " (позиция " + std::to_string(position_ + 1) + ")");
}

double Parser::sum() {
    double value = product();
    while (true) {
        if (take('+')) {
            const double right = product();
            if (!checkOnly_) value = finite(value + right);
        } else if (take('-')) {
            const double right = product();
            if (!checkOnly_) value = finite(value - right);
        } else {
            return value;
        }
    }
}

double Parser::product() {
    double value = unary();
    while (true) {
        if (take('*')) {
            const double right = unary();
            if (!checkOnly_) value = finite(value * right);
        } else if (take('/')) {
            const double right = unary();
            if (checkOnly_) continue;
            if (right == 0) error("Деление на ноль");
            value = finite(value / right);
        } else if (take('%')) {
            const double right = unary();
            if (checkOnly_) continue;
            if (right == 0) error("Остаток от деления на ноль");
            value = finite(std::fmod(value, right));
        } else {
            return value;
        }
    }
}

double Parser::unary() {
    if (++nesting_ > 128) {
        throw std::runtime_error("Слишком глубокая вложенность выражения");
    }
    double value;
    if (take('+')) {
        value = unary();
    } else if (take('-')) {
        value = -unary();
    } else {
        value = power();
    }
    --nesting_;
    return value;
}

double Parser::power() {
    const double base = primary();
    if (!take('^')) return base;
    const double exponent = unary();
    return checkOnly_ ? 0 : finite(std::pow(base, exponent));
}

double Parser::primary() {
    if (take('(')) {
        const double value = sum();
        if (!take(')')) error("Ожидалась закрывающая скобка");
        return value;
    }
    if (position_ == text_.size()) error("Ожидалось число или функция");
    const auto current = static_cast<unsigned char>(text_[position_]);
    if (std::isdigit(current) || current == '.') return number();
    return identifier();
}

double Parser::number() {
    const auto start = position_;
    bool hasDigits = readDigits();
    if (position_ < text_.size() && text_[position_] == '.') {
        ++position_;
        hasDigits = readDigits() || hasDigits;
    }
    if (!hasDigits) error("Некорректное число");

    if (position_ < text_.size() && (text_[position_] == 'e' || text_[position_] == 'E')) {
        ++position_;
        if (position_ < text_.size() && (text_[position_] == '+' || text_[position_] == '-')) {
            ++position_;
        }
        if (!readDigits()) error("Некорректный порядок числа");
    }

    std::istringstream input(text_.substr(start, position_ - start));
    input.imbue(std::locale::classic());
    double result;
    if (!(input >> result)) error("Число слишком велико или некорректно");
    return finite(result);
}

double Parser::identifier() {
    const auto start = position_;
    while (position_ < text_.size()) {
        const auto current = static_cast<unsigned char>(text_[position_]);
        if (!std::isalnum(current) && current != '_') break;
        ++position_;
    }
    if (start == position_) error("Недопустимый символ");

    const auto name = text_.substr(start, position_ - start);
    if (take('(')) return call(name);
    if (name == "x" && !arguments_.empty()) return arguments_[0];
    if (name == "y" && arguments_.size() == 2) return arguments_[1];
    if (name == "pi") return std::numbers::pi;
    if (name == "e") return std::numbers::e;
    error("Неизвестная переменная " + name);
}

double Parser::call(const std::string& name) {
    const auto* operation = calculator_.findOperation(name);
    if (!operation) error("Неизвестная операция " + name);

    std::vector<double> args;
    if (!take(')')) {
        do {
            args.push_back(sum());
            if (args.size() > 2) error("Слишком много аргументов");
        } while (take(','));
        if (!take(')')) error("Ожидалась запятая или закрывающая скобка");
    }
    if (static_cast<int>(args.size()) != operation->arity()) {
        error("Неверное число аргументов у " + name);
    }
    if (checkOnly_) {
        if (operation->isFormula()) dependencies_.push_back(name);
        return 0;
    }
    return finite(operation->invoke(calculator_, args, depth_));
}

}
