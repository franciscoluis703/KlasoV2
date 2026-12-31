#include "school_calendar_widget.h"

#include "authservice.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QCalendarWidget>
#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFont>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QStringList>
#include <QSystemTrayIcon>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTabWidget>
#include <QTextCharFormat>
#include <QTextEdit>
#include <QTimer>
#include <QVBoxLayout>

#include <utility>

namespace {

QString reminderText(int days)
{
    if (days == 0)
        return QObject::tr("El mismo día");
    if (days == 1)
        return QObject::tr("1 día antes");
    return QObject::tr("%1 días antes").arg(days);
}

} // namespace

SchoolCalendarWidget::SchoolCalendarWidget(SchoolCalendarRepository &repository, QString userEmail,
                                           QString defaultSubject, QString schoolYear,
                                           bool canPublishSuggestions, QWidget *parent)
    : QWidget(parent)
    , m_repository(repository)
    , m_userEmail(std::move(userEmail))
    , m_defaultSubject(std::move(defaultSubject))
    , m_schoolYear(std::move(schoolYear))
    , m_canPublishSuggestions(canPublishSuggestions)
{
    setObjectName(QStringLiteral("schoolCalendarWidget"));
    setStyleSheet(QStringLiteral(
        "QWidget#schoolCalendarWidget { background: #F8FAFC; color: #0F172A; }"
        "QLabel#calendarTitle { font-size: 22px; font-weight: 700; color: #0F172A; }"
        "QLabel#calendarSubtitle { color: #64748B; }"
        "QLabel#reminderBanner { background: #ECFDF5; color: #166534; border: 1px solid #BBF7D0; "
        "border-radius: 8px; padding: 9px 12px; }"
        "QPushButton { background: white; border: 1px solid #CBD5E1; border-radius: 7px; "
        "padding: 8px 13px; color: #1E293B; }"
        "QPushButton:hover { background: #3C7E44; border-color: #3C7E44; color: white; }"
        "QPushButton#primaryCalendarButton { background: #15803D; color: white; border: none; font-weight: 600; }"
        "QPushButton#primaryCalendarButton:hover { background: #3C7E44; color: white; }"
        "QCalendarWidget { background: white; border: 1px solid #E2E8F0; border-radius: 8px; }"
        "QCalendarWidget QToolButton { color: #1E293B; font-weight: 600; }"
        "QCalendarWidget QAbstractItemView:enabled { selection-background-color: #DCFCE7; "
        "selection-color: #14532D; }"
        "QTableWidget { background: white; border: 1px solid #E2E8F0; border-radius: 8px; "
        "gridline-color: #F1F5F9; }"
        "QHeaderView::section { background: #F1F5F9; color: #475569; font-weight: 600; "
        "border: none; padding: 8px; }"));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(18, 16, 18, 16);
    root->setSpacing(12);

    auto *heading = new QHBoxLayout;
    auto *titleColumn = new QVBoxLayout;
    auto *title = new QLabel(tr("Calendario escolar"), this);
    title->setObjectName(QStringLiteral("calendarTitle"));
    m_subtitle = new QLabel(tr("Sugerencias filtradas por país, asignatura y año escolar %1")
                                .arg(m_schoolYear), this);
    m_subtitle->setObjectName(QStringLiteral("calendarSubtitle"));
    titleColumn->addWidget(title);
    titleColumn->addWidget(m_subtitle);
    heading->addLayout(titleColumn, 1);

    auto *addButton = new QPushButton(tr("Crear actividad"), this);
    heading->addWidget(addButton);
    root->addLayout(heading);

    m_reminderBanner = new QLabel(this);
    m_reminderBanner->setObjectName(QStringLiteral("reminderBanner"));
    m_reminderBanner->setWordWrap(true);
    root->addWidget(m_reminderBanner);

    auto *body = new QHBoxLayout;
    body->setSpacing(14);
    m_calendar = new QCalendarWidget(this);
    m_calendar->setGridVisible(true);
    m_calendar->setFirstDayOfWeek(Qt::Monday);
    m_calendar->setMinimumWidth(340);
    body->addWidget(m_calendar, 1);

    auto *activities = new QVBoxLayout;
    m_tabs = new QTabWidget(this);

    auto *suggestionsPage = new QWidget(m_tabs);
    auto *suggestionsLayout = new QVBoxLayout(suggestionsPage);
    m_suggestionTable = new QTableWidget(suggestionsPage);
    m_suggestionTable->setColumnCount(5);
    m_suggestionTable->setHorizontalHeaderLabels(
        {tr("Fecha"), tr("Asignatura"), tr("Actividad"), tr("Descripción"), tr("Avisarme")});
    m_suggestionTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_suggestionTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_suggestionTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_suggestionTable->verticalHeader()->hide();
    for (int column = 0; column < 4; ++column)
        m_suggestionTable->horizontalHeader()->setSectionResizeMode(column, QHeaderView::ResizeToContents);
    m_suggestionTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_suggestionTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    suggestionsLayout->addWidget(m_suggestionTable, 1);
    auto *suggestionActions = new QHBoxLayout;
    suggestionActions->addStretch();
    auto *viewSuggestionButton = new QPushButton(tr("Ver la actividad"), suggestionsPage);
    viewSuggestionButton->setObjectName(QStringLiteral("viewSuggestionButton"));
    viewSuggestionButton->setVisible(false);
    suggestionActions->addWidget(viewSuggestionButton);
    auto *addSuggestionButton = new QPushButton(tr("Agregar a mi agenda"), suggestionsPage);
    suggestionActions->addWidget(addSuggestionButton);
    suggestionsLayout->addLayout(suggestionActions);
    m_tabs->addTab(suggestionsPage, tr("Sugerencias para ti"));

    auto *agendaPage = new QWidget(m_tabs);
    auto *agendaLayout = new QVBoxLayout(agendaPage);
    m_eventTable = new QTableWidget(agendaPage);
    m_eventTable->setColumnCount(5);
    m_eventTable->setHorizontalHeaderLabels(
        {tr("Fecha"), tr("Asignatura"), tr("Actividad"), tr("Descripción"), tr("Avisarme")});
    m_eventTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_eventTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_eventTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_eventTable->verticalHeader()->hide();
    for (int column = 0; column < 4; ++column)
        m_eventTable->horizontalHeader()->setSectionResizeMode(column, QHeaderView::ResizeToContents);
    m_eventTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_eventTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    agendaLayout->addWidget(m_eventTable, 1);

    auto *eventActions = new QHBoxLayout;
    eventActions->addStretch();
    auto *editButton = new QPushButton(tr("Editar"), this);
    auto *deleteButton = new QPushButton(tr("Eliminar"), this);
    eventActions->addWidget(editButton);
    eventActions->addWidget(deleteButton);
    agendaLayout->addLayout(eventActions);
    m_tabs->addTab(agendaPage, tr("Mi agenda"));

    auto *expiredPage = new QWidget(m_tabs);
    auto *expiredLayout = new QVBoxLayout(expiredPage);
    m_expiredEventTable = new QTableWidget(expiredPage);
    m_expiredEventTable->setColumnCount(5);
    m_expiredEventTable->setHorizontalHeaderLabels(
        {tr("Fecha"), tr("Asignatura"), tr("Actividad"), tr("Descripción"), tr("Avisarme")});
    m_expiredEventTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_expiredEventTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_expiredEventTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_expiredEventTable->verticalHeader()->hide();
    for (int column = 0; column < 4; ++column)
        m_expiredEventTable->horizontalHeader()->setSectionResizeMode(column, QHeaderView::ResizeToContents);
    m_expiredEventTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_expiredEventTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    expiredLayout->addWidget(m_expiredEventTable, 1);
    m_tabs->addTab(expiredPage, tr("Vencidas"));

    activities->addWidget(m_tabs, 1);
    body->addLayout(activities, 2);
    root->addLayout(body, 1);

    connect(addButton, &QPushButton::clicked, this, &SchoolCalendarWidget::addManualEvent);
    connect(addSuggestionButton, &QPushButton::clicked,
            this, &SchoolCalendarWidget::addSelectedSuggestion);
    connect(viewSuggestionButton, &QPushButton::clicked,
            this, &SchoolCalendarWidget::viewSelectedSuggestion);
    connect(m_suggestionTable, &QTableWidget::itemSelectionChanged, this,
            [this, viewSuggestionButton] {
                const int row = m_suggestionTable->currentRow();
                const QTableWidgetItem *item =
                    row >= 0 ? m_suggestionTable->item(row, 0) : nullptr;
                viewSuggestionButton->setVisible(item && item->data(Qt::UserRole).isValid());
            });
    connect(editButton, &QPushButton::clicked, this, &SchoolCalendarWidget::editSelectedEvent);
    connect(deleteButton, &QPushButton::clicked, this, &SchoolCalendarWidget::deleteSelectedEvent);
    connect(m_calendar, &QCalendarWidget::clicked, this, [this] { refresh(); });
    connect(m_calendar, &QCalendarWidget::currentPageChanged, this,
            [this](int, int) { refresh(); });
    connect(m_tabs, &QTabWidget::currentChanged, this, [this](int index) {
        if (index == 0)
            refresh();
    });
    connect(m_eventTable, &QTableWidget::cellDoubleClicked, this,
            [this](int, int) { editSelectedEvent(); });
    connect(m_suggestionTable, &QTableWidget::cellDoubleClicked, this,
            [this](int, int) { viewSelectedSuggestion(); });

    m_trayIcon = new QSystemTrayIcon(QApplication::windowIcon(), this);
    m_trayIcon->setToolTip(tr("Avisos del calendario escolar de Klaso"));
    if (QSystemTrayIcon::isSystemTrayAvailable())
        m_trayIcon->show();
    m_reminderTimer = new QTimer(this);
    m_reminderTimer->setInterval(60 * 1000);
    connect(m_reminderTimer, &QTimer::timeout, this, &SchoolCalendarWidget::checkReminders);
    m_reminderTimer->start();

    refresh();
    checkReminders();
}

