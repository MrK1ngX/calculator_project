#pragma once

#include "operation_registry.hpp"

#include <cstddef>
#include <filesystem>
#include <memory>
#include <string>

namespace calc {

class Calculator {
public:
    using Registry = OperationRegistry::Entries;
    static constexpr std::size_t maxSavedFormulas = 256;

    double evaluate(const std::string& expression) const;
    static std::string format(double value);

    void registerOperation(std::string name, std::shared_ptr<const Operation> operation);
    void addFormula(const std::string& name, int arity, const std::string& formula);
    void removeFormula(const std::string& name);
    const Operation* findOperation(const std::string& name) const { return registry_.find(name); }
    const Registry& operations() const { return registry_.entries(); }
    std::size_t formulaCount() const { return registry_.formulaNames().size(); }

    void save(const std::filesystem::path& path) const;
    void load(const std::filesystem::path& path);

private:
    OperationRegistry registry_;
};

}
