#pragma once
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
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

protected:
    Operation(int arity, std::string description, std::string formula = {});

private:
    const int arity_;
    const std::string description_;
    const std::string formula_;
    virtual double execute(const Calculator&, const std::vector<double>&, int depth) const = 0;
    friend class Parser;
};

class Calculator {
public:
    Calculator();
    double evaluate(const std::string& expression) const;
    void addFormula(const std::string& name, int arity, const std::string& formula);
    void removeFormula(const std::string& name);
    using Registry = std::map<std::string, std::shared_ptr<const Operation>>;
    const Registry& operations() const { return operations_; }
    void save(const std::filesystem::path& path) const;
    void load(const std::filesystem::path& path);
    static std::string format(double value);
private:
    Registry operations_;
    std::vector<std::string> customOrder_;
    double parse(const std::string&, const std::map<std::string, double>&, int, bool) const;
    friend class Parser;
    friend class FormulaOperation;
};
}