void SchoolCalendarWidget::setSchoolYear(const QString &schoolYear)
{
    if (schoolYear.isEmpty() || m_schoolYear == schoolYear)
        return;
    m_schoolYear = schoolYear;
    m_subtitle->setText(tr("Sugerencias filtradas por país, asignatura y año escolar %1")
                            .arg(m_schoolYear));
    refresh();
    checkReminders();
}

void SchoolCalendarWidget::refresh()
{
    QString error;
    m_events = m_repository.events(m_userEmail, m_schoolYear, &error);
    if (!error.isEmpty()) {
        showRepositoryError(error);
        return;
    }
    QString suggestionsError;
    m_suggestions = m_repository.suggestions(m_userEmail, m_schoolYear, &suggestionsError);
    if (!suggestionsError.isEmpty())
        showRepositoryError(suggestionsError);

    updateCalendarMarks();
    m_eventTable->setRowCount(0);
    for (const SchoolCalendarEvent &event : std::as_const(m_events)) {
        const int row = m_eventTable->rowCount();
        m_eventTable->insertRow(row);
        const QList<QString> values{event.date.toString(QStringLiteral("dd/MM/yyyy")), event.subject,
                                    event.title, event.description, reminderText(event.reminderDays)};
        for (int column = 0; column < values.size(); ++column) {
            auto *item = new QTableWidgetItem(values.at(column));
            item->setData(Qt::UserRole, event.id);
            item->setToolTip(values.at(column));
            m_eventTable->setItem(row, column, item);
        }
        m_eventTable->setRowHeight(row, 36);
    }
    if (m_eventTable->rowCount() == 0) {
        m_eventTable->setRowCount(1);
        auto *empty = new QTableWidgetItem(tr("No hay actividades registradas en tu agenda."));
        empty->setForeground(QColor(QStringLiteral("#64748B")));
        m_eventTable->setItem(0, 0, empty);
        m_eventTable->setSpan(0, 0, 1, m_eventTable->columnCount());
    }

    m_expiredEventTable->setRowCount(0);
    for (const SchoolCalendarEvent &event : std::as_const(m_events)) {
        if (event.date >= QDate::currentDate())
            continue;
        const int row = m_expiredEventTable->rowCount();
        m_expiredEventTable->insertRow(row);
        const QList<QString> values{event.date.toString(QStringLiteral("dd/MM/yyyy")), event.subject,
                                    event.title, event.description, reminderText(event.reminderDays)};
        for (int column = 0; column < values.size(); ++column) {
            auto *item = new QTableWidgetItem(values.at(column));
            item->setData(Qt::UserRole, event.id);
            item->setToolTip(values.at(column));
            m_expiredEventTable->setItem(row, column, item);
        }
        m_expiredEventTable->setRowHeight(row, 36);
    }
    if (m_expiredEventTable->rowCount() == 0) {
        m_expiredEventTable->setRowCount(1);
        auto *empty = new QTableWidgetItem(tr("No tienes actividades vencidas."));
        empty->setForeground(QColor(QStringLiteral("#64748B")));
        m_expiredEventTable->setItem(0, 0, empty);
        m_expiredEventTable->setSpan(0, 0, 1, m_expiredEventTable->columnCount());
    }

    m_suggestionTable->setRowCount(0);
    for (const SchoolCalendarEvent &suggestion : std::as_const(m_suggestions)) {
        const int row = m_suggestionTable->rowCount();
        m_suggestionTable->insertRow(row);
        const QList<QString> values{suggestion.date.toString(QStringLiteral("dd/MM/yyyy")), suggestion.subject,
                                    suggestion.title, suggestion.description,
                                    reminderText(suggestion.reminderDays)};
        for (int column = 0; column < values.size(); ++column) {
            auto *item = new QTableWidgetItem(values.at(column));
            item->setData(Qt::UserRole, suggestion.id);
            item->setToolTip(values.at(column));
            m_suggestionTable->setItem(row, column, item);
        }
        m_suggestionTable->setRowHeight(row, 36);
    }
    if (m_suggestionTable->rowCount() == 0) {
        m_suggestionTable->setRowCount(1);
        auto *empty = new QTableWidgetItem(tr("No hay sugerencias para este año escolar."));
        empty->setForeground(QColor(QStringLiteral("#64748B")));
        m_suggestionTable->setItem(0, 0, empty);
        m_suggestionTable->setSpan(0, 0, 1, m_suggestionTable->columnCount());
    }
}

