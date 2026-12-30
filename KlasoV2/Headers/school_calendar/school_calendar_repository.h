#ifndef SCHOOL_CALENDAR_REPOSITORY_H
#define SCHOOL_CALENDAR_REPOSITORY_H

#include <QDate>
#include <QString>
#include <QVector>

struct SchoolCalendarEvent
{
    qint64 id = 0;
    QDate date;
    QString subject;
    QString title;
    QString description;
    int reminderDays = 3;
};

// Persiste las actividades manuales en la base SQLite local de Klaso.
class SchoolCalendarRepository
{
public:
    SchoolCalendarRepository();
    ~SchoolCalendarRepository();

    SchoolCalendarRepository(const SchoolCalendarRepository &) = delete;
    SchoolCalendarRepository &operator=(const SchoolCalendarRepository &) = delete;

    bool open(QString *error = nullptr);
    QVector<SchoolCalendarEvent> events(const QString &email, const QString &schoolYear,
                                        QString *error = nullptr);
    QVector<SchoolCalendarEvent> suggestions(const QString &email, const QString &schoolYear,
                                             QString *error = nullptr);
    QVector<SchoolCalendarEvent> remindersDue(const QString &email, const QString &schoolYear,
                                              const QDate &today, QString *error = nullptr);
    bool addSuggestion(const QString &email, const QString &schoolYear,
                       const SchoolCalendarEvent &event, QString *error = nullptr);
    bool addSuggestionToAgenda(const QString &email, const QString &schoolYear,
                               qint64 suggestionId, QString *error = nullptr);
    bool addEvent(const QString &email, const QString &schoolYear,
                  const SchoolCalendarEvent &event, QString *error = nullptr);
    bool updateEvent(const QString &email, const QString &schoolYear,
                     const SchoolCalendarEvent &event, QString *error = nullptr);
    bool removeEvent(const QString &email, const QString &schoolYear,
                     qint64 eventId, QString *error = nullptr);
    bool markReminderShown(qint64 eventId, const QDate &date, QString *error = nullptr);

private:
    QString m_databasePath;
    QString m_connectionName;
};

#endif // SCHOOL_CALENDAR_REPOSITORY_H
