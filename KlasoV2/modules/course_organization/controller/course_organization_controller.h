#ifndef COURSE_ORGANIZATION_CONTROLLER_H
#define COURSE_ORGANIZATION_CONTROLLER_H

#include "course_roster_repository.h"

#include <QObject>

class QComboBox;
class QLabel;
class QLineEdit;
class QTableWidget;
class QWidget;

class CourseOrganizationController : public QObject
{
public:
    CourseOrganizationController(QWidget *page, CourseRosterRepository &repository,
                                 const QString &schoolYear);
    void setSchoolYear(const QString &schoolYear);

private:
    void refresh();
    void applyFilters();
    void assignStudent();
    void moveSelectedStudent();
    void unassignSelectedStudent();
    qint64 selectedStudentId() const;

    QWidget *m_page;
    CourseRosterRepository &m_repository;
    QString m_schoolYear;
    QComboBox *m_courseFilter = nullptr;
    QComboBox *m_sectionFilter = nullptr;
    QLineEdit *m_search = nullptr;
    QTableWidget *m_table = nullptr;
    QLabel *m_emptyState = nullptr;
    QLabel *m_registeredCount = nullptr;
    QLabel *m_assignedCount = nullptr;
    QVector<CourseRosterRepository::Student> m_students;
};

#endif // COURSE_ORGANIZATION_CONTROLLER_H