void SchoolCalendarWidget::updateCalendarMarks()
{
    m_calendar->setDateTextFormat(QDate(), QTextCharFormat());
    QTextCharFormat eventFormat;
    eventFormat.setBackground(QColor(QStringLiteral("#DCFCE7")));
    eventFormat.setForeground(QColor(QStringLiteral("#14532D")));
    eventFormat.setFontWeight(QFont::DemiBold);
    for (const SchoolCalendarEvent &event : std::as_const(m_events))
        m_calendar->setDateTextFormat(event.date, eventFormat);
    for (const SchoolCalendarEvent &suggestion : std::as_const(m_suggestions))
        m_calendar->setDateTextFormat(suggestion.date, eventFormat);
}

void SchoolCalendarWidget::updateReminderBanner()
{
    QVector<SchoolCalendarEvent> due;
    const QDate today = QDate::currentDate();
    for (const SchoolCalendarEvent &event : std::as_const(m_events)) {
        if (event.date >= today && event.date.addDays(-event.reminderDays) <= today)
            due.append(event);
    }
    if (due.isEmpty()) {
        m_reminderBanner->setText(tr("No tienes avisos próximos."));
        m_reminderBanner->setStyleSheet(QStringLiteral(
            "background: #F1F5F9; color: #475569; border: 1px solid #E2E8F0; "
            "border-radius: 8px; padding: 9px 12px;"));
        return;
    }
    QStringList titles;
    for (int i = 0; i < qMin(due.size(), 3); ++i)
        titles.append(QStringLiteral("%1 · %2 (%3)").arg(due.at(i).subject, due.at(i).title,
            due.at(i).date.toString(QStringLiteral("dd/MM"))));
    const QString suffix = due.size() > 3 ? tr(" y %1 más").arg(due.size() - 3) : QString();
    m_reminderBanner->setText(tr("Aviso: %1 actividad(es) próxima(s): %2%3")
                                  .arg(due.size()).arg(titles.join(QStringLiteral(" · ")), suffix));
    m_reminderBanner->setStyleSheet(QStringLiteral(
        "background: #FEF3C7; color: #92400E; border: 1px solid #FDE68A; "
        "border-radius: 8px; padding: 9px 12px;"));
}

