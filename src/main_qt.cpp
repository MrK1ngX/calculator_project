#include "gui/calculator_window.hpp"

#include <iostream>

#include <QApplication>
#include <QStandardPaths>

#include <filesystem>

namespace {

std::filesystem::path userStoragePath() {
    const auto location = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    if (location.isEmpty()) return {};
#ifdef _WIN32
    const std::filesystem::path base(location.toStdWString());
#else
    const std::filesystem::path base = std::filesystem::u8path(location.toUtf8().toStdString());
#endif
    return base / "ExtensibleCalculator" / "operations.tsv";
}

}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setStyle("Fusion");
    gui::CalculatorWindow window(userStoragePath());
    window.show();
    return app.exec();
}
