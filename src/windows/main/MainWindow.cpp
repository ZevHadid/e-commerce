#include "MainWindow.h"
#include "../../database/DatabaseManager.h"
#include "../../dialogs/new_order/NewOrderDialog.h"
#include "../../dialogs/product/ProductDialog.h"
#include "../../dialogs/warehouse/WarehouseDialog.h"
#include "../../dialogs/category/CategoryDialog.h"

#include <QTabWidget>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QLineEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>
#include <QMessageBox>
#include <QInputDialog>
#include <QStatusBar>
#include <QDialog>
#include <QBrush>
#include <QColor>
#include <QVector>
#include <QPair>
#include <QSignalBlocker>
#include <QSqlQuery>
#include <QSqlError>

MainWindow::MainWindow(DatabaseManager *db, QWidget *parent)
    : QMainWindow(parent), m_db(db)
{
    setWindowTitle("E-Commerce — Inventory & Order Management");
    resize(1200, 680);

    m_tabs = new QTabWidget(this);
    setCentralWidget(m_tabs);

    buildStockTab();
    buildOrdersTab();
    buildWarehouseTab();
    buildCategoriesTab();

    refreshStock();
    refreshOrders();
    refreshWarehouses();
    refreshCategories();
}

// ──────────────────────────── SHARED HELPERS ──────────────────────────────
void MainWindow::reloadFilters()
{
    // ── Categories ────────────────────────────────────────────────────────
    const QString curCat = m_categoryFilter->currentData().toString();
    {
        QSignalBlocker block(m_categoryFilter);
        m_categoryFilter->clear();
        m_categoryFilter->addItem("All categories", QString());
        QSqlQuery c(m_db->database());
        if (c.exec("SELECT name FROM categories ORDER BY name"))
            while (c.next())
                m_categoryFilter->addItem(c.value(0).toString(), c.value(0).toString());
        const int idx = m_categoryFilter->findData(curCat);
        if (idx >= 0) m_categoryFilter->setCurrentIndex(idx);
    }

    // ── Warehouses ────────────────────────────────────────────────────────
    const int curWid = m_warehouseFilter->currentData().toInt();
    {
        QSignalBlocker block(m_warehouseFilter);
        m_warehouseFilter->clear();
        m_warehouseFilter->addItem("All warehouses", 0);
        QSqlQuery w(m_db->database());
        if (w.exec("SELECT id, name FROM warehouses ORDER BY name"))
            while (w.next())
                m_warehouseFilter->addItem(w.value(1).toString(), w.value(0).toInt());
        const int idx = m_warehouseFilter->findData(curWid);
        if (idx >= 0) m_warehouseFilter->setCurrentIndex(idx);
    }
}

// ─────────────────────────────── STOCK TAB ────────────────────────────────
void MainWindow::buildStockTab()
{
    auto *page   = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *filterRow = new QHBoxLayout;

    m_search = new QLineEdit;
    m_search->setPlaceholderText("Search product name...");

    m_categoryFilter = new QComboBox;
    m_categoryFilter->addItem("All categories", QString());

    m_priorityFilter = new QComboBox;
    m_priorityFilter->addItem("All priorities", QString());
    m_priorityFilter->addItem("critical", "critical");
    m_priorityFilter->addItem("high",     "high");
    m_priorityFilter->addItem("medium",   "medium");
    m_priorityFilter->addItem("low",      "low");

    m_warehouseFilter = new QComboBox;
    m_warehouseFilter->addItem("All warehouses", 0);

    m_lowStock = new QCheckBox("Low / out of stock only");

    QSqlQuery c(m_db->database());
    if (c.exec("SELECT name FROM categories ORDER BY name"))
        while (c.next())
            m_categoryFilter->addItem(c.value(0).toString(), c.value(0).toString());

    QSqlQuery w(m_db->database());
    if (w.exec("SELECT id, name FROM warehouses ORDER BY name"))
        while (w.next())
            m_warehouseFilter->addItem(w.value(1).toString(), w.value(0).toInt());

    filterRow->addWidget(m_search);
    filterRow->addWidget(m_categoryFilter);
    filterRow->addWidget(m_priorityFilter);
    filterRow->addWidget(m_warehouseFilter);
    filterRow->addWidget(m_lowStock);

    m_stockTable = new QTableWidget;
    m_stockTable->setColumnCount(7);
    m_stockTable->setHorizontalHeaderLabels(
        {"ID", "Name", "Category", "Priority", "Stock", "Reorder At", "Status"});
    m_stockTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_stockTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_stockTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_stockTable->verticalHeader()->setVisible(false);
    m_stockTable->horizontalHeader()->setStretchLastSection(true);

    auto *buttonRow  = new QHBoxLayout;
    auto *addBtn     = new QPushButton("Add Product...");
    auto *editBtn    = new QPushButton("Edit Product...");
    auto *deleteBtn  = new QPushButton("Delete Product");
    auto *restockBtn = new QPushButton("Restock / Reorder...");
    auto *refreshBtn = new QPushButton("Refresh");
    buttonRow->addWidget(addBtn);
    buttonRow->addWidget(editBtn);
    buttonRow->addWidget(deleteBtn);
    buttonRow->addSpacing(16);
    buttonRow->addWidget(restockBtn);
    buttonRow->addWidget(refreshBtn);
    buttonRow->addStretch();

    layout->addLayout(filterRow);
    layout->addWidget(m_stockTable);
    layout->addLayout(buttonRow);
    m_tabs->addTab(page, "Stock");

    connect(m_search,          &QLineEdit::textChanged,         this, &MainWindow::refreshStock);
    connect(m_categoryFilter,  &QComboBox::currentIndexChanged, this, &MainWindow::refreshStock);
    connect(m_priorityFilter,  &QComboBox::currentIndexChanged, this, &MainWindow::refreshStock);
    connect(m_warehouseFilter, &QComboBox::currentIndexChanged, this, &MainWindow::refreshStock);
    connect(m_lowStock,        &QCheckBox::toggled,             this, &MainWindow::refreshStock);
    connect(refreshBtn,        &QPushButton::clicked,           this, &MainWindow::refreshStock);
    connect(restockBtn,        &QPushButton::clicked,           this, &MainWindow::restockProduct);
    connect(addBtn,            &QPushButton::clicked,           this, &MainWindow::addProduct);
    connect(editBtn,           &QPushButton::clicked,           this, &MainWindow::editProduct);
    connect(deleteBtn,         &QPushButton::clicked,           this, &MainWindow::deleteProduct);
}

