#pragma once

#include "calculator.hpp"

#include <filesystem>
#include <string>

namespace calc {

class CalculatorSession {
public:
    explicit CalculatorSession(std::filesystem::path path);

    void load();
    void addFormula(const std::string& name, int arity, const std::string& formula);
    void removeFormula(const std::string& name);
    const Calculator& calculator() const { return calculator_; }

private:
    void commit(Calculator candidate);

    Calculator calculator_;
    std::filesystem::path path_;
};

}
