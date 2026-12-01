#pragma once
#include <QDialog>

class QLineEdit;
class DatabaseManager;

class LoginDialog : public QDialog
{
    Q_OBJECT
public:
    explicit LoginDialog(DatabaseManager *db, QWidget *parent = nullptr);

private slots:
    void attemptLogin();

private:
    DatabaseManager *m_db;
    QLineEdit *m_user;
    QLineEdit *m_pass;
};
