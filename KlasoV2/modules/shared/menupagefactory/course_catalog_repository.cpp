#include "course_catalog_repository.h"

#include "authservice.h"

#include <QDateTime>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>

namespace {

QString levelLabel(const QString &levelId)
{
    if (levelId == QLatin1String("initial"))
        return QObject::tr("Nivel Inicial");
    if (levelId == QLatin1String("primary"))
        return QObject::tr("Nivel Primario");
    if (levelId == QLatin1String("secondary"))
        return QObject::tr("Nivel Secundario");
    return QString();
}

QString courseLabel(const QString &levelId, const QString &cycleId, const QString &grade)
{
    if (levelId == QLatin1String("initial"))
        return QObject::tr("Inicial");
    const QString cycle = cycleId == QLatin1String("first")
                              ? QObject::tr("Primer ciclo")
                              : cycleId == QLatin1String("second")
                                    ? QObject::tr("Segundo ciclo")
                                    : QString();
    return cycle.isEmpty() ? QString() : QStringLiteral("%1 · %2").arg(cycle, grade);
}

bool gradeMatchesCycle(const QString &cycleId, const QString &grade)
{
    if (cycleId == QLatin1String("first"))
        return grade == QStringLiteral("1.º") || grade == QStringLiteral("2.º")
               || grade == QStringLiteral("3.º");
    if (cycleId == QLatin1String("second"))
        return grade == QStringLiteral("4.º") || grade == QStringLiteral("5.º")
               || grade == QStringLiteral("6.º");
    return false;
}

} // namespace

CourseCatalogRepository::CourseCatalogRepository(QObject *parent, const QString &databasePath)
    : QObject(parent)
    , m_databasePath(databasePath.trimmed().isEmpty()
                         ? AuthService::defaultDatabasePath()
                         : databasePath.trimmed())
    , m_connectionName(QStringLiteral("klaso-course-catalog-%1")
                           .arg(reinterpret_cast<quintptr>(this)))
{
}

CourseCatalogRepository::~CourseCatalogRepository()
{
    {
        QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
        if (db.isValid() && db.isOpen())
            db.close();
    }
    QSqlDatabase::removeDatabase(m_connectionName);
}

bool CourseCatalogRepository::open(QString *error)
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

    QSqlQuery schema(db);
    if (!schema.exec(QStringLiteral(
            "CREATE TABLE IF NOT EXISTS course_catalog ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " level_id TEXT NOT NULL,"
            " cycle_id TEXT NOT NULL DEFAULT '',"
            " grade TEXT NOT NULL DEFAULT '',"
            " teacher TEXT NOT NULL DEFAULT '',"
            " status TEXT NOT NULL DEFAULT 'Pending',"
            " created_at INTEGER NOT NULL)")))
        return fail(schema.lastError().text());
    return true;
}

QVector<CourseCatalogRepository::Course> CourseCatalogRepository::courses(QString *error)
{
    QVector<Course> result;
    if (!open(error))
        return result;

    QSqlQuery query(QSqlDatabase::database(m_connectionName, false));
    if (!query.exec(QStringLiteral(
            "SELECT level_id, cycle_id, grade, teacher, status "
            "FROM course_catalog ORDER BY id"))) {
        if (error)
            *error = query.lastError().text();
        return result;
    }

    while (query.next()) {
        const QString levelId = query.value(0).toString();
        const QString cycleId = query.value(1).toString();
        const QString grade = query.value(2).toString();
        const QString level = levelLabel(levelId);
        const QString course = courseLabel(levelId, cycleId, grade);
        if (level.isEmpty() || course.isEmpty()
            || (levelId == QLatin1String("initial") && (!cycleId.isEmpty() || !grade.isEmpty()))
            || (levelId != QLatin1String("initial") && !gradeMatchesCycle(cycleId, grade))) {
            if (error)
                *error = QStringLiteral("El catálogo contiene un curso con nivel, ciclo o grado inválido.");
            return {};
        }
        result.append({course, level, query.value(3).toString(), query.value(4).toString()});
    }
    return result;
}

bool CourseCatalogRepository::addCourse(const QString &levelId, const QString &cycleId,
                                        const QString &grade, const QString &teacher,
                                        QString *error, Course *added)
{
    const QString cleanTeacher = teacher.trimmed();
    const bool initial = levelId == QLatin1String("initial");
    const bool validLevel = initial || levelId == QLatin1String("primary")
                            || levelId == QLatin1String("secondary");
    const bool validSelection = initial ? cycleId.isEmpty() && grade.isEmpty()
                                        : gradeMatchesCycle(cycleId, grade);
    if (!validLevel || !validSelection) {
        if (error)
            *error = QStringLiteral("Selecciona un nivel, ciclo y grado válidos.");
        return false;
    }
    if (!open(error))
        return false;

    QSqlQuery query(QSqlDatabase::database(m_connectionName, false));
    query.prepare(QStringLiteral(
        "INSERT INTO course_catalog (level_id, cycle_id, grade, teacher, status, created_at) "
        "VALUES (?, ?, ?, ?, 'Pending', ?)"));
    query.addBindValue(levelId);
    query.addBindValue(cycleId);
    query.addBindValue(grade);
    query.addBindValue(cleanTeacher);
    query.addBindValue(QDateTime::currentSecsSinceEpoch());
    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }

    if (added) {
        added->course = courseLabel(levelId, cycleId, grade);
        added->level = levelLabel(levelId);
        added->teacher = cleanTeacher.isEmpty() ? QStringLiteral("—") : cleanTeacher;
        added->status = QObject::tr("Pending");
    }
    return true;
}
