#include "../customer/CustomerWindow.h"
#include "../../database/DatabaseManager.h"
#include "../../dialogs/new_order/NewOrderDialog.h"

#include <QTabWidget>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QPushButton>
#include <QMessageBox>
#include <QStatusBar>
#include <QSqlQuery>
#include <QSqlError>

CustomerWindow::CustomerWindow(DatabaseManager *db, int userId, const QString &userName, QWidget *parent)
    : QMainWindow(parent), m_db(db), m_userId(userId), m_userName(userName)
{
    setWindowTitle("E-Commerce — Customer Portal (" + userName + ")");
    resize(900, 600);

    m_tabs = new QTabWidget(this);
    setCentralWidget(m_tabs);

    buildShopTab();
    buildMyOrdersTab();

    refreshShop();
    refreshMyOrders();
}

// ──────────────────────────── SHOP TAB ────────────────────────────
void CustomerWindow::buildShopTab()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);

    m_shopTable = new QTableWidget;
    m_shopTable->setColumnCount(5);
    m_shopTable->setHorizontalHeaderLabels({"ID", "Product Name", "Category", "Price", "Total Stock"});
    m_shopTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_shopTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_shopTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_shopTable->verticalHeader()->setVisible(false);
    m_shopTable->horizontalHeader()->setStretchLastSection(true);

    auto *buyBtn = new QPushButton("Buy / Place Order...");
    auto *refreshBtn = new QPushButton("Refresh");
    
    auto *buttonRow = new QHBoxLayout;
    buttonRow->addWidget(buyBtn);
    buttonRow->addWidget(refreshBtn);
    buttonRow->addStretch();

    layout->addWidget(m_shopTable);
    layout->addLayout(buttonRow);
    m_tabs->addTab(page, "Shop");

    connect(buyBtn, &QPushButton::clicked, this, &CustomerWindow::placeOrder);
    connect(refreshBtn, &QPushButton::clicked, this, &CustomerWindow::refreshShop);
}

void CustomerWindow::refreshShop()
{
    QSqlQuery q(m_db->database());
    // Show products and their total stock across all warehouses
    if (!q.exec(R"SQL(
        SELECT p.id, p.name, p.category, p.unit_price, COALESCE(SUM(i.quantity), 0) AS total_stock
        FROM products p
        LEFT JOIN inventory i ON i.product_id = p.id
        GROUP BY p.id, p.name, p.category, p.unit_price
        ORDER BY p.name
    )SQL")) {
        QMessageBox::critical(this, "Error", q.lastError().text());
        return;
    }

    m_shopTable->setRowCount(0);
    int row = 0;
    while (q.next()) {
        m_shopTable->insertRow(row);
        auto *idItem = new QTableWidgetItem(QString::number(q.value(0).toInt()));
        idItem->setData(Qt::UserRole, q.value(0).toInt());
        m_shopTable->setItem(row, 0, idItem);
        m_shopTable->setItem(row, 1, new QTableWidgetItem(q.value(1).toString()));
        m_shopTable->setItem(row, 2, new QTableWidgetItem(q.value(2).toString()));
        m_shopTable->setItem(row, 3, new QTableWidgetItem("$" + QString::number(q.value(3).toDouble(), 'f', 2)));
        m_shopTable->setItem(row, 4, new QTableWidgetItem(QString::number(q.value(4).toInt())));
        ++row;
    }
    m_shopTable->resizeColumnsToContents();
    statusBar()->showMessage(QString("%1 products available.").arg(row));
}

