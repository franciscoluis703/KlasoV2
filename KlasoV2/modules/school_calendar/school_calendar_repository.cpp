#include "school_calendar_repository.h"

#include "authservice.h"

#include <QDateTime>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>

namespace {

bool hasColumn(QSqlDatabase &database, const QString &table, const QString &column)
{
    QSqlQuery query(database);
    if (!query.exec(QStringLiteral("PRAGMA table_info(%1)").arg(table)))
        return false;
    while (query.next())
        if (query.value(1).toString() == column)
            return true;
    return false;
}

struct AccountCalendarProfile {
    QString country;
    QString curricularArea;
    QString role;
};

bool loadAccountCalendarProfile(const QSqlDatabase &database, const QString &email,
                                AccountCalendarProfile &profile, QString *error)
{
    QSqlQuery query(database);
    query.prepare(QStringLiteral(
        "SELECT country, curricular_area, curricular_area_other, role FROM users WHERE email = ?"));
    query.addBindValue(email.trimmed().toCaseFolded());
    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    if (!query.next()) {
        if (error)
            *error = QStringLiteral("No se encontró la cuenta activa.");
        return false;
    }

    profile.country = query.value(0).toString().trimmed().toUpper();
    profile.curricularArea = query.value(1).toString().trimmed();
    if (profile.curricularArea.compare(AuthService::otherCurricularArea(),
                                       Qt::CaseInsensitive) == 0) {
        profile.curricularArea = query.value(2).toString().trimmed();
    }
    profile.curricularArea = profile.curricularArea.toCaseFolded();
    profile.role = query.value(3).toString();
    if (profile.country.size() != 2 || profile.curricularArea.isEmpty()) {
        if (error)
            *error = QStringLiteral("La cuenta debe tener país y asignatura para usar sugerencias.");
        return false;
    }
    return true;
}

} // namespace

SchoolCalendarRepository::SchoolCalendarRepository()
    : m_databasePath(AuthService::defaultDatabasePath())
    , m_connectionName(QStringLiteral("klaso-school-calendar-%1")
                           .arg(reinterpret_cast<quintptr>(this)))
{
}

SchoolCalendarRepository::~SchoolCalendarRepository()
{
    {
        QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
        if (db.isValid() && db.isOpen())
            db.close();
    }
    QSqlDatabase::removeDatabase(m_connectionName);
}

