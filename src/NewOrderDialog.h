#pragma once
#include <QDialog>

class QLineEdit;
class QComboBox;
class QSpinBox;
class QLabel;
class DatabaseManager;

class NewOrderDialog : public QDialog
{
    Q_OBJECT
public:
    explicit NewOrderDialog(DatabaseManager *db, QWidget *parent = nullptr, const bool& isCustomer = false);

    QString customerName() const;
    int productId() const;
    int warehouseId() const;
    int quantity() const;

private slots:
    void refreshStock();

private:
    DatabaseManager *m_db;
    QLineEdit *m_customer;
    QComboBox *m_product;
    QComboBox *m_warehouse;
    QSpinBox  *m_qty;
    QLabel    *m_stockLabel;
};