void CustomerWindow::placeOrder()
{
    int r = m_shopTable->currentRow();
    if (r < 0) {
        QMessageBox::information(this, "Order", "Please select a product first.");
        return;
    }

    NewOrderDialog dlg(m_db, this, true);
    if (dlg.exec() != QDialog::Accepted) return;

    // Customer can only buy the product they selected
    const int pid = m_shopTable->item(r, 0)->data(Qt::UserRole).toInt();
    const int wid = dlg.warehouseId();
    const int qty = dlg.quantity();

    QSqlQuery s(m_db->database());
    s.prepare("SELECT quantity FROM inventory WHERE product_id = ? AND warehouse_id = ?");
    s.addBindValue(pid);
    s.addBindValue(wid);
    int stock = 0;
    if (s.exec() && s.next()) stock = s.value(0).toInt();

    const bool preorder = qty > stock;

    auto db = m_db->database();
    if (!db.transaction()) return;

    QSqlQuery o(db);
    o.prepare("INSERT INTO orders (customer_name, user_id, status, is_preorder) VALUES (?, ?, 'reserved', ?)");
    o.addBindValue(m_userName);
    o.addBindValue(m_userId);
    o.addBindValue(preorder ? 1 : 0);
    if (!o.exec()) {
        db.rollback();
        QMessageBox::critical(this, "Order failed", o.lastError().text());
        return;
    }
    const int oid = o.lastInsertId().toInt();

    QSqlQuery it(db);
    it.prepare("INSERT INTO order_items (order_id, product_id, warehouse_id, quantity) VALUES (?, ?, ?, ?)");
    it.addBindValue(oid);
    it.addBindValue(pid);
    it.addBindValue(wid);
    it.addBindValue(qty);
    if (!it.exec()) {
        db.rollback();
        QMessageBox::critical(this, "Order failed", it.lastError().text());
        return;
    }

    if (!preorder) {
        QSqlQuery dec(db);
        dec.prepare("UPDATE inventory SET quantity = quantity - ? WHERE product_id = ? AND warehouse_id = ?");
        dec.addBindValue(qty);
        dec.addBindValue(pid);
        dec.addBindValue(wid);
        if (!dec.exec()) {
            db.rollback();
            return;
        }
    }

    db.commit();
    refreshShop();
    refreshMyOrders();
    statusBar()->showMessage(preorder ? "Pre-order placed!" : "Order placed successfully!", 5000);
}

// ──────────────────────────── MY ORDERS TAB ────────────────────────────
void CustomerWindow::buildMyOrdersTab()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);

    m_myOrdersTable = new QTableWidget;
    m_myOrdersTable->setColumnCount(5);
    m_myOrdersTable->setHorizontalHeaderLabels({"Order ID", "Status", "Pre-order", "Items", "Date"});
    m_myOrdersTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_myOrdersTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_myOrdersTable->verticalHeader()->setVisible(false);
    m_myOrdersTable->horizontalHeader()->setStretchLastSection(true);

    auto *refreshBtn = new QPushButton("Refresh");
    auto *buttonRow = new QHBoxLayout;
    buttonRow->addWidget(refreshBtn);
    buttonRow->addStretch();

    layout->addWidget(m_myOrdersTable);
    layout->addLayout(buttonRow);
    m_tabs->addTab(page, "My Orders");

    connect(refreshBtn, &QPushButton::clicked, this, &CustomerWindow::refreshMyOrders);
}

void CustomerWindow::refreshMyOrders()
{
    QSqlQuery q(m_db->database());
    q.prepare(R"SQL(
        SELECT o.id, o.status, o.is_preorder, o.created_at,
               (SELECT GROUP_CONCAT(CONCAT(p.name, ' x', oi.quantity) SEPARATOR ', ')
                FROM order_items oi JOIN products p ON p.id = oi.product_id
                WHERE oi.order_id = o.id) AS items
        FROM orders o
        WHERE o.user_id = ?
        ORDER BY o.id DESC
    )SQL");
    q.addBindValue(m_userId);

    if (!q.exec()) {
        QMessageBox::critical(this, "Error", q.lastError().text());
        return;
    }

    m_myOrdersTable->setRowCount(0);
    int row = 0;
    while (q.next()) {
        m_myOrdersTable->insertRow(row);
        m_myOrdersTable->setItem(row, 0, new QTableWidgetItem(QString::number(q.value(0).toInt())));
        m_myOrdersTable->setItem(row, 1, new QTableWidgetItem(q.value(1).toString()));
        m_myOrdersTable->setItem(row, 2, new QTableWidgetItem(q.value(2).toInt() ? "Yes" : "No"));
        m_myOrdersTable->setItem(row, 3, new QTableWidgetItem(q.value(4).toString()));
        m_myOrdersTable->setItem(row, 4, new QTableWidgetItem(q.value(3).toString()));
        ++row;
    }
    m_myOrdersTable->resizeColumnsToContents();
}