bool SchoolCalendarRepository::open(QString *error)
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
            "CREATE TABLE IF NOT EXISTS school_calendar_events ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " user_email TEXT NOT NULL, school_year TEXT NOT NULL, event_date TEXT NOT NULL,"
            " area TEXT NOT NULL DEFAULT '', subject TEXT NOT NULL DEFAULT '',"
            " title TEXT NOT NULL, description TEXT NOT NULL DEFAULT '',"
            " reminder_days INTEGER NOT NULL DEFAULT 3, last_notified_on TEXT, created_at TEXT NOT NULL,"
            " source_suggestion_id INTEGER)")))
        return fail(query.lastError().text());

    // Migra las entradas guardadas con la versión anterior, que llamaba «Área» a la asignatura.
    if (!hasColumn(db, QStringLiteral("school_calendar_events"), QStringLiteral("subject"))) {
        if (!query.exec(QStringLiteral(
                "ALTER TABLE school_calendar_events ADD COLUMN subject TEXT NOT NULL DEFAULT ''")))
            return fail(query.lastError().text());
    }
    if (hasColumn(db, QStringLiteral("school_calendar_events"), QStringLiteral("area"))) {
        if (!query.exec(QStringLiteral(
                "UPDATE school_calendar_events SET subject = area WHERE subject = ''")))
            return fail(query.lastError().text());
    }
    if (!hasColumn(db, QStringLiteral("school_calendar_events"),
                   QStringLiteral("source_suggestion_id"))) {
        if (!query.exec(QStringLiteral(
                "ALTER TABLE school_calendar_events ADD COLUMN source_suggestion_id INTEGER")))
            return fail(query.lastError().text());
    }
    if (!query.exec(QStringLiteral(
            "CREATE TABLE IF NOT EXISTS school_calendar_suggestions ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " country TEXT NOT NULL, curricular_area TEXT NOT NULL, school_year TEXT NOT NULL,"
            " event_date TEXT NOT NULL, subject TEXT NOT NULL, title TEXT NOT NULL,"
            " description TEXT NOT NULL, reminder_days INTEGER NOT NULL DEFAULT 3,"
            " created_at TEXT NOT NULL)")))
        return fail(query.lastError().text());
    if (!query.exec(QStringLiteral(
            "CREATE INDEX IF NOT EXISTS idx_school_calendar_user_date "
            "ON school_calendar_events(user_email, school_year, event_date)")))
        return fail(query.lastError().text());
    if (!query.exec(QStringLiteral(
            "CREATE UNIQUE INDEX IF NOT EXISTS idx_school_calendar_suggestion_copy "
            "ON school_calendar_events(user_email, school_year, source_suggestion_id) "
            "WHERE source_suggestion_id IS NOT NULL")))
        return fail(query.lastError().text());
    if (!query.exec(QStringLiteral(
            "CREATE INDEX IF NOT EXISTS idx_school_calendar_suggestion_filter "
            "ON school_calendar_suggestions(country, curricular_area, school_year, event_date)")))
        return fail(query.lastError().text());

    if (!db.transaction())
        return fail(db.lastError().text());

    const QString expirationDate = QDate::currentDate().addMonths(-12).toString(Qt::ISODate);
    QSqlQuery purgeEvents(db);
    purgeEvents.prepare(QStringLiteral("DELETE FROM school_calendar_events WHERE event_date <= ?"));
    purgeEvents.addBindValue(expirationDate);
    if (!purgeEvents.exec()) {
        const QString message = purgeEvents.lastError().text();
        db.rollback();
        return fail(message);
    }

    QSqlQuery purgeSuggestions(db);
    purgeSuggestions.prepare(QStringLiteral(
        "DELETE FROM school_calendar_suggestions WHERE event_date <= ?"));
    purgeSuggestions.addBindValue(expirationDate);
    if (!purgeSuggestions.exec()) {
        const QString message = purgeSuggestions.lastError().text();
        db.rollback();
        return fail(message);
    }
    if (!db.commit()) {
        const QString message = db.lastError().text();
        db.rollback();
        return fail(message);
    }
    return true;
}

QVector<SchoolCalendarEvent> SchoolCalendarRepository::events(const QString &email,
                                                               const QString &schoolYear,
                                                               QString *error)
{
    QVector<SchoolCalendarEvent> result;
    if (email.trimmed().isEmpty() || !open(error))
        return result;

    QSqlQuery query(QSqlDatabase::database(m_connectionName, false));
    query.prepare(QStringLiteral(
        "SELECT id, event_date, subject, title, description, reminder_days "
        "FROM school_calendar_events WHERE user_email = ? AND school_year = ? "
        "ORDER BY event_date, title"));
    query.addBindValue(email.trimmed().toCaseFolded());
    query.addBindValue(schoolYear);
    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return result;
    }
    while (query.next()) {
        SchoolCalendarEvent event;
        event.id = query.value(0).toLongLong();
        event.date = QDate::fromString(query.value(1).toString(), Qt::ISODate);
        event.subject = query.value(2).toString();
        event.title = query.value(3).toString();
        event.description = query.value(4).toString();
        event.reminderDays = query.value(5).toInt();
        result.append(event);
    }
    return result;
}

