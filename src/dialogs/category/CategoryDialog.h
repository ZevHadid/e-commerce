// src/CategoryDialog.h
#pragma once
#include <QDialog>

class QLineEdit;
class DatabaseManager;

class CategoryDialog : public QDialog
{
    Q_OBJECT
public:
    explicit CategoryDialog(DatabaseManager *db, QWidget *parent = nullptr);

    void setCategory(int id, const QString &name, const QString &description);

    int     categoryId()  const { return m_id; }
    QString name()        const;
    QString description() const;

private:
    DatabaseManager *m_db;
    int        m_id = 0;
    QLineEdit *m_name;
    QLineEdit *m_desc;
};