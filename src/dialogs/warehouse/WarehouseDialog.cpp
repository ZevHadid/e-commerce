#include "../warehouse/WarehouseDialog.h"
#include "../../database/DatabaseManager.h"

#include <QFormLayout>
#include <QVBoxLayout>
#include <QLineEdit>
#include <QDialogButtonBox>

WarehouseDialog::WarehouseDialog(DatabaseManager *db, QWidget *parent)
    : QDialog(parent), m_db(db)
{
    setWindowTitle("New Warehouse");
    setModal(true);
    setMinimumWidth(380);

    m_name     = new QLineEdit(this);
    m_location = new QLineEdit(this);
    m_name->setPlaceholderText("e.g. North Distribution Center");
    m_location->setPlaceholderText("e.g. Rotterdam, NL");

    auto *form = new QFormLayout;
    form->addRow("Name:",     m_name);
    form->addRow("Location:", m_location);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);
}

void WarehouseDialog::setWarehouse(int id, const QString &name, const QString &location)
{
    m_id = id;
    setWindowTitle(QString("Edit Warehouse #%1").arg(id));
    m_name->setText(name);
    m_location->setText(location);
}

QString WarehouseDialog::name()     const { return m_name->text().trimmed(); }
QString WarehouseDialog::location() const { return m_location->text().trimmed(); }