QVector<SchoolCalendarEvent> SchoolCalendarRepository::suggestions(const QString &email,
                                                                    const QString &schoolYear,
                                                                    QString *error)
{
    QVector<SchoolCalendarEvent> result;
    if (email.trimmed().isEmpty() || schoolYear.trimmed().isEmpty())
        return result;
    if (!open(error))
        return result;

    AccountCalendarProfile profile;
    const QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
    if (!loadAccountCalendarProfile(db, email, profile, error))
        return result;

    QSqlQuery query(db);
    query.prepare(QStringLiteral(
        "SELECT s.id, s.event_date, s.subject, s.title, s.description, s.reminder_days "
        "FROM school_calendar_suggestions s "
        "WHERE s.country = ? AND s.curricular_area = ? AND s.school_year = ? "
        "AND s.event_date >= ? "
        "AND NOT EXISTS (SELECT 1 FROM school_calendar_events e "
        "WHERE e.user_email = ? AND e.school_year = s.school_year "
        "AND e.source_suggestion_id = s.id) "
        "ORDER BY s.event_date, s.subject, s.title"));
    query.addBindValue(profile.country);
    query.addBindValue(profile.curricularArea);
    query.addBindValue(schoolYear);
    query.addBindValue(QDate::currentDate().toString(Qt::ISODate));
    query.addBindValue(email.trimmed().toCaseFolded());
    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return result;
    }

    while (query.next()) {
        SchoolCalendarEvent event;
        event.id = query.value(0).toLongLong();
        event.date = QDate::fromString(query.value(1).toString(), Qt::ISODate);
        event.subject = query.value(2).toString();
        event.title = query.value(3).toString();
        event.description = query.value(4).toString();
        event.reminderDays = query.value(5).toInt();
        result.append(event);
    }
    return result;
}

QVector<SchoolCalendarEvent> SchoolCalendarRepository::remindersDue(const QString &email,
                                                                     const QString &schoolYear,
                                                                     const QDate &today,
                                                                     QString *error)
{
    QVector<SchoolCalendarEvent> result;
    if (email.trimmed().isEmpty() || !open(error))
        return result;

    QSqlQuery query(QSqlDatabase::database(m_connectionName, false));
    query.prepare(QStringLiteral(
        "SELECT id, event_date, subject, title, description, reminder_days "
        "FROM school_calendar_events WHERE user_email = ? AND school_year = ? "
        "AND event_date >= ? AND date(event_date, '-' || reminder_days || ' days') <= ? "
        "AND (last_notified_on IS NULL OR last_notified_on <> ?) "
        "ORDER BY event_date, title"));
    query.addBindValue(email.trimmed().toCaseFolded());
    query.addBindValue(schoolYear);
    query.addBindValue(today.toString(Qt::ISODate));
    query.addBindValue(today.toString(Qt::ISODate));
    query.addBindValue(today.toString(Qt::ISODate));
    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return result;
    }
    while (query.next()) {
        SchoolCalendarEvent event;
        event.id = query.value(0).toLongLong();
        event.date = QDate::fromString(query.value(1).toString(), Qt::ISODate);
        event.subject = query.value(2).toString();
        event.title = query.value(3).toString();
        event.description = query.value(4).toString();
        event.reminderDays = query.value(5).toInt();
        result.append(event);
    }
    return result;
}