void MainWindow::refreshStock()
{
    const int     wid      = m_warehouseFilter->currentData().toInt();
    const QString name     = m_search->text().trimmed();
    
    QString category = m_categoryFilter->currentData().toString();
    if (category.isNull()) category = "";
    
    QString priority = m_priorityFilter->currentData().toString();
    if (priority.isNull()) priority = "";
    
    const int     lowOnly  = m_lowStock->isChecked() ? 1 : 0;

    QSqlQuery q(m_db->database());
    q.prepare(R"SQL(
        SELECT p.id, p.name, p.category, p.priority,
               COALESCE(SUM(i.quantity), 0) AS total_stock,
               CASE p.priority
                   WHEN 'critical' THEN CEIL(p.reorder_level * 2)
                   WHEN 'high'     THEN CEIL(p.reorder_level * 1.5)
                   WHEN 'medium'   THEN p.reorder_level
                   ELSE                 FLOOR(p.reorder_level * 0.75)
               END AS reorder_level
        FROM products p
        LEFT JOIN inventory i
               ON i.product_id = p.id
              AND (? = 0 OR i.warehouse_id = ?)
        WHERE (? = '' OR p.name LIKE ?)
          AND (? = '' OR p.category = ?)
          AND (? = '' OR p.priority = ?)
        GROUP BY p.id, p.name, p.category, p.priority, p.reorder_level
        HAVING (? = 0 OR total_stock <= reorder_level)
        ORDER BY FIELD(p.priority, 'critical', 'high', 'medium', 'low'), p.name
    )SQL");

    q.addBindValue(wid);
    q.addBindValue(wid);
    q.addBindValue(name);
    q.addBindValue("%" + name + "%");
    q.addBindValue(category);
    q.addBindValue(category);
    q.addBindValue(priority);
    q.addBindValue(priority);
    q.addBindValue(lowOnly);

    if (!q.exec()) {
        QMessageBox::critical(this, "Stock query failed", q.lastError().text());
        return;
    }

    m_stockTable->setRowCount(0);
    int row = 0;
    while (q.next()) {
        const int id      = q.value(0).toInt();
        const int stock   = q.value(4).toInt();
        const int reorder = q.value(5).toInt();

        QString status;
        QColor  colour;
        if (stock == 0) {
            status = "OUT OF STOCK (pre-order)";
            colour = QColor(0xE5, 0x39, 0x35);
        } else if (stock <= reorder) {
            status = "REORDER";
            colour = QColor(0xFB, 0x8C, 0x00);
        } else {
            status = "OK";
            colour = QColor(0x43, 0xA0, 0x47);
        }

        m_stockTable->insertRow(row);
        auto *idItem = new QTableWidgetItem(QString::number(id));
        idItem->setData(Qt::UserRole, id);
        m_stockTable->setItem(row, 0, idItem);
        m_stockTable->setItem(row, 1, new QTableWidgetItem(q.value(1).toString()));
        m_stockTable->setItem(row, 2, new QTableWidgetItem(q.value(2).toString()));
        m_stockTable->setItem(row, 3, new QTableWidgetItem(q.value(3).toString()));
        m_stockTable->setItem(row, 4, new QTableWidgetItem(QString::number(stock)));
        m_stockTable->setItem(row, 5, new QTableWidgetItem(QString::number(reorder)));

        auto *statusItem = new QTableWidgetItem(status);
        statusItem->setForeground(QBrush(colour));
        m_stockTable->setItem(row, 6, statusItem);
        ++row;
    }

    m_stockTable->resizeColumnsToContents();
    statusBar()->showMessage(QString("%1 product(s) listed.").arg(row));
}

void MainWindow::addProduct()
{
    ProductDialog dlg(m_db, this);
    if (dlg.exec() != QDialog::Accepted) return;

    if (dlg.name().isEmpty() || dlg.category().isEmpty()) {
        QMessageBox::warning(this, "Add Product", "Name and category are required.");
        return;
    }

    QSqlQuery q(m_db->database());
    q.prepare("INSERT INTO products (name, category, priority, reorder_level) "
              "VALUES (?, ?, ?, ?)");
    q.addBindValue(dlg.name());
    q.addBindValue(dlg.category());
    q.addBindValue(dlg.priority());
    q.addBindValue(dlg.reorderLevel());
    if (!q.exec()) {
        QMessageBox::critical(this, "Add product failed", q.lastError().text());
        return;
    }

    reloadFilters();
    refreshStock();
    statusBar()->showMessage(QString("Product \"%1\" added.").arg(dlg.name()), 4000);
}

