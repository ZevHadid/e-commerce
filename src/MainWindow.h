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
    void refreshStock();
    void refreshOrders();
    void refreshWarehouses();
    void newOrder();
    void placeOrder();
    void shipOrder();
    void cancelOrder();
    void restockProduct();

private:
    void buildStockTab();
    void buildOrdersTab();
    void buildWarehouseTab();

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
