#include "../new_order/NewOrderDialog.h"
#include "../../database/DatabaseManager.h"

#include <QVBoxLayout>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QDialogButtonBox>
#include <QSqlQuery>

NewOrderDialog::NewOrderDialog(DatabaseManager *db, QWidget *parent, const bool& isCustomer)
    : QDialog(parent), m_db(db)
{
    setWindowTitle("New Order");
    setModal(true);

    if (!isCustomer) m_customer  = new QLineEdit(this);
    m_product   = new QComboBox(this);
    m_warehouse = new QComboBox(this);
    m_qty       = new QSpinBox(this);
    m_qty->setRange(1, 100000);
    m_stockLabel = new QLabel(this);

    QSqlQuery p(db->database());
    if (p.exec("SELECT id, name FROM products ORDER BY name"))
        while (p.next())
            m_product->addItem(p.value(1).toString(), p.value(0).toInt());

    QSqlQuery w(db->database());
    if (w.exec("SELECT id, name, location FROM warehouses ORDER BY name"))
        while (w.next())
            m_warehouse->addItem(w.value(1).toString() + " — " + w.value(2).toString(),
                                 w.value(0).toInt());

    auto *form = new QFormLayout;
    if (!isCustomer) form->addRow("Customer:", m_customer);
    form->addRow("Product:", m_product);
    form->addRow("Warehouse:", m_warehouse);
    form->addRow("Quantity:", m_qty);
    form->addRow("", m_stockLabel);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);

    connect(m_product,   &QComboBox::currentIndexChanged, this, &NewOrderDialog::refreshStock);
    connect(m_warehouse, &QComboBox::currentIndexChanged, this, &NewOrderDialog::refreshStock);

    refreshStock();
}

void NewOrderDialog::refreshStock()
{
    if (!m_product->count() || !m_warehouse->count()) {
        m_stockLabel->setText("In stock: 0 (excess becomes a pre-order)");
        return;
    }

    QSqlQuery q(m_db->database());
    q.prepare("SELECT quantity FROM inventory WHERE product_id = ? AND warehouse_id = ?");
    q.addBindValue(m_product->currentData().toInt());
    q.addBindValue(m_warehouse->currentData().toInt());

    int stock = 0;
    if (q.exec() && q.next())
        stock = q.value(0).toInt();

    m_stockLabel->setText(QString("In stock: %1 (excess becomes a pre-order)").arg(stock));
}

QString NewOrderDialog::customerName() const { return m_customer->text().trimmed(); }
int NewOrderDialog::productId()   const { return m_product->currentData().toInt(); }
int NewOrderDialog::warehouseId() const { return m_warehouse->currentData().toInt(); }
int NewOrderDialog::quantity()    const { return m_qty->value(); }
