#include "school_year_repository.h"

#include "authservice.h"

#include <QDateTime>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>

SchoolYearRepository::SchoolYearRepository()
    : m_databasePath(AuthService::defaultDatabasePath())
    , m_connectionName(QStringLiteral("klaso-school-years-%1")
                           .arg(reinterpret_cast<quintptr>(this)))
{
}

SchoolYearRepository::~SchoolYearRepository()
{
    {
        QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
        if (db.isValid() && db.isOpen())
            db.close();
    }
    QSqlDatabase::removeDatabase(m_connectionName);
}

bool SchoolYearRepository::open(QString *error)
{
    auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return false;
    };

    QSqlDatabase db = QSqlDatabase::contains(m_connectionName)
                          ? QSqlDatabase::database(m_connectionName, false)
                          : QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    db.setDatabaseName(m_databasePath);
    if (!db.isOpen() && !db.open())
        return fail(db.lastError().text());

    QSqlQuery query(db);
    if (!query.exec(QStringLiteral(
            "CREATE TABLE IF NOT EXISTS school_years ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " start_year INTEGER NOT NULL UNIQUE,"
            " end_year INTEGER NOT NULL,"
            " label TEXT NOT NULL UNIQUE,"
            " created_at INTEGER NOT NULL)")))
        return fail(query.lastError().text());

    if (!query.exec(QStringLiteral("SELECT COUNT(*) FROM school_years")))
        return fail(query.lastError().text());
    if (query.next() && query.value(0).toInt() == 0) {
        QSqlQuery seed(db);
        seed.prepare(QStringLiteral(
            "INSERT INTO school_years (start_year, end_year, label, created_at) VALUES (?, ?, ?, ?)"));
        seed.addBindValue(2026);
        seed.addBindValue(2027);
        seed.addBindValue(QStringLiteral("2026-2027"));
        seed.addBindValue(QDateTime::currentSecsSinceEpoch());
        if (!seed.exec())
            return fail(seed.lastError().text());
    }
    return true;
}

QStringList SchoolYearRepository::years(QString *error)
{
    QStringList result;
    if (!open(error))
        return result;

    QSqlQuery query(QSqlDatabase::database(m_connectionName, false));
    if (!query.exec(QStringLiteral("SELECT label FROM school_years ORDER BY start_year"))) {
        if (error)
            *error = query.lastError().text();
        return result;
    }
    while (query.next())
        result.append(query.value(0).toString());
    return result;
}

bool SchoolYearRepository::create(int startYear, QString *createdLabel, QString *error)
{
    if (startYear < 2000 || startYear > 2099) {
        if (error)
            *error = QStringLiteral("El año debe estar entre 2000 y 2099.");
        return false;
    }
    if (!open(error))
        return false;

    const QString label = QStringLiteral("%1-%2").arg(startYear).arg(startYear + 1);
    QSqlQuery query(QSqlDatabase::database(m_connectionName, false));
    query.prepare(QStringLiteral(
        "INSERT INTO school_years (start_year, end_year, label, created_at) VALUES (?, ?, ?, ?)"));
    query.addBindValue(startYear);
    query.addBindValue(startYear + 1);
    query.addBindValue(label);
    query.addBindValue(QDateTime::currentSecsSinceEpoch());
    if (!query.exec()) {
        if (error) {
            *error = query.lastError().text().contains(QStringLiteral("UNIQUE"), Qt::CaseInsensitive)
                ? QStringLiteral("Ese año escolar ya existe.")
                : query.lastError().text();
        }
        return false;
    }
    if (createdLabel)
        *createdLabel = label;
    return true;
}
