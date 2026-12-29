#ifndef SCHOOL_YEAR_REPOSITORY_H
#define SCHOOL_YEAR_REPOSITORY_H

#include <QString>
#include <QStringList>

class SchoolYearRepository
{
public:
    SchoolYearRepository();
    ~SchoolYearRepository();

    SchoolYearRepository(const SchoolYearRepository &) = delete;
    SchoolYearRepository &operator=(const SchoolYearRepository &) = delete;

    bool open(QString *error = nullptr);
    QStringList years(QString *error = nullptr);
    bool create(int startYear, QString *createdLabel = nullptr, QString *error = nullptr);

private:
    QString m_databasePath;
    QString m_connectionName;
};

#endif // SCHOOL_YEAR_REPOSITORY_H