void SchoolCalendarWidget::showRepositoryError(const QString &message)
{
    if (m_reminderBanner)
        m_reminderBanner->setText(tr("No se pudo acceder al calendario: %1").arg(message));
}

void SchoolCalendarWidget::addManualEvent()
{
    SchoolCalendarEvent event;
    event.date = m_calendar->selectedDate();
    event.reminderDays = 3;
    editEvent(event, true);
}

void SchoolCalendarWidget::addSelectedSuggestion()
{
    const int row = m_suggestionTable->currentRow();
    const QTableWidgetItem *item = row >= 0 ? m_suggestionTable->item(row, 0) : nullptr;
    if (!item || !item->data(Qt::UserRole).isValid())
        return;
    const qint64 id = item->data(Qt::UserRole).toLongLong();
    QDate date;
    for (const SchoolCalendarEvent &suggestion : std::as_const(m_suggestions)) {
        if (suggestion.id == id) {
            date = suggestion.date;
            break;
        }
    }

    QString error;
    if (!m_repository.addSuggestionToAgenda(m_userEmail, m_schoolYear, id, &error)) {
        showRepositoryError(error);
        return;
    }
    if (date.isValid())
        m_calendar->setSelectedDate(date);
    m_tabs->setCurrentIndex(1);
    refresh();
}

