#pragma once

#include "calculator.hpp"

namespace calc {

class FormulaStorage {
public:
    explicit FormulaStorage(std::filesystem::path path);

    void save(const OperationRegistry& registry) const;
    void load(Calculator& calculator) const;

private:
    std::filesystem::path path_;
};

}
