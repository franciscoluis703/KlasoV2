#include "course_roster_repository.h"

#include "authservice.h"

#include <QDateTime>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>

CourseRosterRepository::CourseRosterRepository()
    : m_databasePath(AuthService::defaultDatabasePath())
    , m_connectionName(QStringLiteral("klaso-course-roster-%1")
                           .arg(reinterpret_cast<quintptr>(this)))
{
}

CourseRosterRepository::~CourseRosterRepository()
{
    {
        QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
        if (db.isValid() && db.isOpen())
            db.close();
    }
    QSqlDatabase::removeDatabase(m_connectionName);
}

bool CourseRosterRepository::open(QString *error)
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
            "CREATE TABLE IF NOT EXISTS student_course_assignments_by_year ("
            " student_id INTEGER NOT NULL,"
            " school_year TEXT NOT NULL,"
            " course TEXT NOT NULL,"
            " section TEXT NOT NULL,"
            " updated_at INTEGER NOT NULL,"
            " PRIMARY KEY(student_id, school_year),"
            " FOREIGN KEY(student_id) REFERENCES users(id) ON DELETE CASCADE)")))
        return fail(query.lastError().text());

    QSqlQuery legacyCheck(db);
    legacyCheck.prepare(QStringLiteral(
        "SELECT 1 FROM sqlite_master WHERE type = 'table' AND name = 'student_course_assignments'"));
    if (!legacyCheck.exec())
        return fail(legacyCheck.lastError().text());
    if (legacyCheck.next()) {
        QSqlQuery migrate(db);
        if (!migrate.exec(QStringLiteral(
                "INSERT OR IGNORE INTO student_course_assignments_by_year "
                "(student_id, school_year, course, section, updated_at) "
                "SELECT student_id, '2026-2027', course, section, updated_at "
                "FROM student_course_assignments")))
            return fail(migrate.lastError().text());
    }
    return true;
}

QVector<CourseRosterRepository::Student> CourseRosterRepository::students(const QString &schoolYear,
                                                                          QString *error)
{
    QVector<Student> result;
    if (schoolYear.isEmpty()) {
        if (error)
            *error = QStringLiteral("Selecciona un año escolar.");
        return result;
    }
    if (!open(error))
        return result;

    QSqlQuery query(QSqlDatabase::database(m_connectionName, false));
    query.prepare(QStringLiteral(
            "SELECT u.id, COALESCE(u.account_id, ''), u.name, "
            "COALESCE(a.course, ''), COALESCE(a.section, '') "
            "FROM users AS u "
            "LEFT JOIN student_course_assignments_by_year AS a "
            "ON a.student_id = u.id AND a.school_year = ? "
            "WHERE u.role = 'student' "
            "ORDER BY u.name COLLATE NOCASE, u.id"));
    query.addBindValue(schoolYear);
    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return result;
    }

    while (query.next()) {
        result.append({query.value(0).toLongLong(), query.value(1).toString(),
                       query.value(2).toString(), query.value(3).toString(),
                       query.value(4).toString()});
    }
    return result;
}

bool CourseRosterRepository::assign(qint64 studentId, const QString &schoolYear,
                                    const QString &course,
                                    const QString &section, QString *error)
{
    if (schoolYear.isEmpty() || !courses().contains(course) || !sections().contains(section)) {
        if (error)
            *error = QStringLiteral("Selecciona un año, curso y sección válidos.");
        return false;
    }
    if (!open(error))
        return false;

    QSqlQuery query(QSqlDatabase::database(m_connectionName, false));
    query.prepare(QStringLiteral(
        "INSERT INTO student_course_assignments_by_year "
        "(student_id, school_year, course, section, updated_at) "
        "SELECT id, ?, ?, ?, ? FROM users WHERE id = ? AND role = 'student' "
        "ON CONFLICT(student_id, school_year) DO UPDATE SET "
        "course = excluded.course, section = excluded.section, updated_at = excluded.updated_at"));
    query.addBindValue(schoolYear);
    query.addBindValue(course);
    query.addBindValue(section);
    query.addBindValue(QDateTime::currentSecsSinceEpoch());
    query.addBindValue(studentId);
    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    if (query.numRowsAffected() == 0) {
        if (error)
            *error = QStringLiteral("No se encontró la cuenta del estudiante.");
        return false;
    }
    return true;
}

bool CourseRosterRepository::unassign(qint64 studentId, const QString &schoolYear, QString *error)
{
    if (schoolYear.isEmpty()) {
        if (error)
            *error = QStringLiteral("Selecciona un año escolar.");
        return false;
    }
    if (!open(error))
        return false;

    QSqlQuery query(QSqlDatabase::database(m_connectionName, false));
    query.prepare(QStringLiteral(
        "DELETE FROM student_course_assignments_by_year WHERE student_id = ? AND school_year = ?"));
    query.addBindValue(studentId);
    query.addBindValue(schoolYear);
    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    return true;
}

const QStringList &CourseRosterRepository::courses()
{
    static const QStringList values{
        QStringLiteral("Inicial"), QStringLiteral("1.º"), QStringLiteral("2.º"),
        QStringLiteral("3.º"), QStringLiteral("4.º"), QStringLiteral("5.º"),
        QStringLiteral("6.º"), QStringLiteral("7.º"), QStringLiteral("8.º"),
        QStringLiteral("9.º")};
    return values;
}

const QStringList &CourseRosterRepository::sections()
{
    static const QStringList values{QStringLiteral("A"), QStringLiteral("B"),
                                    QStringLiteral("C"), QStringLiteral("D"),
                                    QStringLiteral("E"), QStringLiteral("F")};
    return values;
}
