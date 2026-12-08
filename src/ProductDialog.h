#pragma once
#include <QDialog>

class QLineEdit;
class QComboBox;
class QSpinBox;
class DatabaseManager;

class ProductDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ProductDialog(DatabaseManager *db, QWidget *parent = nullptr);

    void setProduct(int id, const QString &name, const QString &category,
                    const QString &priority, int reorderLevel);

    int     productId()    const { return m_id; }
    QString name()         const;
    QString category()     const;
    QString priority()     const;
    int     reorderLevel() const;

private:
    DatabaseManager *m_db;
    int        m_id = 0;
    QLineEdit *m_name;
    QComboBox *m_category;
    QComboBox *m_priority;
    QSpinBox  *m_reorder;
};