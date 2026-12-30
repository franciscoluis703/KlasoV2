#ifndef SCHOOL_CALENDAR_WIDGET_H
#define SCHOOL_CALENDAR_WIDGET_H

#include "school_calendar_repository.h"

#include <QWidget>

class QCalendarWidget;
class QLabel;
class QTableWidget;
class QTabWidget;
class QSystemTrayIcon;
class QTimer;

// Pantalla interactiva del calendario; se construye en C++ para conservar los seis .ui
// reservados a las pantallas principales de Klaso.
class SchoolCalendarWidget : public QWidget
{
    Q_OBJECT

public:
    SchoolCalendarWidget(SchoolCalendarRepository &repository, QString userEmail,
                         QString defaultSubject, QString schoolYear,
                         bool canPublishSuggestions, QWidget *parent = nullptr);

    void setSchoolYear(const QString &schoolYear);

private slots:
    void refresh();
    void addManualEvent();
    void editSelectedEvent();
    void deleteSelectedEvent();
    void addSelectedSuggestion();
    void viewSelectedSuggestion();
    void checkReminders();

private:
    void updateCalendarMarks();
    void updateReminderBanner();
    void showRepositoryError(const QString &message);
    void editEvent(SchoolCalendarEvent event, bool isNew);

    SchoolCalendarRepository &m_repository;
    QString m_userEmail;
    QString m_defaultSubject;
    QString m_schoolYear;
    bool m_canPublishSuggestions = false;
    QVector<SchoolCalendarEvent> m_events;
    QVector<SchoolCalendarEvent> m_suggestions;
    QCalendarWidget *m_calendar = nullptr;
    QTableWidget *m_eventTable = nullptr;
    QTableWidget *m_expiredEventTable = nullptr;
    QTableWidget *m_suggestionTable = nullptr;
    QTabWidget *m_tabs = nullptr;
    QLabel *m_subtitle = nullptr;
    QLabel *m_reminderBanner = nullptr;
    QSystemTrayIcon *m_trayIcon = nullptr;
    QTimer *m_reminderTimer = nullptr;
};

#endif // SCHOOL_CALENDAR_WIDGET_H
