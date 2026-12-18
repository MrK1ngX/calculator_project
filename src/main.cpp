#include "gui/calculator_window.hpp"

#include <QApplication>
#include <QStandardPaths>

#include <filesystem>

namespace {

std::filesystem::path userStoragePath() {
    const auto location = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    if (location.isEmpty()) return {};
    return std::filesystem::path(location.toStdWString()) / "ExtensibleCalculator" / "operations.tsv";
}

}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setStyle("Fusion");
    gui::CalculatorWindow window(userStoragePath());
    window.show();
    return app.exec();
}
