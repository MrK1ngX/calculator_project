#pragma once

#include <string>
#include <vector>

namespace calc {

class Calculator;

class Operation {
public:
    virtual ~Operation() = default;
    int arity() const { return arity_; }
    const std::string& description() const { return description_; }
    const std::string& formula() const { return formula_; }
    bool isFormula() const { return !formula_.empty(); }
    virtual bool dependsOn(const std::string&) const { return false; }
    double invoke(const Calculator& calculator, const std::vector<double>& args, int depth = 0) const;

protected:
    Operation(int arity, std::string description, std::string formula = {});

private:
    const int arity_;
    const std::string description_;
    const std::string formula_;
    virtual double execute(const Calculator&, const std::vector<double>&, int depth) const = 0;
};

}
