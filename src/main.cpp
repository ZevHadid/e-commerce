#include <QApplication>
#include <QMessageBox>
#include "database/DatabaseManager.h"
#include "windows/login/LoginDialog.h"
#include "windows/main/MainWindow.h"
#include "windows/customer/CustomerWindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    DatabaseManager db;
    if (!db.connect("localhost", "ecommerce_db", "zev", "ZEVhs27*8*")) {
        QMessageBox::critical(nullptr, "Database connection failed",
            "Could not connect to MySQL.\n"
            "Check the credentials in src/main.cpp and that MariaDB is running.");
        return 1;
    }

    LoginDialog login(&db);
    if (login.exec() != QDialog::Accepted)
        return 0;

    // Check if Admin or Customer
    if (login.isAdmin()) {
        MainWindow window(&db);
        window.show();
        return app.exec();
    } else {
        CustomerWindow window(&db, login.userId(), login.userName());
        window.show();
        return app.exec();
    }
}