bool SchoolCalendarRepository::addSuggestion(const QString &email, const QString &schoolYear,
                                               const SchoolCalendarEvent &event, QString *error)
{
    if (email.trimmed().isEmpty() || schoolYear.trimmed().isEmpty()) {
        if (error)
            *error = QStringLiteral("No hay una cuenta activa o un año escolar seleccionado.");
        return false;
    }
    if (!event.date.isValid() || event.subject.trimmed().isEmpty()
        || event.title.trimmed().isEmpty() || event.description.trimmed().isEmpty()) {
        if (error)
            *error = QStringLiteral("La fecha, la asignatura, la actividad y la descripción son obligatorias.");
        return false;
    }
    if (!open(error))
        return false;

    AccountCalendarProfile profile;
    QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
    if (!loadAccountCalendarProfile(db, email, profile, error))
        return false;
    if (profile.role != QLatin1String("teacher") && profile.role != QLatin1String("coordinator")) {
        if (error)
            *error = QStringLiteral("Solo docentes y coordinadores pueden publicar sugerencias.");
        return false;
    }

    if (!db.transaction()) {
        if (error)
            *error = db.lastError().text();
        return false;
    }

    const QString normalizedEmail = email.trimmed().toCaseFolded();
    const QString normalizedYear = schoolYear.trimmed();
    const QString createdAt = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    const int reminderDays = qBound(0, event.reminderDays, 90);
    QSqlQuery suggestionQuery(db);
    suggestionQuery.prepare(QStringLiteral(
        "INSERT INTO school_calendar_suggestions "
        "(country, curricular_area, school_year, event_date, subject, title, description, reminder_days, created_at) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    suggestionQuery.addBindValue(profile.country);
    suggestionQuery.addBindValue(event.subject.trimmed().toCaseFolded());
    suggestionQuery.addBindValue(normalizedYear);
    suggestionQuery.addBindValue(event.date.toString(Qt::ISODate));
    suggestionQuery.addBindValue(event.subject.trimmed());
    suggestionQuery.addBindValue(event.title.trimmed());
    suggestionQuery.addBindValue(event.description.trimmed());
    suggestionQuery.addBindValue(reminderDays);
    suggestionQuery.addBindValue(createdAt);
    if (!suggestionQuery.exec()) {
        const QString message = suggestionQuery.lastError().text();
        db.rollback();
        if (error)
            *error = message;
        return false;
    }

    const qint64 suggestionId = suggestionQuery.lastInsertId().toLongLong();
    suggestionQuery.finish();
    QSqlQuery personalCopyQuery(db);
    personalCopyQuery.prepare(QStringLiteral(
        "INSERT INTO school_calendar_events "
        "(user_email, school_year, event_date, area, subject, title, description, reminder_days, "
        "source_suggestion_id, created_at) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    personalCopyQuery.addBindValue(normalizedEmail);
    personalCopyQuery.addBindValue(normalizedYear);
    personalCopyQuery.addBindValue(event.date.toString(Qt::ISODate));
    personalCopyQuery.addBindValue(event.subject.trimmed());
    personalCopyQuery.addBindValue(event.subject.trimmed());
    personalCopyQuery.addBindValue(event.title.trimmed());
    personalCopyQuery.addBindValue(event.description.trimmed());
    personalCopyQuery.addBindValue(reminderDays);
    personalCopyQuery.addBindValue(suggestionId);
    personalCopyQuery.addBindValue(createdAt);
    if (!personalCopyQuery.exec()) {
        const QString message = personalCopyQuery.lastError().text();
        db.rollback();
        if (error)
            *error = message;
        return false;
    }
    if (!db.commit()) {
        const QString message = db.lastError().text();
        db.rollback();
        if (error)
            *error = message;
        return false;
    }
    return true;
}

bool SchoolCalendarRepository::addSuggestionToAgenda(const QString &email, const QString &schoolYear,
                                                       qint64 suggestionId, QString *error)
{
    const QString normalizedEmail = email.trimmed().toCaseFolded();
    const QString normalizedYear = schoolYear.trimmed();
    if (normalizedEmail.isEmpty() || normalizedYear.isEmpty()) {
        if (error)
            *error = QStringLiteral("No hay una cuenta activa o un año escolar seleccionado.");
        return false;
    }
    if (!open(error))
        return false;

    AccountCalendarProfile profile;
    const QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
    if (!loadAccountCalendarProfile(db, normalizedEmail, profile, error))
        return false;

    QSqlQuery query(db);
    query.prepare(QStringLiteral(
        "INSERT INTO school_calendar_events "
        "(user_email, school_year, event_date, area, subject, title, description, reminder_days, "
        "source_suggestion_id, created_at) "
        "SELECT ?, s.school_year, s.event_date, s.subject, s.subject, s.title, s.description, "
        "s.reminder_days, s.id, ? FROM school_calendar_suggestions s "
        "WHERE s.id = ? AND s.country = ? AND s.curricular_area = ? AND s.school_year = ? "
        "AND NOT EXISTS (SELECT 1 FROM school_calendar_events e "
        "WHERE e.user_email = ? AND e.school_year = s.school_year "
        "AND e.source_suggestion_id = s.id)"));
    query.addBindValue(normalizedEmail);
    query.addBindValue(QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    query.addBindValue(suggestionId);
    query.addBindValue(profile.country);
    query.addBindValue(profile.curricularArea);
    query.addBindValue(normalizedYear);
    query.addBindValue(normalizedEmail);
    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    if (query.numRowsAffected() != 1) {
        if (error)
            *error = QStringLiteral("La sugerencia ya está en tu agenda o no coincide con tu país, área y año escolar.");
        return false;
    }
    return true;
}

bool SchoolCalendarRepository::addEvent(const QString &email, const QString &schoolYear,
                                         const SchoolCalendarEvent &event, QString *error)
{
    if (email.trimmed().isEmpty()) {
        if (error)
            *error = QStringLiteral("No hay una cuenta activa para guardar la actividad.");
        return false;
    }
    if (!event.date.isValid() || event.subject.trimmed().isEmpty()
        || event.title.trimmed().isEmpty() || event.description.trimmed().isEmpty()) {
        if (error)
            *error = QStringLiteral("La fecha, la asignatura, la actividad y la descripción son obligatorias.");
        return false;
    }
    if (!open(error))
        return false;

    QSqlQuery query(QSqlDatabase::database(m_connectionName, false));
    query.prepare(QStringLiteral(
        "INSERT INTO school_calendar_events "
        "(user_email, school_year, event_date, area, subject, title, description, reminder_days, created_at) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    query.addBindValue(email.trimmed().toCaseFolded());
    query.addBindValue(schoolYear);
    query.addBindValue(event.date.toString(Qt::ISODate));
    query.addBindValue(event.subject.trimmed()); // Conserva compatibilidad con el campo anterior.
    query.addBindValue(event.subject.trimmed());
    query.addBindValue(event.title.trimmed());
    query.addBindValue(event.description.trimmed());
    query.addBindValue(qBound(0, event.reminderDays, 90));
    query.addBindValue(QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    return true;
}

bool SchoolCalendarRepository::updateEvent(const QString &email, const QString &schoolYear,
                                            const SchoolCalendarEvent &event, QString *error)
{
    if (!event.date.isValid() || event.subject.trimmed().isEmpty()
        || event.title.trimmed().isEmpty() || event.description.trimmed().isEmpty()) {
        if (error)
            *error = QStringLiteral("La fecha, la asignatura, la actividad y la descripción son obligatorias.");
        return false;
    }
    if (!open(error))
        return false;

    QSqlQuery query(QSqlDatabase::database(m_connectionName, false));
    query.prepare(QStringLiteral(
        "UPDATE school_calendar_events SET event_date = ?, area = ?, subject = ?, title = ?, "
        "description = ?, reminder_days = ? WHERE id = ? AND user_email = ? AND school_year = ?"));
    query.addBindValue(event.date.toString(Qt::ISODate));
    query.addBindValue(event.subject.trimmed()); // Conserva compatibilidad con el campo anterior.
    query.addBindValue(event.subject.trimmed());
    query.addBindValue(event.title.trimmed());
    query.addBindValue(event.description.trimmed());
    query.addBindValue(qBound(0, event.reminderDays, 90));
    query.addBindValue(event.id);
    query.addBindValue(email.trimmed().toCaseFolded());
    query.addBindValue(schoolYear);
    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    return query.numRowsAffected() > 0;
}

bool SchoolCalendarRepository::removeEvent(const QString &email, const QString &schoolYear,
                                             qint64 eventId, QString *error)
{
    if (!open(error))
        return false;
    QSqlQuery query(QSqlDatabase::database(m_connectionName, false));
    query.prepare(QStringLiteral(
        "DELETE FROM school_calendar_events WHERE id = ? AND user_email = ? AND school_year = ?"));
    query.addBindValue(eventId);
    query.addBindValue(email.trimmed().toCaseFolded());
    query.addBindValue(schoolYear);
    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    return query.numRowsAffected() > 0;
}

bool SchoolCalendarRepository::markReminderShown(qint64 eventId, const QDate &date, QString *error)
{
    if (!open(error))
        return false;
    QSqlQuery query(QSqlDatabase::database(m_connectionName, false));
    query.prepare(QStringLiteral(
        "UPDATE school_calendar_events SET last_notified_on = ? WHERE id = ?"));
    query.addBindValue(date.toString(Qt::ISODate));
    query.addBindValue(eventId);
    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    return true;
}
