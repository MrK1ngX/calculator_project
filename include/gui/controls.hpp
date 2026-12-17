#pragma once

#include <QLabel>
#include <QPushButton>
#include <QVariant>

namespace gui {

inline QLabel* sectionTitle(const QString& text) {
    auto* label = new QLabel(text);
    label->setObjectName("sectionTitle");
    return label;
}

inline QPushButton* button(const QString& text, bool primary = false) {
    auto* control = new QPushButton(text);
    control->setProperty("primary", primary);
    control->setMinimumHeight(38);
    return control;
}

}
