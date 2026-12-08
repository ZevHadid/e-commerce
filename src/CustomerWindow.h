#pragma once
#include <QMainWindow>

class QTabWidget;
class QTableWidget;
class DatabaseManager;

class CustomerWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit CustomerWindow(DatabaseManager *db, int userId, const QString &userName, QWidget *parent = nullptr);

private slots:
    void refreshShop();
    void refreshMyOrders();
    void placeOrder();

private:
    void buildShopTab();
    void buildMyOrdersTab();

    DatabaseManager *m_db;
    int m_userId;
    QString m_userName;
    QTabWidget *m_tabs;
    QTableWidget *m_shopTable;
    QTableWidget *m_myOrdersTable;
};