void MainWindow::editProduct()
{
    const int r = m_stockTable->currentRow();
    if (r < 0) {
        QMessageBox::information(this, "Edit Product", "Select a product first.");
        return;
    }
    const int pid = m_stockTable->item(r, 0)->data(Qt::UserRole).toInt();

    QSqlQuery s(m_db->database());
    s.prepare("SELECT name, category, priority, reorder_level "
              "FROM products WHERE id = ?");
    s.addBindValue(pid);
    if (!s.exec() || !s.next()) {
        QMessageBox::critical(this, "Edit Product", "Could not load product details.");
        return;
    }

    ProductDialog dlg(m_db, this);
    dlg.setProduct(pid, s.value(0).toString(), s.value(1).toString(),
                   s.value(2).toString(), s.value(3).toInt());
    if (dlg.exec() != QDialog::Accepted) return;

    if (dlg.name().isEmpty() || dlg.category().isEmpty()) {
        QMessageBox::warning(this, "Edit Product", "Name and category are required.");
        return;
    }

    QSqlQuery u(m_db->database());
    u.prepare("UPDATE products SET name = ?, category = ?, priority = ?, "
              "reorder_level = ? WHERE id = ?");
    u.addBindValue(dlg.name());
    u.addBindValue(dlg.category());
    u.addBindValue(dlg.priority());
    u.addBindValue(dlg.reorderLevel());
    u.addBindValue(pid);
    if (!u.exec()) {
        QMessageBox::critical(this, "Update failed", u.lastError().text());
        return;
    }

    reloadFilters();
    refreshStock();
    statusBar()->showMessage(QString("Product #%1 updated.").arg(pid), 4000);
}

void MainWindow::deleteProduct()
{
    const int r = m_stockTable->currentRow();
    if (r < 0) {
        QMessageBox::information(this, "Delete Product", "Select a product first.");
        return;
    }
    const int     pid   = m_stockTable->item(r, 0)->data(Qt::UserRole).toInt();
    const QString pname = m_stockTable->item(r, 1)->text();

    // FK safety: refuse if product appears in any order line.
    QSqlQuery chk(m_db->database());
    chk.prepare("SELECT COUNT(*) FROM order_items WHERE product_id = ?");
    chk.addBindValue(pid);
    if (chk.exec() && chk.next() && chk.value(0).toInt() > 0) {
        QMessageBox::warning(this, "Delete Product",
            QString("\"%1\" is referenced by %2 order line(s) and cannot be "
                    "deleted. Consider keeping the history or removing those "
                    "orders first.")
                .arg(pname).arg(chk.value(0).toInt()));
        return;
    }

    if (QMessageBox::question(this, "Delete Product",
            QString("Permanently delete \"%1\" and all of its inventory rows?")
                .arg(pname)) != QMessageBox::Yes)
        return;

    auto db = m_db->database();
    if (!db.transaction()) {
        QMessageBox::critical(this, "Transaction failed", db.lastError().text());
        return;
    }

    QSqlQuery d1(db);
    d1.prepare("DELETE FROM inventory WHERE product_id = ?");
    d1.addBindValue(pid);
    if (!d1.exec()) {
        db.rollback();
        QMessageBox::critical(this, "Delete failed", d1.lastError().text());
        return;
    }

    QSqlQuery d2(db);
    d2.prepare("DELETE FROM products WHERE id = ?");
    d2.addBindValue(pid);
    if (!d2.exec()) {
        db.rollback();
        QMessageBox::critical(this, "Delete failed", d2.lastError().text());
        return;
    }

    db.commit();
    reloadFilters();
    refreshStock();
    refreshWarehouses();
    statusBar()->showMessage("Product deleted.", 4000);
}

void MainWindow::restockProduct()
{
    const int r = m_stockTable->currentRow();
    if (r < 0) {
        QMessageBox::information(this, "Restock", "Select a product first.");
        return;
    }

    const int     pid   = m_stockTable->item(r, 0)->data(Qt::UserRole).toInt();
    const QString pname = m_stockTable->item(r, 1)->text();
    const int     wid   = m_warehouseFilter->currentData().toInt();

    if (wid == 0) {
        QMessageBox::information(this, "Restock",
            "Pick a specific warehouse in the filter before restocking.");
        return;
    }

    bool ok = false;
    const int qty = QInputDialog::getInt(this, "Restock / Reorder",
        QString("Units to add for \"%1\":").arg(pname), 10, 1, 1000000, 1, &ok);
    if (!ok) return;

    QSqlQuery q(m_db->database());
    q.prepare("INSERT INTO inventory (product_id, warehouse_id, quantity) VALUES (?, ?, ?) "
              "ON DUPLICATE KEY UPDATE quantity = quantity + VALUES(quantity)");
    q.addBindValue(pid);
    q.addBindValue(wid);
    q.addBindValue(qty);
    if (!q.exec()) {
        QMessageBox::critical(this, "Restock failed", q.lastError().text());
        return;
    }

    refreshStock();
    refreshWarehouses();
    statusBar()->showMessage(QString("Added %1 unit(s) of %2.").arg(qty).arg(pname), 4000);
}

