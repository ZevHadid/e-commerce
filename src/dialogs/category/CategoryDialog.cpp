// src/CategoryDialog.cpp
#include "../category/CategoryDialog.h"
#include "../../database/DatabaseManager.h"

#include <QFormLayout>
#include <QVBoxLayout>
#include <QLineEdit>
#include <QDialogButtonBox>

CategoryDialog::CategoryDialog(DatabaseManager *db, QWidget *parent)
    : QDialog(parent), m_db(db)
{
    setWindowTitle("New Category");
    setModal(true);
    setMinimumWidth(380);

    m_name = new QLineEdit(this);
    m_name->setPlaceholderText("e.g. Peripherals");

    m_desc = new QLineEdit(this);
    m_desc->setPlaceholderText("Optional description");

    auto *form = new QFormLayout;
    form->addRow("Name:",        m_name);
    form->addRow("Description:", m_desc);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);
}

void CategoryDialog::setCategory(int id, const QString &name, const QString &description)
{
    m_id = id;
    setWindowTitle(QString("Edit Category #%1").arg(id));
    m_name->setText(name);
    m_desc->setText(description);
}

QString CategoryDialog::name()        const { return m_name->text().trimmed(); }
QString CategoryDialog::description() const { return m_desc->text().trimmed(); }