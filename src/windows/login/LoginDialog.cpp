#include "../login/LoginDialog.h"
#include "../../database/DatabaseManager.h"
#include "../register/RegisterDialog.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>
#include <QCryptographicHash>

LoginDialog::LoginDialog(DatabaseManager *db, QWidget *parent)
    : QDialog(parent), m_db(db)
{
    setWindowTitle("E-Commerce — Login");
    setModal(true);

    m_user = new QLineEdit(this);
    m_pass = new QLineEdit(this);
    m_pass->setEchoMode(QLineEdit::Password);
    
    m_role = new QComboBox(this);
    m_role->addItems({"Admin", "Customer"});

    auto *form = new QFormLayout;
    form->addRow("Login As:", m_role);
    form->addRow("Username:", m_user);
    form->addRow("Password:", m_pass);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &LoginDialog::attemptLogin);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *regBtn = new QPushButton("Register as Customer", this);
    connect(regBtn, &QPushButton::clicked, this, &LoginDialog::openRegister);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(regBtn);
    layout->addWidget(buttons);
}

void LoginDialog::openRegister()
{
    RegisterDialog reg(m_db, this);
    reg.exec();
}

void LoginDialog::attemptLogin()
{
    const QString hash = QString::fromLatin1(
        QCryptographicHash::hash(m_pass->text().toUtf8(), QCryptographicHash::Sha256).toHex());

    QSqlQuery q(m_db->database());
    if (m_role->currentText() == "Admin") {
        q.prepare("SELECT id FROM admins WHERE username = ? AND password_hash = ?");
        m_isAdmin = true;
    } else {
        q.prepare("SELECT id, full_name FROM users WHERE username = ? AND password_hash = ?");
        m_isAdmin = false;
    }
    
    q.addBindValue(m_user->text().trimmed());
    q.addBindValue(hash);

    if (!q.exec()) {
        QMessageBox::critical(this, "Database error", q.lastError().text());
        return;
    }
    
    if (q.next()) {
        m_userId = q.value(0).toInt();
        if (!m_isAdmin) m_userName = q.value(1).toString();
        accept();
    } else {
        QMessageBox::warning(this, "Access denied", "Invalid username or password.");
        m_pass->clear();
        m_pass->setFocus();
    }
}