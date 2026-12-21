#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace calc {

class Calculator;

class Operation {
public:
    virtual ~Operation() = default;
    int arity() const { return arity_; }
    virtual std::string_view formula() const { return {}; }
    virtual bool dependsOn(const std::string&) const { return false; }
    virtual double execute(const Calculator& calculator,
                           const std::vector<double>& args, int depth) const = 0;

protected:
    explicit Operation(int arity) : arity_(arity) {}

private:
    const int arity_;
};

class BuiltinOperation final : public Operation {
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

class FormulaOperation final : public Operation {
public:
    FormulaOperation(const Calculator& calculator, int arity, const std::string& text);
    std::string_view formula() const override { return formula_; }
    bool dependsOn(const std::string& name) const override;
    double execute(const Calculator& calculator,
                   const std::vector<double>& args, int depth) const override;

private:
    std::string formula_;
    std::vector<std::string> dependencies_;
};

}
