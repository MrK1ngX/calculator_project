#include "formula_storage.hpp"

#include <fstream>
#include <stdexcept>
#include <utility>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace calc {
namespace {

void replaceFile(const std::filesystem::path& temporary, const std::filesystem::path& path) {
    std::error_code error;
#ifdef _WIN32
    if (!MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        error = std::error_code(static_cast<int>(GetLastError()), std::system_category());
    }
#else
    std::filesystem::rename(temporary, path, error);
#endif
    if (error) {
        throw std::runtime_error("Не удалось сохранить файл операций: " + error.message());
    }
}

void loadLine(Calculator& calculator, const std::string& line) {
    const auto first = line.find('\t');
    if (first == std::string::npos || first + 2 >= line.size() || line[first + 2] != '\t') {
        throw std::runtime_error("Неверный формат файла операций");
    }
    const char arity = line[first + 1];
    if (arity != '1' && arity != '2') {
        throw std::runtime_error("Неверный формат файла операций");
    }
    calculator.addFormula(line.substr(0, first), arity - '0', line.substr(first + 3));
}

}

FormulaStorage::FormulaStorage(std::filesystem::path path) : path_(std::move(path)) {}

void FormulaStorage::save(const OperationRegistry& registry) const {
    auto temporary = path_;
    temporary += ".tmp";
    std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
    if (!output) throw std::runtime_error("Не удалось открыть файл операций для записи");

    try {
        for (const auto& name : registry.formulaNames()) {
            const auto& operation = registry.entries().at(name);
            output << name << '\t' << operation->arity() << '\t' << operation->formula() << '\n';
        }
        output.close();
        if (!output) throw std::runtime_error("Ошибка записи файла операций");
        replaceFile(temporary, path_);
    } catch (...) {
        if (output.is_open()) output.close();
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        throw;
    }
}

void FormulaStorage::load(Calculator& calculator) const {
    if (!std::filesystem::exists(path_)) return;
    std::ifstream input(path_, std::ios::binary);
    if (!input) throw std::runtime_error("Не удалось прочитать файл операций");

    Calculator candidate = calculator;
    std::string line;
    std::size_t count = 0;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        if (++count > Calculator::maxSavedFormulas) {
            throw std::runtime_error("В файле больше 256 операций");
        }
        loadLine(candidate, line);
    }
    if (input.bad()) throw std::runtime_error("Ошибка чтения файла операций");
    calculator = std::move(candidate);
}

}
