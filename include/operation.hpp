#pragma once

#include <functional>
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
    BuiltinOperation(int arity, std::function<double(const std::vector<double>&)> function);
    double execute(const Calculator&, const std::vector<double>& args, int) const override;

private:
    std::function<double(const std::vector<double>&)> function_;
};

class FormulaOperation : public Operation {
public:
    FormulaOperation(const Calculator& calculator, int arity, const std::string& text);
    double execute(const Calculator& calculator,
                   const std::vector<double>& args, int depth) const override;
};

}
