#include <QApplication>
#include <QLabel>
#include <QVBoxLayout>
#include <QWidget>
#include "DatabaseManager.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    // database connection
    DatabaseManager dbManager;
    const bool connected = dbManager.connect(
        "localhost",
        "ecommerce_db",
        "zev",
        "ZEVhs27*8*"
    );

    // simple ui
    QWidget window;
    window.setWindowTitle("E-Commerce App");

    auto *layout = new QVBoxLayout(&window);

    auto *statusLabel = new QLabel(
        connected ? "Connected to database."
                  : "Failed to connect to database.",
        &window
    );
    statusLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(statusLabel);

    window.resize(400, 120);
    window.show();

    return app.exec();
}
