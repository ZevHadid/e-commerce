#include "../product/ProductDialog.h"
#include "../../database/DatabaseManager.h"

#include <QFormLayout>
#include <QVBoxLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QDialogButtonBox>
#include <QSqlQuery>

ProductDialog::ProductDialog(DatabaseManager *db, QWidget *parent)
    : QDialog(parent), m_db(db)
{
    setWindowTitle("New Product");
    setModal(true);
    setMinimumWidth(380);

    m_name = new QLineEdit(this);
    m_name->setPlaceholderText("e.g. Wireless Mouse");

    m_category = new QComboBox(this);
    m_category->setEditable(true);
    m_category->setInsertPolicy(QComboBox::NoInsert);

    m_priority = new QComboBox(this);
    m_priority->addItems({"critical", "high", "medium", "low"});
    m_priority->setCurrentText("medium");

    m_reorder = new QSpinBox(this);
    m_reorder->setRange(0, 1000000);
    m_reorder->setValue(10);

    // Pre-populate existing categories for convenience
    QSqlQuery c(db->database());
    if (c.exec("SELECT DISTINCT category FROM products ORDER BY category"))
        while (c.next())
            m_category->addItem(c.value(0).toString());

    auto *form = new QFormLayout;
    form->addRow("Name:",           m_name);
    form->addRow("Category:",       m_category);
    form->addRow("Priority:",       m_priority);
    form->addRow("Reorder level:",  m_reorder);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);
}

void ProductDialog::setProduct(int id, const QString &name, const QString &category,
                               const QString &priority, int reorderLevel)
{
    m_id = id;
    setWindowTitle(QString("Edit Product #%1").arg(id));
    m_name->setText(name);

    const int cidx = m_category->findText(category);
    if (cidx >= 0) m_category->setCurrentIndex(cidx);
    else           m_category->setEditText(category);

    const int pidx = m_priority->findText(priority);
    if (pidx >= 0) m_priority->setCurrentIndex(pidx);
    else { m_priority->addItem(priority); m_priority->setCurrentText(priority); }

    m_reorder->setValue(reorderLevel);
}

QString ProductDialog::name()     const { return m_name->text().trimmed(); }
QString ProductDialog::category() const { return m_category->currentText().trimmed(); }
QString ProductDialog::priority() const { return m_priority->currentText(); }
int     ProductDialog::reorderLevel() const { return m_reorder->value(); }