// ─────────────────────────────── ORDERS TAB ───────────────────────────────
void MainWindow::buildOrdersTab()
{
    auto *page   = new QWidget;
    auto *layout = new QVBoxLayout(page);

    m_orderTable = new QTableWidget;
    m_orderTable->setColumnCount(6);
    m_orderTable->setHorizontalHeaderLabels(
        {"ID", "Customer", "Status", "Pre-order", "Items", "Created"});
    m_orderTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_orderTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_orderTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_orderTable->verticalHeader()->setVisible(false);
    m_orderTable->horizontalHeader()->setStretchLastSection(true);

    auto *buttonRow  = new QHBoxLayout;
    auto *newBtn     = new QPushButton("New Order...");
    auto *placeBtn   = new QPushButton("Confirm (placed)");
    auto *shipBtn    = new QPushButton("Ship");
    auto *cancelBtn  = new QPushButton("Cancel + Restock");
    auto *editCustBtn= new QPushButton("Edit Customer...");
    auto *deleteBtn  = new QPushButton("Delete Order");
    auto *refreshBtn = new QPushButton("Refresh");
    buttonRow->addWidget(newBtn);
    buttonRow->addWidget(placeBtn);
    buttonRow->addWidget(shipBtn);
    buttonRow->addWidget(cancelBtn);
    buttonRow->addSpacing(16);
    buttonRow->addWidget(editCustBtn);
    buttonRow->addWidget(deleteBtn);
    buttonRow->addWidget(refreshBtn);
    buttonRow->addStretch();

    layout->addWidget(m_orderTable);
    layout->addLayout(buttonRow);
    m_tabs->addTab(page, "Orders");

    connect(newBtn,      &QPushButton::clicked, this, &MainWindow::newOrder);
    connect(placeBtn,    &QPushButton::clicked, this, &MainWindow::placeOrder);
    connect(shipBtn,     &QPushButton::clicked, this, &MainWindow::shipOrder);
    connect(cancelBtn,   &QPushButton::clicked, this, &MainWindow::cancelOrder);
    connect(editCustBtn, &QPushButton::clicked, this, &MainWindow::editOrderCustomer);
    connect(deleteBtn,   &QPushButton::clicked, this, &MainWindow::deleteOrder);
    connect(refreshBtn,  &QPushButton::clicked, this, &MainWindow::refreshOrders);
}

void MainWindow::refreshOrders()
{
    QSqlQuery q(m_db->database());
    if (!q.exec(R"SQL(
        SELECT o.id, o.customer_name, o.status, o.is_preorder, o.created_at,
               (SELECT GROUP_CONCAT(CONCAT(p.name, ' x', oi.quantity) SEPARATOR ', ')
                  FROM order_items oi
                  JOIN products p ON p.id = oi.product_id
                 WHERE oi.order_id = o.id) AS items
        FROM orders o
        ORDER BY o.id DESC
    )SQL")) {
        QMessageBox::critical(this, "Orders query failed", q.lastError().text());
        return;
    }

    m_orderTable->setRowCount(0);
    int row = 0;
    while (q.next()) {
        m_orderTable->insertRow(row);
        auto *idItem = new QTableWidgetItem(QString::number(q.value(0).toInt()));
        idItem->setData(Qt::UserRole, q.value(0).toInt());
        m_orderTable->setItem(row, 0, idItem);
        m_orderTable->setItem(row, 1, new QTableWidgetItem(q.value(1).toString()));
        m_orderTable->setItem(row, 2, new QTableWidgetItem(q.value(2).toString()));
        m_orderTable->setItem(row, 3, new QTableWidgetItem(q.value(3).toInt() ? "yes" : "no"));
        m_orderTable->setItem(row, 4, new QTableWidgetItem(q.value(5).toString()));
        m_orderTable->setItem(row, 5, new QTableWidgetItem(q.value(4).toString()));
        ++row;
    }
    m_orderTable->resizeColumnsToContents();
}

void MainWindow::newOrder()
{
    NewOrderDialog dlg(m_db, this);
    if (dlg.exec() != QDialog::Accepted) return;

    const QString customer =
        dlg.customerName().isEmpty() ? QStringLiteral("Walk-in customer") : dlg.customerName();
    const int pid = dlg.productId();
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
    if (!db.transaction()) {
        QMessageBox::critical(this, "Transaction failed", db.lastError().text());
        return;
    }

    QSqlQuery o(db);
    o.prepare("INSERT INTO orders (customer_name, status, is_preorder) VALUES (?, 'reserved', ?)");
    o.addBindValue(customer);
    o.addBindValue(preorder ? 1 : 0);
    if (!o.exec()) {
        db.rollback();
        QMessageBox::critical(this, "Order failed", o.lastError().text());
        return;
    }
    const int oid = o.lastInsertId().toInt();

    QSqlQuery it(db);
    it.prepare("INSERT INTO order_items (order_id, product_id, warehouse_id, quantity) "
               "VALUES (?, ?, ?, ?)");
    it.addBindValue(oid);
    it.addBindValue(pid);
    it.addBindValue(wid);
    it.addBindValue(qty);
    if (!it.exec()) {
        db.rollback();
        QMessageBox::critical(this, "Order item failed", it.lastError().text());
        return;
    }

    if (!preorder) {
        QSqlQuery dec(db);
        dec.prepare("UPDATE inventory SET quantity = quantity - ? "
                    "WHERE product_id = ? AND warehouse_id = ?");
        dec.addBindValue(qty);
        dec.addBindValue(pid);
        dec.addBindValue(wid);
        if (!dec.exec()) {
            db.rollback();
            QMessageBox::critical(this, "Stock update failed", dec.lastError().text());
            return;
        }
    }

    db.commit();
    refreshStock();
    refreshOrders();
    refreshWarehouses();
    statusBar()->showMessage(
        preorder ? "Order saved as PRE-ORDER (stock was insufficient)."
                 : "Order reserved; stock decreased.",
        5000);
}

