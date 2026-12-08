#pragma once
#include <QDialog>

class QLineEdit;
class QComboBox;
class DatabaseManager;

class LoginDialog : public QDialog
{
    Q_OBJECT
public:
    explicit LoginDialog(DatabaseManager *db, QWidget *parent = nullptr);

    bool isAdmin() const { return m_isAdmin; }
    int  userId()  const { return m_userId; }
    QString userName() const { return m_userName; }

private slots:
    void attemptLogin();
    void openRegister();

private:
    DatabaseManager *m_db;
    QLineEdit *m_user;
    QLineEdit *m_pass;
    QComboBox *m_role;
    
    bool m_isAdmin = false;
    int  m_userId  = 0;
    QString m_userName;
};