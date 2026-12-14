#pragma once

#include <QSqlDatabase>
#include <QString>

class DatabaseManager {
public:
    DatabaseManager();
    ~DatabaseManager();

    bool connect(const QString &host,
                 const QString &dbName,
                 const QString &user,
                 const QString &password);

    void disconnect();

    QSqlDatabase database() const;

private:
    QSqlDatabase m_db;
};
