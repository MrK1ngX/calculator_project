#pragma once

#include <string>
#include <string_view>
#include <vector>

class Calculator;

class Operation {
public:
    virtual ~Operation() = default;
    int arity() const { return arity_; }
    virtual std::string_view formula() const { return {}; }
    virtual bool dependsOn(const std::string&) const { return false; }
    double run(const Calculator& calculator, const std::vector<double>& args, int depth) const;

protected:
    explicit Operation(int arity) : arity_(arity) {}

private:
    virtual double execute(const Calculator& calculator,
                           const std::vector<double>& args, int depth) const = 0;
    const int arity_;
};

class BuiltinOperation final : public Operation {
public:
    using OneArgument = double (*)(double);
    using TwoArguments = double (*)(double, double);

    explicit BuiltinOperation(OneArgument function);
    explicit BuiltinOperation(TwoArguments function);
private:
    double execute(const Calculator&, const std::vector<double>& args, int) const override;
    OneArgument one_ = nullptr;
    TwoArguments two_ = nullptr;
};

class FormulaOperation final : public Operation {
public:
    FormulaOperation(const Calculator& calculator, int arity, const std::string& text);
    std::string_view formula() const override { return formula_; }
    bool dependsOn(const std::string& name) const override;
private:
    double execute(const Calculator& calculator,
                   const std::vector<double>& args, int depth) const override;
    std::string formula_;
    std::vector<std::string> dependencies_;
};