void SchoolCalendarWidget::viewSelectedSuggestion()
{
    const int row = m_suggestionTable->currentRow();
    const QTableWidgetItem *item = row >= 0 ? m_suggestionTable->item(row, 0) : nullptr;
    if (!item || !item->data(Qt::UserRole).isValid())
        return;
    const qint64 id = item->data(Qt::UserRole).toLongLong();
    for (const SchoolCalendarEvent &suggestion : std::as_const(m_suggestions)) {
        if (suggestion.id != id)
            continue;
        const QString details = tr(
            "Fecha: %1\nAsignatura: %2\nActividad: %3\n\nDescripción:\n%4\n\nAvisarme: %5")
                                    .arg(suggestion.date.toString(QStringLiteral("dd/MM/yyyy")),
                                         suggestion.subject, suggestion.title,
                                         suggestion.description,
                                         reminderText(suggestion.reminderDays));
        QMessageBox::information(this, tr("Actividad sugerida"), details);
        return;
    }
}

void SchoolCalendarWidget::editSelectedEvent()
{
    const int row = m_eventTable->currentRow();
    if (row < 0 || row >= m_eventTable->rowCount())
        return;
    const QTableWidgetItem *item = m_eventTable->item(row, 0);
    if (!item || !item->data(Qt::UserRole).isValid())
        return;
    const qint64 id = item->data(Qt::UserRole).toLongLong();
    for (const SchoolCalendarEvent &event : std::as_const(m_events)) {
        if (event.id == id) {
            editEvent(event, false);
            return;
        }
    }
}

void SchoolCalendarWidget::deleteSelectedEvent()
{
    const int row = m_eventTable->currentRow();
    const QTableWidgetItem *item = row >= 0 ? m_eventTable->item(row, 0) : nullptr;
    if (!item || !item->data(Qt::UserRole).isValid())
        return;
    const qint64 id = item->data(Qt::UserRole).toLongLong();
    if (QMessageBox::question(this, tr("Eliminar actividad"),
                              tr("¿Quieres eliminar esta actividad del calendario?"))
        != QMessageBox::Yes)
        return;
    QString error;
    if (!m_repository.removeEvent(m_userEmail, m_schoolYear, id, &error)) {
        showRepositoryError(error);
        return;
    }
    refresh();
}

