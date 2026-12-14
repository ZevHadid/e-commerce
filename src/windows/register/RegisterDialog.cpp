// src/RegisterDialog.cpp
#include "RegisterDialog.h"
#include "../../database/DatabaseManager.h"
#include <QFormLayout>
#include <QVBoxLayout>
#include <QLineEdit>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>
#include <QCryptographicHash>

RegisterDialog::RegisterDialog(DatabaseManager *db, QWidget *parent)
    : QDialog(parent), m_db(db)
{
    setWindowTitle("Customer Registration");
    setModal(true);

    m_fullName = new QLineEdit(this);
    m_user     = new QLineEdit(this);
    m_pass     = new QLineEdit(this);
    m_pass->setEchoMode(QLineEdit::Password);

    auto *form = new QFormLayout;
    form->addRow("Full Name:", m_fullName);
    form->addRow("Username:",  m_user);
    form->addRow("Password:",  m_pass);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &RegisterDialog::attemptRegister);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);
}

void RegisterDialog::attemptRegister()
{
    if (m_fullName->text().isEmpty() || m_user->text().isEmpty() || m_pass->text().isEmpty()) {
        QMessageBox::warning(this, "Error", "All fields are required.");
        return;
    }

    const QString hash = QString::fromLatin1(
        QCryptographicHash::hash(m_pass->text().toUtf8(), QCryptographicHash::Sha256).toHex());

    QSqlQuery q(m_db->database());
    q.prepare("INSERT INTO users (full_name, username, password_hash) VALUES (?, ?, ?)");
    q.addBindValue(m_fullName->text().trimmed());
    q.addBindValue(m_user->text().trimmed());
    q.addBindValue(hash);

    if (!q.exec()) {
        QMessageBox::critical(this, "Registration failed", "Username might be taken.\n" + q.lastError().text());
        return;
    }

    QMessageBox::information(this, "Success", "Account created! You can now log in.");
    accept();
}