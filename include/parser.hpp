#pragma once

#include <cstddef>
#include <span>
#include <string>
#include <vector>

namespace calc {

class Calculator;

class Parser {
public:
    Parser(const Calculator& calculator, const std::string& expression,
           std::span<const double> arguments = {}, int depth = 0);

    double run();
    static std::vector<std::string> validate(const Calculator& calculator,
                                             const std::string& formula, int arity);

private:
    void skipSpaces();
    bool take(char symbol);
    bool readDigits();
    [[noreturn]] void error(const std::string& message) const;

    double sum();
    double product();
    double unary();
    double power();
    double primary();
    double number();
    double identifier();
    double call(const std::string& name);

    const Calculator& calculator_;
    const std::string text_;
    std::span<const double> arguments_;
    int depth_;
    std::size_t position_ = 0;
    int nesting_ = 0;
    bool checkOnly_ = false;
    std::vector<std::string> dependencies_;
};

}
