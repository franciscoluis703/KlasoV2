#ifndef SCHOOL_YEAR_SELECTOR_CONTROLLER_H
#define SCHOOL_YEAR_SELECTOR_CONTROLLER_H

#include "school_year_repository.h"

#include <QObject>
#include <functional>

class QComboBox;
class QPushButton;
class QWidget;

class SchoolYearSelectorController : public QObject
{
public:
    using YearChanged = std::function<void(const QString &)>;

    SchoolYearSelectorController(QWidget *roleMenu, SchoolYearRepository &repository,
                                 const QString &preferredYear,
                                 YearChanged onYearChanged);

private:
    void reloadYears(const QString &preferredYear);
    void createSchoolYear();

    QWidget *m_roleMenu;
    SchoolYearRepository &m_repository;
    QComboBox *m_selector = nullptr;
    QPushButton *m_createButton = nullptr;
    YearChanged m_onYearChanged;
};

#endif // SCHOOL_YEAR_SELECTOR_CONTROLLER_H