void MainWindow::placeOrder()
{
    const int r = m_orderTable->currentRow();
    if (r < 0) {
        QMessageBox::information(this, "Confirm", "Select an order first.");
        return;
    }
    const int oid = m_orderTable->item(r, 0)->data(Qt::UserRole).toInt();
    if (m_orderTable->item(r, 2)->text() != "reserved") {
        QMessageBox::information(this, "Confirm", "Only reserved orders can be confirmed.");
        return;
    }

    QSqlQuery q(m_db->database());
    q.prepare("UPDATE orders SET status = 'placed' WHERE id = ?");
    q.addBindValue(oid);
    if (!q.exec()) {
        QMessageBox::critical(this, "Update failed", q.lastError().text());
        return;
    }
    refreshOrders();
}

void MainWindow::shipOrder()
{
    const int r = m_orderTable->currentRow();
    if (r < 0) {
        QMessageBox::information(this, "Ship", "Select an order first.");
        return;
    }
    const QString status = m_orderTable->item(r, 2)->text();
    if (status == "cancelled" || status == "shipped") {
        QMessageBox::information(this, "Ship", "This order cannot be shipped.");
        return;
    }

    QSqlQuery q(m_db->database());
    q.prepare("UPDATE orders SET status = 'shipped' WHERE id = ?");
    q.addBindValue(m_orderTable->item(r, 0)->data(Qt::UserRole).toInt());
    if (!q.exec()) {
        QMessageBox::critical(this, "Update failed", q.lastError().text());
        return;
    }
    refreshOrders();
}

void MainWindow::cancelOrder()
{
    const int r = m_orderTable->currentRow();
    if (r < 0) {
        QMessageBox::information(this, "Cancel", "Select an order first.");
        return;
    }

    const int     oid      = m_orderTable->item(r, 0)->data(Qt::UserRole).toInt();
    const QString status   = m_orderTable->item(r, 2)->text();
    const bool    preorder = m_orderTable->item(r, 3)->text() == "yes";

    if (status == "cancelled") {
        QMessageBox::information(this, "Cancel", "Order is already cancelled.");
        return;
    }
    if (status == "shipped") {
        QMessageBox::information(this, "Cancel", "Shipped orders cannot be cancelled.");
        return;
    }

    QVector<QPair<QPair<int,int>,int>> items; // ((pid, wid), qty)
    QSqlQuery sel(m_db->database());
    sel.prepare("SELECT product_id, warehouse_id, quantity FROM order_items WHERE order_id = ?");
    sel.addBindValue(oid);
    if (!sel.exec()) {
        QMessageBox::critical(this, "Cancel failed", sel.lastError().text());
        return;
    }
    while (sel.next())
        items.append({{sel.value(0).toInt(), sel.value(1).toInt()}, sel.value(2).toInt()});

    auto db = m_db->database();
    if (!db.transaction()) {
        QMessageBox::critical(this, "Transaction failed", db.lastError().text());
        return;
    }

    QSqlQuery up(db);
    up.prepare("UPDATE orders SET status = 'cancelled' WHERE id = ?");
    up.addBindValue(oid);
    if (!up.exec()) {
        db.rollback();
        QMessageBox::critical(this, "Cancel failed", up.lastError().text());
        return;
    }

    if (!preorder) {
        for (const auto &row : items) {
            const int pid = row.first.first;
            const int wid = row.first.second;
            const int qty = row.second;
            if (wid == 0) continue;
            QSqlQuery inc(db);
            inc.prepare("UPDATE inventory SET quantity = quantity + ? "
                        "WHERE product_id = ? AND warehouse_id = ?");
            inc.addBindValue(qty);
            inc.addBindValue(pid);
            inc.addBindValue(wid);
            if (!inc.exec()) {
                db.rollback();
                QMessageBox::critical(this, "Restock failed", inc.lastError().text());
                return;
            }
        }
    }

    db.commit();
    refreshStock();
    refreshOrders();
    refreshWarehouses();
    statusBar()->showMessage(preorder ? "Pre-order cancelled."
                                      : "Order cancelled; stock returned.", 5000);
}

void MainWindow::editOrderCustomer()
{
    const int r = m_orderTable->currentRow();
    if (r < 0) {
        QMessageBox::information(this, "Edit Customer", "Select an order first.");
        return;
    }
    const int     oid         = m_orderTable->item(r, 0)->data(Qt::UserRole).toInt();
    const QString currentName = m_orderTable->item(r, 1)->text();

    bool ok = false;
    const QString newName = QInputDialog::getText(
        this, QString("Edit Customer for Order #%1").arg(oid),
        "Customer name:", QLineEdit::Normal, currentName, &ok).trimmed();
    if (!ok) return;
    if (newName.isEmpty()) {
        QMessageBox::warning(this, "Edit Customer", "Name cannot be empty.");
        return;
    }

    QSqlQuery q(m_db->database());
    q.prepare("UPDATE orders SET customer_name = ? WHERE id = ?");
    q.addBindValue(newName);
    q.addBindValue(oid);
    if (!q.exec()) {
        QMessageBox::critical(this, "Update failed", q.lastError().text());
        return;
    }
    refreshOrders();
    statusBar()->showMessage(QString("Order #%1 customer updated.").arg(oid), 4000);
}