void SchoolCalendarWidget::editEvent(SchoolCalendarEvent event, bool isNew)
{
    QDialog dialog(this);
    dialog.setWindowTitle(isNew ? tr("Agregar actividad a mi agenda")
                                : tr("Editar actividad de mi agenda"));
    auto *layout = new QVBoxLayout(&dialog);
    auto *form = new QFormLayout;
    auto *date = new QDateEdit(event.date.isValid() ? event.date : QDate::currentDate(), &dialog);
    date->setCalendarPopup(true);
    date->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    auto *subject = new QComboBox(&dialog);
    subject->addItems(AuthService::curricularAreas());
    subject->setPlaceholderText(tr("Selecciona una asignatura"));
    subject->setCurrentIndex(-1);
    auto *otherSubjectLabel = new QLabel(tr("Especifica la asignatura"), &dialog);
    auto *otherSubject = new QLineEdit(&dialog);
    otherSubject->setPlaceholderText(tr("Escribe tu asignatura"));

    const QString initialSubject = event.subject.trimmed().isEmpty()
                                       ? m_defaultSubject.trimmed()
                                       : event.subject.trimmed();
    const int otherOption = subject->findText(
        AuthService::otherCurricularArea(), Qt::MatchFixedString);
    const int initialOption = subject->findText(initialSubject, Qt::MatchFixedString);
    if (initialOption >= 0 && initialOption != otherOption) {
        subject->setCurrentIndex(initialOption);
    } else if (!initialSubject.isEmpty()) {
        subject->setCurrentIndex(otherOption);
        if (initialSubject.compare(AuthService::otherCurricularArea(), Qt::CaseInsensitive) != 0)
            otherSubject->setText(initialSubject);
    }

    auto updateOtherSubjectVisibility = [subject, otherSubjectLabel, otherSubject] {
        const bool showOther = subject->currentText().compare(
                                   AuthService::otherCurricularArea(), Qt::CaseInsensitive) == 0;
        otherSubjectLabel->setVisible(showOther);
        otherSubject->setVisible(showOther);
    };
    connect(subject, &QComboBox::currentTextChanged, &dialog, updateOtherSubjectVisibility);
    updateOtherSubjectVisibility();
    auto *title = new QLineEdit(event.title, &dialog);
    title->setPlaceholderText(tr("Ej.: Entrega de planificación"));
    auto *description = new QTextEdit(event.description, &dialog);
    description->setPlaceholderText(tr("Describe la actividad que debes realizar"));
    description->setMinimumHeight(90);
    auto *reminder = new QSpinBox(&dialog);
    reminder->setRange(0, 90);
    reminder->setSuffix(tr(" días antes"));
    reminder->setValue(event.reminderDays);
    form->addRow(tr("Fecha"), date);
    form->addRow(tr("Asignatura"), subject);
    form->addRow(otherSubjectLabel, otherSubject);
    form->addRow(tr("Actividad"), title);
    form->addRow(tr("Descripción"), description);
    form->addRow(tr("Avisarme"), reminder);
    layout->addLayout(form);
    QCheckBox *publishSuggestionCheck = nullptr;
    if (isNew && m_canPublishSuggestions) {
        publishSuggestionCheck = new QCheckBox(tr("Publicar como sugerencia anónima"), &dialog);
        publishSuggestionCheck->setChecked(true);
        layout->addWidget(publishSuggestionCheck);
        auto *publicationNotice = new QLabel(
            tr("Se compartirá anónimamente con usuarios del mismo país, asignatura seleccionada y "
               "año escolar. Desmárcala para mantenerla solo en tu agenda."),
            &dialog);
        publicationNotice->setWordWrap(true);
        publicationNotice->setStyleSheet(QStringLiteral("color: #475569;"));
        layout->addWidget(publicationNotice);
    }
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted)
        return;

    event.date = date->date();
    event.subject = subject->currentText().compare(
                        AuthService::otherCurricularArea(), Qt::CaseInsensitive) == 0
                        ? otherSubject->text().trimmed()
                        : subject->currentText().trimmed();
    event.title = title->text().trimmed();
    event.description = description->toPlainText().trimmed();
    event.reminderDays = reminder->value();
    const bool publishSuggestion = publishSuggestionCheck && publishSuggestionCheck->isChecked();
    QString error;
    const bool saved = isNew
        ? publishSuggestion
            ? m_repository.addSuggestion(m_userEmail, m_schoolYear, event, &error)
            : m_repository.addEvent(m_userEmail, m_schoolYear, event, &error)
        : m_repository.updateEvent(m_userEmail, m_schoolYear, event, &error);
    if (!saved) {
        QMessageBox::warning(this, tr("Calendario escolar"), error);
        return;
    }
    m_calendar->setSelectedDate(event.date);
    m_tabs->setCurrentIndex(1);
    refresh();
}

void SchoolCalendarWidget::checkReminders()
{
    updateReminderBanner();
    if (!QSystemTrayIcon::isSystemTrayAvailable())
        return;
    QString error;
    const QVector<SchoolCalendarEvent> due =
        m_repository.remindersDue(m_userEmail, m_schoolYear, QDate::currentDate(), &error);
    if (!error.isEmpty() || due.isEmpty())
        return;

    QStringList items;
    for (int i = 0; i < qMin(due.size(), 3); ++i)
        items.append(QStringLiteral("%1 · %2 · %3").arg(due.at(i).subject,
            due.at(i).date.toString(QStringLiteral("dd/MM")), due.at(i).title));
    const QString more = due.size() > 3 ? tr(" y %1 más").arg(due.size() - 3) : QString();
    m_trayIcon->showMessage(tr("Avisos del calendario escolar"),
                            items.join(QStringLiteral("\n")) + more,
                            QSystemTrayIcon::Information, 10000);
    for (const SchoolCalendarEvent &event : due)
        m_repository.markReminderShown(event.id, QDate::currentDate());
}
