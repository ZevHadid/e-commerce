#include "LoginDialog.h"
#include "DatabaseManager.h"

#include <QVBoxLayout>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>
#include <QCryptographicHash>

LoginDialog::LoginDialog(DatabaseManager *db, QWidget *parent)
    : QDialog(parent), m_db(db)
{
    setWindowTitle("E-Commerce — Administrator Login");
    setModal(true);

    m_user = new QLineEdit(this);
    m_pass = new QLineEdit(this);
    m_pass->setEchoMode(QLineEdit::Password);

    auto *form = new QFormLayout;
    form->addRow("Username:", m_user);
    form->addRow("Password:", m_pass);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &LoginDialog::attemptLogin);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel("Administrator access only.", this));
    layout->addLayout(form);
    layout->addWidget(buttons);
}

void LoginDialog::attemptLogin()
{
    const QString hash = QString::fromLatin1(
        QCryptographicHash::hash(m_pass->text().toUtf8(),
                                 QCryptographicHash::Sha256).toHex());

    QSqlQuery q(m_db->database());
    q.prepare("SELECT id FROM admins WHERE username = ? AND password_hash = ?");
    q.addBindValue(m_user->text().trimmed());
    q.addBindValue(hash);

    if (!q.exec()) {
        QMessageBox::critical(this, "Database error", q.lastError().text());
        return;
    }
    if (q.next()) {
        accept();
    } else {
        QMessageBox::warning(this, "Access denied", "Invalid username or password.");
        m_pass->clear();
        m_pass->setFocus();
    }
}
