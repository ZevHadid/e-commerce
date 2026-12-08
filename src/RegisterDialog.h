#pragma once
#include <QDialog>

class QLineEdit;
class DatabaseManager;

class RegisterDialog : public QDialog
{
    Q_OBJECT
public:
    explicit RegisterDialog(DatabaseManager *db, QWidget *parent = nullptr);

private slots:
    void attemptRegister();

private:
    DatabaseManager *m_db;
    QLineEdit *m_fullName;
    QLineEdit *m_user;
    QLineEdit *m_pass;
};