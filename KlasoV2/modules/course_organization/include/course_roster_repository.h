#ifndef COURSE_ROSTER_REPOSITORY_H
#define COURSE_ROSTER_REPOSITORY_H

#include <QString>
#include <QStringList>
#include <QVector>

class CourseRosterRepository
{
public:
    struct Student {
        qint64 userId = 0;
        QString accountId;
        QString name;
        QString course;
        QString section;
    };

    CourseRosterRepository();
    ~CourseRosterRepository();

    CourseRosterRepository(const CourseRosterRepository &) = delete;
    CourseRosterRepository &operator=(const CourseRosterRepository &) = delete;

    bool open(QString *error = nullptr);
    QVector<Student> students(const QString &schoolYear, QString *error = nullptr);
    bool assign(qint64 studentId, const QString &schoolYear,
                const QString &course, const QString &section,
                QString *error = nullptr);
    bool unassign(qint64 studentId, const QString &schoolYear, QString *error = nullptr);

    static const QStringList &courses();
    static const QStringList &sections();

private:
    QString m_databasePath;
    QString m_connectionName;
};

#endif // COURSE_ROSTER_REPOSITORY_H
