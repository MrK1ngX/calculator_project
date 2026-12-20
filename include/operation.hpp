#pragma once

#include <string>
#include <vector>

namespace calc {

class Calculator;

class Operation {
public:
    explicit Operation(int arity) : arity(arity) {}
    virtual ~Operation() = default;
    virtual double execute(const Calculator& calculator,
                           const std::vector<double>& args, int depth) const = 0;

    const int arity;
    std::string formula;
    std::vector<std::string> dependencies;
};

class BuiltinOperation : public Operation {
public:
    using OneArgument = double (*)(double);
    using TwoArguments = double (*)(double, double);

    explicit BuiltinOperation(OneArgument function);
    explicit BuiltinOperation(TwoArguments function);
    double execute(const Calculator&, const std::vector<double>& args, int) const override;

private:
    OneArgument one_ = nullptr;
    TwoArguments two_ = nullptr;
};

class FormulaOperation : public Operation {
public:
    FormulaOperation(const Calculator& calculator, int arity, const std::string& text);
    double execute(const Calculator& calculator,
                   const std::vector<double>& args, int depth) const override;
};

}