void MainWindow::deleteOrder()
{
    const int r = m_orderTable->currentRow();
    if (r < 0) {
        QMessageBox::information(this, "Delete Order", "Select an order first.");
        return;
    }
    const int     oid    = m_orderTable->item(r, 0)->data(Qt::UserRole).toInt();
    const QString status = m_orderTable->item(r, 2)->text();

    // Stock-safety: only cancelled orders (already restocked) may be hard-deleted.
    if (status != "cancelled") {
        QMessageBox::information(this, "Delete Order",
            QString("Order #%1 is \"%2\". Cancel it first (that returns the stock "
                    "to inventory), then delete.\n\n"
                    "This guards against orphaned stock.").arg(oid).arg(status));
        return;
    }

    if (QMessageBox::question(this, "Delete Order",
            QString("Permanently delete cancelled order #%1 and its line items?\n"
                    "This cannot be undone.").arg(oid)) != QMessageBox::Yes)
        return;

    auto db = m_db->database();
    if (!db.transaction()) {
        QMessageBox::critical(this, "Transaction failed", db.lastError().text());
        return;
    }

    QSqlQuery d1(db);
    d1.prepare("DELETE FROM order_items WHERE order_id = ?");
    d1.addBindValue(oid);
    if (!d1.exec()) {
        db.rollback();
        QMessageBox::critical(this, "Delete failed", d1.lastError().text());
        return;
    }

    QSqlQuery d2(db);
    d2.prepare("DELETE FROM orders WHERE id = ?");
    d2.addBindValue(oid);
    if (!d2.exec()) {
        db.rollback();
        QMessageBox::critical(this, "Delete failed", d2.lastError().text());
        return;
    }

    db.commit();
    refreshOrders();
    statusBar()->showMessage(QString("Order #%1 permanently deleted.").arg(oid), 4000);
}

// ───────────────────────────── WAREHOUSE TAB ──────────────────────────────
void MainWindow::buildWarehouseTab()
{
    auto *page   = new QWidget;
    auto *layout = new QVBoxLayout(page);

    m_warehouseTable = new QTableWidget;
    m_warehouseTable->setColumnCount(5);
    m_warehouseTable->setHorizontalHeaderLabels(
        {"ID", "Warehouse", "Location", "Total Units", "Products Stocked"});
    m_warehouseTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_warehouseTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_warehouseTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_warehouseTable->verticalHeader()->setVisible(false);
    m_warehouseTable->horizontalHeader()->setStretchLastSection(true);

    auto *buttonRow = new QHBoxLayout;
    auto *addBtn    = new QPushButton("Add Warehouse...");
    auto *editBtn   = new QPushButton("Edit Warehouse...");
    auto *deleteBtn = new QPushButton("Delete Warehouse");
    auto *refreshBtn= new QPushButton("Refresh");
    buttonRow->addWidget(addBtn);
    buttonRow->addWidget(editBtn);
    buttonRow->addWidget(deleteBtn);
    buttonRow->addSpacing(16);
    buttonRow->addWidget(refreshBtn);
    buttonRow->addStretch();

    layout->addWidget(m_warehouseTable);
    layout->addLayout(buttonRow);
    m_tabs->addTab(page, "Warehouses");

    connect(addBtn,    &QPushButton::clicked, this, &MainWindow::addWarehouse);
    connect(editBtn,   &QPushButton::clicked, this, &MainWindow::editWarehouse);
    connect(deleteBtn, &QPushButton::clicked, this, &MainWindow::deleteWarehouse);
    connect(refreshBtn,&QPushButton::clicked, this, &MainWindow::refreshWarehouses);
}

void MainWindow::refreshWarehouses()
{
    QSqlQuery q(m_db->database());
    if (!q.exec(R"SQL(
        SELECT w.id, w.name, w.location,
               COALESCE(SUM(i.quantity), 0) AS units,
               COUNT(DISTINCT i.product_id) AS skus
        FROM warehouses w
        LEFT JOIN inventory i ON i.warehouse_id = w.id
        GROUP BY w.id, w.name, w.location
        ORDER BY w.name
    )SQL")) {
        QMessageBox::critical(this, "Warehouse query failed", q.lastError().text());
        return;
    }

    m_warehouseTable->setRowCount(0);
    int row = 0;
    while (q.next()) {
        m_warehouseTable->insertRow(row);
        auto *idItem = new QTableWidgetItem(QString::number(q.value(0).toInt()));
        idItem->setData(Qt::UserRole, q.value(0).toInt());
        m_warehouseTable->setItem(row, 0, idItem);
        m_warehouseTable->setItem(row, 1, new QTableWidgetItem(q.value(1).toString()));
        m_warehouseTable->setItem(row, 2, new QTableWidgetItem(q.value(2).toString()));
        m_warehouseTable->setItem(row, 3, new QTableWidgetItem(QString::number(q.value(3).toInt())));
        m_warehouseTable->setItem(row, 4, new QTableWidgetItem(QString::number(q.value(4).toInt())));
        ++row;
    }
    m_warehouseTable->resizeColumnsToContents();
}

