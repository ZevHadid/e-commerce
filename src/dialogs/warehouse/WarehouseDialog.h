#pragma once
#include <QDialog>

class QLineEdit;
class DatabaseManager;

class WarehouseDialog : public QDialog
{
    Q_OBJECT
public:
    explicit WarehouseDialog(DatabaseManager *db, QWidget *parent = nullptr);

    void setWarehouse(int id, const QString &name, const QString &location);

    int     warehouseId() const { return m_id; }
    QString name()        const;
    QString location()    const;

private:
    DatabaseManager *m_db;
    int        m_id = 0;
    QLineEdit *m_name;
    QLineEdit *m_location;
};