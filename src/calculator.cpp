#include "calculator.hpp"
#include "parser.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <stdexcept>
#include <utility>
#include <windows.h>

namespace calc {

BuiltinOperation::BuiltinOperation(int arity, std::function<double(const std::vector<double>&)> function)
    : Operation(arity), function_(std::move(function)) {}

double BuiltinOperation::execute(const Calculator&, const std::vector<double>& args, int) const {
    return function_(args);
}

FormulaOperation::FormulaOperation(const Calculator& calculator, int arity, const std::string& text)
    : Operation(arity) {
    if (text.empty() || text.find_first_of("\t\r\n") != std::string::npos) {
        throw std::runtime_error("Введите формулу в одной строке");
    }
    formula = text;
    dependencies = Parser::validate(calculator, formula, arity);
}

double FormulaOperation::execute(const Calculator& calculator,
                                 const std::vector<double>& args, int depth) const {
    return Parser(calculator, formula, args, depth + 1).run();
}

Calculator::Calculator(std::filesystem::path file) : file_(std::move(file)) {
    auto addOne = [this](const std::string& name, double (*function)(double)) {
        operations_[name] = std::make_shared<BuiltinOperation>(1,
            [function](const std::vector<double>& args) { return function(args[0]); });
    };
    auto addTwo = [this](const std::string& name, double (*function)(double, double)) {
        operations_[name] = std::make_shared<BuiltinOperation>(2,
            [function](const std::vector<double>& args) { return function(args[0], args[1]); });
    };

    addOne("sqrt", std::sqrt);
    addOne("abs", std::abs);
    addOne("sin", std::sin);
    addOne("cos", std::cos);
    addOne("ln", std::log);
    addOne("log", std::log10);
    addOne("exp", std::exp);
    addOne("floor", std::floor);
    addOne("ceil", std::ceil);
    addTwo("pow", std::pow);
    addTwo("min", [](double a, double b) { return std::min(a, b); });
    addTwo("max", [](double a, double b) { return std::max(a, b); });
}

double Calculator::evaluate(const std::string& text) const {
    return Parser(*this, text).run();
}

const Operation* Calculator::findOperation(const std::string& name) const {
    auto found = operations_.find(name);
    if (found == operations_.end()) return nullptr;
    return found->second.get();
}

void Calculator::registerFormula(const std::string& name, int arity, const std::string& text) {
    const std::string letters = "abcdefghijklmnopqrstuvwxyz";
    if (name.empty() || name.size() > 32 || letters.find(name[0]) == std::string::npos ||
        name.find_first_not_of(letters + "0123456789_") != std::string::npos) {
        throw std::runtime_error("Имя должно начинаться со строчной латинской буквы");
    }
    if (name == "x" || name == "y" || name == "pi" || name == "e" || findOperation(name)) {
        throw std::runtime_error("Имя уже занято");
    }
    if (formulaNames_.size() >= 256) throw std::runtime_error("Допускается до 256 формул");

    operations_[name] = std::make_shared<FormulaOperation>(*this, arity, text);
    formulaNames_.push_back(name);
}

void Calculator::addFormula(const std::string& name, int arity, const std::string& text) {
    Calculator copy = *this;
    copy.registerFormula(name, arity, text);
    copy.save();
    *this = std::move(copy);
}

void Calculator::removeFormula(const std::string& name) {
    const Operation* operation = findOperation(name);
    if (!operation || operation->formula.empty()) {
        throw std::runtime_error("Выберите пользовательскую операцию");
    }
    for (const std::string& other : formulaNames_) {
        const auto& names = operations_.at(other)->dependencies;
        if (std::find(names.begin(), names.end(), name) != names.end()) {
            throw std::runtime_error("Операция используется другой пользовательской формулой");
        }
    }

    Calculator copy = *this;
    copy.operations_.erase(name);
    std::erase(copy.formulaNames_, name);
    copy.save();
    *this = std::move(copy);
}

void Calculator::save() const {
    if (file_.empty()) throw std::runtime_error("Папка пользователя не найдена");
    if (file_.has_parent_path()) std::filesystem::create_directories(file_.parent_path());

    auto temporary = file_;
    temporary += ".tmp";
    std::ofstream output(temporary, std::ios::binary);
    if (!output) throw std::runtime_error("Не удалось открыть файл для записи");
    for (const std::string& name : formulaNames_) {
        const auto& operation = operations_.at(name);
        output << name << '\t' << operation->arity << '\t' << operation->formula << '\n';
    }
    output.close();
    if (output && MoveFileExW(temporary.c_str(), file_.c_str(),
                             MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return;

    std::error_code ignored;
    std::filesystem::remove(temporary, ignored);
    throw std::runtime_error("Не удалось сохранить формулы");
}

void Calculator::load() {
    if (file_.empty()) throw std::runtime_error("Папка пользователя не найдена");
    if (!std::filesystem::exists(file_)) return;

    std::ifstream input(file_);
    if (!input) throw std::runtime_error("Не удалось открыть файл формул");
    Calculator copy(file_);
    std::string line;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        auto tab = line.find('\t');
        if (tab == std::string::npos || tab + 2 >= line.size() || line[tab + 2] != '\t' ||
            (line[tab + 1] != '1' && line[tab + 1] != '2')) {
            throw std::runtime_error("Неверный формат файла формул");
        }
        copy.registerFormula(line.substr(0, tab), line[tab + 1] - '0', line.substr(tab + 3));
    }
    if (input.bad()) throw std::runtime_error("Ошибка чтения файла формул");
    *this = std::move(copy);
}

}
