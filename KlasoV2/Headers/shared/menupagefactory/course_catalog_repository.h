#ifndef COURSE_CATALOG_REPOSITORY_H
#define COURSE_CATALOG_REPOSITORY_H

#include <QObject>
#include <QString>
#include <QVector>

class CourseCatalogRepository final : public QObject
{
public:
    struct Course {
        QString course;
        QString level;
        QString teacher;
        QString status;
    };

    explicit CourseCatalogRepository(QObject *parent = nullptr,
                                     const QString &databasePath = QString());
    ~CourseCatalogRepository() override;

    CourseCatalogRepository(const CourseCatalogRepository &) = delete;
    CourseCatalogRepository &operator=(const CourseCatalogRepository &) = delete;

    QVector<Course> courses(QString *error = nullptr);
    bool addCourse(const QString &levelId, const QString &cycleId, const QString &grade,
                   const QString &teacher, QString *error = nullptr, Course *added = nullptr);

private:
    bool open(QString *error);

    QString m_databasePath;
    QString m_connectionName;
};

#endif // COURSE_CATALOG_REPOSITORY_H
