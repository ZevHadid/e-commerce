#pragma once
#include <QMainWindow>

class QTabWidget;
class QTableWidget;
class QComboBox;
class QCheckBox;
class QLineEdit;
class DatabaseManager;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(DatabaseManager *db, QWidget *parent = nullptr);

private slots:
    // Read
    void refreshStock();
    void refreshOrders();
    void refreshWarehouses();

    // Products (Stock tab)
    void addProduct();
    void editProduct();
    void deleteProduct();
    void restockProduct();

    // Orders tab
    void newOrder();
    void placeOrder();
    void shipOrder();
    void cancelOrder();
    void editOrderCustomer();
    void deleteOrder();

    // Warehouses tab
    void addWarehouse();
    void editWarehouse();
    void deleteWarehouse();

private:
    void buildStockTab();
    void buildOrdersTab();
    void buildWarehouseTab();
    void reloadFilters();

    DatabaseManager *m_db;
    QTabWidget *m_tabs;

    QLineEdit    *m_search;
    QComboBox    *m_categoryFilter;
    QComboBox    *m_priorityFilter;
    QComboBox    *m_warehouseFilter;
    QCheckBox    *m_lowStock;
    QTableWidget *m_stockTable;

    QTableWidget *m_orderTable;
    QTableWidget *m_warehouseTable;
};