void MainWindow::addWarehouse()
{
    WarehouseDialog dlg(m_db, this);
    if (dlg.exec() != QDialog::Accepted) return;

    if (dlg.name().isEmpty()) {
        QMessageBox::warning(this, "Add Warehouse", "Name is required.");
        return;
    }

    QSqlQuery q(m_db->database());
    q.prepare("INSERT INTO warehouses (name, location) VALUES (?, ?)");
    q.addBindValue(dlg.name());
    q.addBindValue(dlg.location());
    if (!q.exec()) {
        QMessageBox::critical(this, "Add warehouse failed", q.lastError().text());
        return;
    }

    reloadFilters();
    refreshWarehouses();
    statusBar()->showMessage(QString("Warehouse \"%1\" added.").arg(dlg.name()), 4000);
}

void MainWindow::editWarehouse()
{
    const int r = m_warehouseTable->currentRow();
    if (r < 0) {
        QMessageBox::information(this, "Edit Warehouse", "Select a warehouse first.");
        return;
    }
    const int wid = m_warehouseTable->item(r, 0)->data(Qt::UserRole).toInt();
    const QString curName = m_warehouseTable->item(r, 1)->text();
    const QString curLoc  = m_warehouseTable->item(r, 2)->text();

    WarehouseDialog dlg(m_db, this);
    dlg.setWarehouse(wid, curName, curLoc);
    if (dlg.exec() != QDialog::Accepted) return;

    if (dlg.name().isEmpty()) {
        QMessageBox::warning(this, "Edit Warehouse", "Name is required.");
        return;
    }

    QSqlQuery q(m_db->database());
    q.prepare("UPDATE warehouses SET name = ?, location = ? WHERE id = ?");
    q.addBindValue(dlg.name());
    q.addBindValue(dlg.location());
    q.addBindValue(wid);
    if (!q.exec()) {
        QMessageBox::critical(this, "Update failed", q.lastError().text());
        return;
    }

    reloadFilters();
    refreshWarehouses();
    statusBar()->showMessage(QString("Warehouse #%1 updated.").arg(wid), 4000);
}

void MainWindow::deleteWarehouse()
{
    const int r = m_warehouseTable->currentRow();
    if (r < 0) {
        QMessageBox::information(this, "Delete Warehouse", "Select a warehouse first.");
        return;
    }
    const int     wid   = m_warehouseTable->item(r, 0)->data(Qt::UserRole).toInt();
    const QString wname = m_warehouseTable->item(r, 1)->text();

    // FK safety: refuse if any inventory or order line still references it.
    QSqlQuery chk(m_db->database());
    chk.prepare(R"SQL(
        SELECT (SELECT COUNT(*) FROM inventory  WHERE warehouse_id = ?) +
               (SELECT COUNT(*) FROM order_items WHERE warehouse_id = ?)
    )SQL");
    chk.addBindValue(wid);
    chk.addBindValue(wid);
    if (chk.exec() && chk.next() && chk.value(0).toInt() > 0) {
        QMessageBox::warning(this, "Delete Warehouse",
            QString("\"%1\" is still referenced by inventory or order lines "
                    "and cannot be deleted.\n\n"
                    "Empty the inventory for this warehouse and cancel/delete "
                    "its orders first.").arg(wname));
        return;
    }

    if (QMessageBox::question(this, "Delete Warehouse",
            QString("Permanently delete warehouse \"%1\"?").arg(wname))
        != QMessageBox::Yes)
        return;

    QSqlQuery q(m_db->database());
    q.prepare("DELETE FROM warehouses WHERE id = ?");
    q.addBindValue(wid);
    if (!q.exec()) {
        QMessageBox::critical(this, "Delete failed", q.lastError().text());
        return;
    }

    reloadFilters();
    refreshWarehouses();
    refreshStock();
    statusBar()->showMessage("Warehouse deleted.", 4000);
}

// ───────────────────────────── CATEGORIES TAB ─────────────────────────────
void MainWindow::buildCategoriesTab()
{
    auto *page   = new QWidget;
    auto *layout = new QVBoxLayout(page);

    m_categoryTable = new QTableWidget;
    m_categoryTable->setColumnCount(4);
    m_categoryTable->setHorizontalHeaderLabels(
        {"ID", "Name", "Description", "Products Using It"});
    m_categoryTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_categoryTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_categoryTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_categoryTable->verticalHeader()->setVisible(false);
    m_categoryTable->horizontalHeader()->setStretchLastSection(true);

    auto *buttonRow  = new QHBoxLayout;
    auto *addBtn     = new QPushButton("Add Category...");
    auto *editBtn    = new QPushButton("Edit Category...");
    auto *deleteBtn  = new QPushButton("Delete Category");
    auto *refreshBtn = new QPushButton("Refresh");
    buttonRow->addWidget(addBtn);
    buttonRow->addWidget(editBtn);
    buttonRow->addWidget(deleteBtn);
    buttonRow->addSpacing(16);
    buttonRow->addWidget(refreshBtn);
    buttonRow->addStretch();

    layout->addWidget(m_categoryTable);
    layout->addLayout(buttonRow);
    m_tabs->addTab(page, "Categories");

    connect(addBtn,    &QPushButton::clicked, this, &MainWindow::addCategory);
    connect(editBtn,   &QPushButton::clicked, this, &MainWindow::editCategory);
    connect(deleteBtn, &QPushButton::clicked, this, &MainWindow::deleteCategory);
    connect(refreshBtn,&QPushButton::clicked, this, &MainWindow::refreshCategories);
}

