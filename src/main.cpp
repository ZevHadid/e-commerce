#include <QApplication>
#include <QMessageBox>
#include "DatabaseManager.h"
#include "LoginDialog.h"
#include "MainWindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    DatabaseManager db;
    if (!db.connect("localhost", "ecommerce_db", "zev", "strong_password")) {
        QMessageBox::critical(nullptr, "Database connection failed",
            "Could not connect to MySQL.\n"
            "Check the credentials in src/main.cpp and that MariaDB is running.");
        return 1;
    }

    LoginDialog login(&db);
    if (login.exec() != QDialog::Accepted)
        return 0;

    MainWindow window(&db);
    window.show();
    return app.exec();
}
