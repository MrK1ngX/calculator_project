#pragma once

#include "operation_registry.hpp"

#include <QFrame>

class QComboBox;
class QLineEdit;

namespace gui {

class OperationsPanel final : public QFrame {
    Q_OBJECT

public:
    explicit OperationsPanel(QWidget* parent = nullptr);
    void refresh(const calc::OperationRegistry::Entries& operations, const QString& selected = {});

signals:
    void insertRequested(const QString& name, int arity);
    void addRequested(const QString& name, int arity, const QString& formula);
    void removeRequested(const QString& name);

private:
    QComboBox* operations_;
    QLineEdit* name_;
    QComboBox* arity_;
    QLineEdit* formula_;
};

}