void MainWindow::refreshCategories()
{
    QSqlQuery q(m_db->database());
    if (!q.exec(R"SQL(
        SELECT c.id, c.name, c.description,
               (SELECT COUNT(*) FROM products p WHERE p.category = c.name) AS used
        FROM categories c
        ORDER BY c.name
    )SQL")) {
        QMessageBox::critical(this, "Category query failed", q.lastError().text());
        return;
    }

    m_categoryTable->setRowCount(0);
    int row = 0;
    while (q.next()) {
        m_categoryTable->insertRow(row);
        auto *idItem = new QTableWidgetItem(QString::number(q.value(0).toInt()));
        idItem->setData(Qt::UserRole, q.value(0).toInt());
        m_categoryTable->setItem(row, 0, idItem);
        m_categoryTable->setItem(row, 1, new QTableWidgetItem(q.value(1).toString()));
        m_categoryTable->setItem(row, 2, new QTableWidgetItem(q.value(2).toString()));
        m_categoryTable->setItem(row, 3, new QTableWidgetItem(QString::number(q.value(3).toInt())));
        ++row;
    }
    m_categoryTable->resizeColumnsToContents();
}

void MainWindow::addCategory()
{
    CategoryDialog dlg(m_db, this);
    if (dlg.exec() != QDialog::Accepted) return;

    if (dlg.name().isEmpty()) {
        QMessageBox::warning(this, "Add Category", "Name is required.");
        return;
    }

    QSqlQuery q(m_db->database());
    q.prepare("INSERT INTO categories (name, description) VALUES (?, ?)");
    q.addBindValue(dlg.name());
    q.addBindValue(dlg.description());
    if (!q.exec()) {
        QMessageBox::critical(this, "Add category failed", q.lastError().text());
        return;
    }

    reloadFilters();
    refreshCategories();
    statusBar()->showMessage(QString("Category \"%1\" added.").arg(dlg.name()), 4000);
}

void MainWindow::editCategory()
{
    const int r = m_categoryTable->currentRow();
    if (r < 0) {
        QMessageBox::information(this, "Edit Category", "Select a category first.");
        return;
    }
    const int     cid     = m_categoryTable->item(r, 0)->data(Qt::UserRole).toInt();
    const QString oldName = m_categoryTable->item(r, 1)->text();
    const QString oldDesc = m_categoryTable->item(r, 2)->text();

    CategoryDialog dlg(m_db, this);
    dlg.setCategory(cid, oldName, oldDesc);
    if (dlg.exec() != QDialog::Accepted) return;

    if (dlg.name().isEmpty()) {
        QMessageBox::warning(this, "Edit Category", "Name is required.");
        return;
    }
    const QString newName = dlg.name();
    const QString newDesc = dlg.description();

    auto db = m_db->database();
    if (!db.transaction()) {
        QMessageBox::critical(this, "Transaction failed", db.lastError().text());
        return;
    }

    QSqlQuery u1(db);
    u1.prepare("UPDATE categories SET name = ?, description = ? WHERE id = ?");
    u1.addBindValue(newName);
    u1.addBindValue(newDesc);
    u1.addBindValue(cid);
    if (!u1.exec()) {
        db.rollback();
        QMessageBox::critical(this, "Update failed", u1.lastError().text());
        return;
    }

    // Cascade to products — a no-op when the FK's ON UPDATE CASCADE already did it,
    // but keeps the rename working even if the FK wasn't applied.
    if (newName != oldName) {
        QSqlQuery u2(db);
        u2.prepare("UPDATE products SET category = ? WHERE category = ?");
        u2.addBindValue(newName);
        u2.addBindValue(oldName);
        if (!u2.exec()) {
            db.rollback();
            QMessageBox::critical(this, "Update failed", u2.lastError().text());
            return;
        }
    }

    db.commit();
    reloadFilters();
    refreshCategories();
    refreshStock();
    statusBar()->showMessage(QString("Category #%1 updated.").arg(cid), 4000);
}

void MainWindow::deleteCategory()
{
    const int r = m_categoryTable->currentRow();
    if (r < 0) {
        QMessageBox::information(this, "Delete Category", "Select a category first.");
        return;
    }
    const int cid = m_categoryTable->item(r, 0)->data(Qt::UserRole).toInt();
    const QString cname  = m_categoryTable->item(r, 1)->text();
    const int inUse = m_categoryTable->item(r, 3)->text().toInt();

    if (inUse > 0) {
        QMessageBox::warning(this, "Delete Category",
            QString("\"%1\" is used by %2 product(s) and cannot be deleted.\n"
                    "Reassign or remove those products first.").arg(cname).arg(inUse));
        return;
    }

    if (QMessageBox::question(this, "Delete Category",
            QString("Permanently delete category \"%1\"?").arg(cname))
        != QMessageBox::Yes)
        return;

    QSqlQuery q(m_db->database());
    q.prepare("DELETE FROM categories WHERE id = ?");
    q.addBindValue(cid);
    if (!q.exec()) {
        QMessageBox::critical(this, "Delete failed", q.lastError().text());
        return;
    }

    reloadFilters();
    refreshCategories();
    statusBar()->showMessage("Category deleted.", 4000);
}