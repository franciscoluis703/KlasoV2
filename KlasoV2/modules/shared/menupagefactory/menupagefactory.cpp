#include "menupagefactory.h"
#include "course_catalog_repository.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QComboBox>
#include <QColor>
#include <QDebug>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFontMetrics>
#include <QFormLayout>
#include <QFrame>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPushButton>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleOptionViewItem>
#include <QStyledItemDelegate>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

namespace MenuPageFactory {
namespace {

class VisibleComboPopupDelegate final : public QStyledItemDelegate
{
public:
    VisibleComboPopupDelegate(QComboBox *combo, QObject *parent)
        : QStyledItemDelegate(parent)
        , m_combo(combo)
    {
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override
    {
        const bool current = m_combo && index.row() == m_combo->currentIndex();
        const bool highlighted = option.state.testFlag(QStyle::State_MouseOver)
                                 || (option.state.testFlag(QStyle::State_Selected) && !current);
        const QColor background = highlighted ? QColor(QStringLiteral("#3C7E44"))
                                              : QColor(Qt::white);
        const QColor foreground = highlighted ? QColor(Qt::white)
                                              : QColor(QStringLiteral("#1E293B"));

        painter->save();
        painter->fillRect(option.rect, background);
        painter->setPen(foreground);

        if (current) {
            QPainterPath check;
            check.moveTo(option.rect.left() + 7, option.rect.center().y());
            check.lineTo(option.rect.left() + 10, option.rect.center().y() + 3);
            check.lineTo(option.rect.left() + 16, option.rect.center().y() - 4);
            painter->setRenderHint(QPainter::Antialiasing);
            painter->strokePath(check, QPen(foreground, 1.6, Qt::SolidLine,
                                            Qt::RoundCap, Qt::RoundJoin));
        }

        const QRect textRect = option.rect.adjusted(26, 0, -8, 0);
        const QString text = QFontMetrics(option.font).elidedText(
            index.data(Qt::DisplayRole).toString(), Qt::ElideRight, textRect.width());
        painter->drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, text);
        painter->restore();
    }

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        return QStyledItemDelegate::sizeHint(option, index);
    }

private:
    QComboBox *m_combo;
};

void configureVisibleComboPopup(QComboBox *combo)
{
    auto *popup = new QListView(combo);
    combo->setView(popup);

    auto *popupStyle = QStyleFactory::create(QStringLiteral("Fusion"));
    if (popupStyle) {
        popupStyle->setParent(popup);
        popup->setStyle(popupStyle);
    } else {
        qWarning() << "Could not create Fusion style for a combo box popup.";
    }

    popup->setMouseTracking(true);
    popup->viewport()->setMouseTracking(true);
    popup->setItemDelegate(new VisibleComboPopupDelegate(combo, popup));
}

struct PageSpec {
    QString title;
    QString description;
    QString action;
    QStringList columns;
    QStringList metrics;
    QString emptyMessage;
};

PageSpec makeSpec(QString title, QString description, QString action,
                  QStringList columns, QStringList metrics,
                  QString emptyMessage = QStringLiteral("No records yet."))
{
    return {std::move(title), std::move(description), std::move(action), std::move(columns),
            std::move(metrics), std::move(emptyMessage)};
}

const QHash<QString, PageSpec> &pageSpecs()
{
    static const QHash<QString, PageSpec> specs = [] {
        QHash<QString, PageSpec> s;
        s.insert(QStringLiteral("school_calendar"), makeSpec(
            QStringLiteral("School calendar"), QStringLiteral("Plan school events, holidays, and important dates."),
            QStringLiteral("Add event"),
            {QStringLiteral("Event"), QStringLiteral("Date"), QStringLiteral("Category"), QStringLiteral("Status")},
            {QStringLiteral("Upcoming"), QStringLiteral("This month"), QStringLiteral("School-wide")}));
        s.insert(QStringLiteral("courses_subjects"), makeSpec(
            QStringLiteral("Courses & subjects"), QStringLiteral("Organize courses, subjects, and teaching assignments."),
            QStringLiteral("Add course"),
            {QStringLiteral("Course"), QStringLiteral("Level"), QStringLiteral("Teacher"), QStringLiteral("Status")},
            {QStringLiteral("Courses"), QStringLiteral("Subjects"), QStringLiteral("Needs assignment")}));
        s.insert(QStringLiteral("enrollment"), makeSpec(
            QStringLiteral("Enrollment"), QStringLiteral("Review student admissions and enrollment records."),
            QStringLiteral("New enrollment"),
            {QStringLiteral("Student"), QStringLiteral("Grade"), QStringLiteral("Submitted"), QStringLiteral("Status")},
            {QStringLiteral("Applications"), QStringLiteral("In review"), QStringLiteral("Completed")}));
        s.insert(QStringLiteral("coordinator_2"), makeSpec(
            QStringLiteral("Coordinator"), QStringLiteral("Review academic operations and approvals."),
            QStringLiteral("Create review"),
            {QStringLiteral("Work area"), QStringLiteral("Assigned to"), QStringLiteral("Due date"), QStringLiteral("Status")},
            {QStringLiteral("Pending reviews"), QStringLiteral("Due this week"), QStringLiteral("Completed")}));
        s.insert(QStringLiteral("plan_approval"), makeSpec(
            QStringLiteral("Plan approval"), QStringLiteral("Review teacher plans and record approval decisions."),
            QStringLiteral("Start review"),
            {QStringLiteral("Plan"), QStringLiteral("Teacher"), QStringLiteral("Submitted"), QStringLiteral("Status")},
            {QStringLiteral("Waiting for review"), QStringLiteral("Returned"), QStringLiteral("Approved")}));
        s.insert(QStringLiteral("grade_approval"), makeSpec(
            QStringLiteral("Grade approval"), QStringLiteral("Check submitted grades before they are published."),
            QStringLiteral("Open grade batch"),
            {QStringLiteral("Course"), QStringLiteral("Teacher"), QStringLiteral("Term"), QStringLiteral("Status")},
            {QStringLiteral("Batches to review"), QStringLiteral("Changes requested"), QStringLiteral("Approved")}));
        s.insert(QStringLiteral("academic_reports"), makeSpec(
            QStringLiteral("Academic reports"), QStringLiteral("Prepare school-wide academic summaries."),
            QStringLiteral("Create report"),
            {QStringLiteral("Report"), QStringLiteral("Period"), QStringLiteral("Created by"), QStringLiteral("Status")},
            {QStringLiteral("Available reports"), QStringLiteral("This term"), QStringLiteral("Ready to export")}));
        s.insert(QStringLiteral("student_payments"), makeSpec(
            QStringLiteral("Student payments"), QStringLiteral("Track invoices and payment status across the school."),
            QStringLiteral("Record payment"),
            {QStringLiteral("Student"), QStringLiteral("Invoice"), QStringLiteral("Due date"), QStringLiteral("Status")},
            {QStringLiteral("Open balances"), QStringLiteral("Due this month"), QStringLiteral("Paid this month")}));
        s.insert(QStringLiteral("teacher_2"), makeSpec(
            QStringLiteral("Teacher"), QStringLiteral("Open teaching tools and review class activity."),
            QStringLiteral("Add teaching item"),
            {QStringLiteral("Area"), QStringLiteral("Course"), QStringLiteral("Due date"), QStringLiteral("Status")},
            {QStringLiteral("My courses"), QStringLiteral("Tasks due"), QStringLiteral("Needs attention")}));
        s.insert(QStringLiteral("class_schedule"), makeSpec(
            QStringLiteral("Class schedule"), QStringLiteral("View your weekly teaching timetable."),
            QStringLiteral("Add class"),
            {QStringLiteral("Day"), QStringLiteral("Time"), QStringLiteral("Course"), QStringLiteral("Room")},
            {QStringLiteral("Classes this week"), QStringLiteral("Today"), QStringLiteral("Free periods")}));
        s.insert(QStringLiteral("planning"), makeSpec(
            QStringLiteral("Planning"), QStringLiteral("Create and track lesson plans by course and unit."),
            QStringLiteral("New plan"),
            {QStringLiteral("Plan"), QStringLiteral("Course"), QStringLiteral("Period"), QStringLiteral("Status")},
            {QStringLiteral("Draft plans"), QStringLiteral("Awaiting approval"), QStringLiteral("Approved plans")}));
        s.insert(QStringLiteral("teacher_learning_materials"), makeSpec(
            QStringLiteral("Learning materials"), QStringLiteral("Organize resources for your classes."),
            QStringLiteral("Add material"),
            {QStringLiteral("Resource"), QStringLiteral("Course"), QStringLiteral("Type"), QStringLiteral("Updated")},
            {QStringLiteral("Resources"), QStringLiteral("Courses covered"), QStringLiteral("Recently updated")}));
        s.insert(QStringLiteral("teacher_attendance"), makeSpec(
            QStringLiteral("Attendance"), QStringLiteral("Record and review attendance for your classes."),
            QStringLiteral("Take attendance"),
            {QStringLiteral("Class"), QStringLiteral("Date"), QStringLiteral("Students"), QStringLiteral("Status")},
            {QStringLiteral("Classes today"), QStringLiteral("Attendance to submit"), QStringLiteral("Submitted")}));
        s.insert(QStringLiteral("teacher_assignments"), makeSpec(
            QStringLiteral("Assignments"), QStringLiteral("Create work, set due dates, and review submissions."),
            QStringLiteral("New assignment"),
            {QStringLiteral("Assignment"), QStringLiteral("Course"), QStringLiteral("Due date"), QStringLiteral("Status")},
            {QStringLiteral("Active assignments"), QStringLiteral("Submissions to review"), QStringLiteral("Past due")}));
        s.insert(QStringLiteral("teacher_evaluations"), makeSpec(
            QStringLiteral("Evaluations"), QStringLiteral("Schedule assessments and review class results."),
            QStringLiteral("Schedule evaluation"),
            {QStringLiteral("Evaluation"), QStringLiteral("Course"), QStringLiteral("Date"), QStringLiteral("Status")},
            {QStringLiteral("Upcoming"), QStringLiteral("Needs grading"), QStringLiteral("Completed")}));
        s.insert(QStringLiteral("anecdotal_record"), makeSpec(
            QStringLiteral("Anecdotal record"), QStringLiteral("Record observations and follow-up for students."),
            QStringLiteral("New observation"),
            {QStringLiteral("Student"), QStringLiteral("Date"), QStringLiteral("Observation"), QStringLiteral("Follow-up")},
            {QStringLiteral("This week"), QStringLiteral("Follow-ups due"), QStringLiteral("Resolved")}));
        s.insert(QStringLiteral("learning_support"), makeSpec(
            QStringLiteral("Learning support"), QStringLiteral("Coordinate support plans and student progress."),
            QStringLiteral("Create support plan"),
            {QStringLiteral("Student"), QStringLiteral("Support area"), QStringLiteral("Review date"), QStringLiteral("Status")},
            {QStringLiteral("Active plans"), QStringLiteral("Reviews due"), QStringLiteral("Completed")}));
        s.insert(QStringLiteral("teacher_final_grades"), makeSpec(
            QStringLiteral("Final grades"), QStringLiteral("Review course grades and submit term results."),
            QStringLiteral("Submit grades"),
            {QStringLiteral("Course"), QStringLiteral("Term"), QStringLiteral("Students"), QStringLiteral("Status")},
            {QStringLiteral("Courses"), QStringLiteral("Ready to submit"), QStringLiteral("Submitted")}));
        s.insert(QStringLiteral("studentes_2"), makeSpec(
            QStringLiteral("Students"), QStringLiteral("Review your student profile and learning activity."),
            QStringLiteral("Open student record"),
            {QStringLiteral("Area"), QStringLiteral("Current status"), QStringLiteral("Next step")},
            {QStringLiteral("Current courses"), QStringLiteral("Tasks due"), QStringLiteral("Recent updates")}));
        s.insert(QStringLiteral("student_information"), makeSpec(
            QStringLiteral("Student information"), QStringLiteral("View your school profile and contact information."),
            QStringLiteral("Edit profile"),
            {QStringLiteral("Information"), QStringLiteral("Details"), QStringLiteral("Last updated")},
            {QStringLiteral("Profile sections"), QStringLiteral("Contacts"), QStringLiteral("Documents")}));
        s.insert(QStringLiteral("student_class_schedule"), makeSpec(
            QStringLiteral("Class schedule"), QStringLiteral("See your classes and upcoming school day."),
            QStringLiteral("View week"),
            {QStringLiteral("Day"), QStringLiteral("Time"), QStringLiteral("Subject"), QStringLiteral("Room")},
            {QStringLiteral("Classes today"), QStringLiteral("This week"), QStringLiteral("Next class")}));
        s.insert(QStringLiteral("student_learning_materials"), makeSpec(
            QStringLiteral("Learning materials"), QStringLiteral("Open resources shared by your teachers."),
            QStringLiteral("Open material"),
            {QStringLiteral("Resource"), QStringLiteral("Course"), QStringLiteral("Type"), QStringLiteral("Added")},
            {QStringLiteral("Available resources"), QStringLiteral("Courses"), QStringLiteral("Recently added")}));
        s.insert(QStringLiteral("student_assignments"), makeSpec(
            QStringLiteral("Assignments"), QStringLiteral("Keep track of work and upcoming due dates."),
            QStringLiteral("Add personal note"),
            {QStringLiteral("Assignment"), QStringLiteral("Course"), QStringLiteral("Due date"), QStringLiteral("Status")},
            {QStringLiteral("To do"), QStringLiteral("Due this week"), QStringLiteral("Completed")}));
        s.insert(QStringLiteral("student_evaluations"), makeSpec(
            QStringLiteral("Evaluations"), QStringLiteral("Review upcoming evaluations and your results."),
            QStringLiteral("Add study note"),
            {QStringLiteral("Evaluation"), QStringLiteral("Course"), QStringLiteral("Date"), QStringLiteral("Status")},
            {QStringLiteral("Upcoming"), QStringLiteral("Results available"), QStringLiteral("Completed")}));
        s.insert(QStringLiteral("final_student_grades"), makeSpec(
            QStringLiteral("Final grades"), QStringLiteral("Review your published results by course and term."),
            QStringLiteral("Add grade note"),
            {QStringLiteral("Subject"), QStringLiteral("Term"), QStringLiteral("Grade"), QStringLiteral("Status")},
            {QStringLiteral("Subjects"), QStringLiteral("Published"), QStringLiteral("Awaiting release")}));
        s.insert(QStringLiteral("parents_2"), makeSpec(
            QStringLiteral("Parents"), QStringLiteral("View updates for the students connected to your account."),
            QStringLiteral("Add child"),
            {QStringLiteral("Student"), QStringLiteral("Grade"), QStringLiteral("Advisor"), QStringLiteral("Status")},
            {QStringLiteral("Children"), QStringLiteral("New updates"), QStringLiteral("Needs attention")}));
        s.insert(QStringLiteral("my_children"), makeSpec(
            QStringLiteral("My children"), QStringLiteral("Choose a child to review their school activity."),
            QStringLiteral("Add child"),
            {QStringLiteral("Child"), QStringLiteral("Grade"), QStringLiteral("School"), QStringLiteral("Status")},
            {QStringLiteral("Children linked"), QStringLiteral("New updates"), QStringLiteral("Attendance alerts")}));
        s.insert(QStringLiteral("parent_attendance"), makeSpec(
            QStringLiteral("Attendance"), QStringLiteral("Review attendance updates for your children."),
            QStringLiteral("Add attendance note"),
            {QStringLiteral("Child"), QStringLiteral("Date"), QStringLiteral("Attendance"), QStringLiteral("Note")},
            {QStringLiteral("Present"), QStringLiteral("Absent"), QStringLiteral("Late this month")}));
        s.insert(QStringLiteral("parent_assignments"), makeSpec(
            QStringLiteral("Assignments"), QStringLiteral("Follow upcoming work and submission status."),
            QStringLiteral("Add reminder"),
            {QStringLiteral("Assignment"), QStringLiteral("Child"), QStringLiteral("Due date"), QStringLiteral("Status")},
            {QStringLiteral("Due soon"), QStringLiteral("Submitted"), QStringLiteral("Needs attention")}));
        s.insert(QStringLiteral("parent_evaluations"), makeSpec(
            QStringLiteral("Evaluations"), QStringLiteral("See upcoming evaluations and shared results."),
            QStringLiteral("Add reminder"),
            {QStringLiteral("Evaluation"), QStringLiteral("Child"), QStringLiteral("Date"), QStringLiteral("Status")},
            {QStringLiteral("Upcoming"), QStringLiteral("Results shared"), QStringLiteral("This term")}));
        s.insert(QStringLiteral("parent_final_grades"), makeSpec(
            QStringLiteral("Final grades"), QStringLiteral("Review published grades for each child."),
            QStringLiteral("Export grades"),
            {QStringLiteral("Child"), QStringLiteral("Subject"), QStringLiteral("Term"), QStringLiteral("Grade")},
            {QStringLiteral("Subjects"), QStringLiteral("Published this term"), QStringLiteral("Updated recently")}));
        s.insert(QStringLiteral("parent_messages"), makeSpec(
            QStringLiteral("Messages"), QStringLiteral("Keep school conversations and announcements together."),
            QStringLiteral("New message"),
            {QStringLiteral("Subject"), QStringLiteral("From"), QStringLiteral("Date"), QStringLiteral("Status")},
            {QStringLiteral("Unread"), QStringLiteral("From school"), QStringLiteral("Sent this month")}));
        s.insert(QStringLiteral("parent_payments"), makeSpec(
            QStringLiteral("Payments"), QStringLiteral("Review payment due dates and account activity."),
            QStringLiteral("Add payment note"),
            {QStringLiteral("Child"), QStringLiteral("Item"), QStringLiteral("Due date"), QStringLiteral("Status")},
            {QStringLiteral("Due"), QStringLiteral("Paid this month"), QStringLiteral("Upcoming")}));
        return s;
    }();
    return specs;
}

QFrame *makeMetricCard(const QString &label)
{
    auto *card = new QFrame;
    card->setObjectName(QStringLiteral("metricCard"));
    card->setStyleSheet(QStringLiteral(
        "QFrame#metricCard { background: #F8FAFC; border: 1px solid #E2E8F0; border-radius: 12px; }"));
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 12, 16, 12);
    layout->setSpacing(5);
    auto *value = new QLabel(QStringLiteral("0"), card);
    value->setStyleSheet(QStringLiteral("font-size: 22px; font-weight: 700; color: #0F172A; border: none;"));
    auto *caption = new QLabel(label, card);
    caption->setStyleSheet(QStringLiteral("font-size: 10px; color: #64748B; border: none;"));
    layout->addWidget(value);
    layout->addWidget(caption);
    return card;
}

QWidget *createSettingsPage(UserRole role, QWidget *parent)
{
    auto *page = new QWidget(parent);
    page->setObjectName(QStringLiteral("settingsPage"));
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(18);

    auto *title = new QLabel(QObject::tr("Settings"), page);
    title->setStyleSheet(QStringLiteral("font-size: 24px; font-weight: 700; color: #0F172A;"));
    auto *description = new QLabel(
        QObject::tr("Manage your account and preferences for the %1 role.").arg(UserRoles::label(role)), page);
    description->setStyleSheet(QStringLiteral("font-size: 12px; color: #64748B;"));
    layout->addWidget(title);
    layout->addWidget(description);

    auto *formCard = new QFrame(page);
    formCard->setStyleSheet(QStringLiteral(
        "QFrame { background: #FFFFFF; border: 1px solid #E2E8F0; border-radius: 12px; }"));
    auto *form = new QFormLayout(formCard);
    form->setContentsMargins(20, 20, 20, 20);
    form->setHorizontalSpacing(18);
    form->setVerticalSpacing(14);
    auto *name = new QLineEdit(formCard);
    name->setPlaceholderText(QObject::tr("Your name"));
    auto *email = new QLineEdit(formCard);
    email->setPlaceholderText(QObject::tr("name@example.com"));
    auto *language = new QComboBox(formCard);
    language->addItems({QObject::tr("English"), QObject::tr("Español")});
    auto *notifications = new QCheckBox(QObject::tr("Receive school updates and reminders"), formCard);
    form->addRow(QObject::tr("Name"), name);
    form->addRow(QObject::tr("Email"), email);
    form->addRow(QObject::tr("Language"), language);
    form->addRow(QString(), notifications);
    layout->addWidget(formCard);

    auto *save = new QPushButton(QObject::tr("Save preferences"), page);
    save->setStyleSheet(QStringLiteral(
        "QPushButton { background: #2563EB; color: white; border: none; border-radius: 8px; padding: 10px 16px; }"
        "QPushButton:hover { background: #3C7E44; color: white; }"));
    QObject::connect(save, &QPushButton::clicked, page, [page] {
        QMessageBox::information(page, QObject::tr("Settings"),
                                 QObject::tr("Preferences saved for this session."));
    });
    layout->addWidget(save, 0, Qt::AlignLeft);
    layout->addStretch();
    return page;
}

QWidget *createDashboard(UserRole role, QWidget *parent)
{
    QString description;
    QStringList metrics;
    switch (role) {
    case UserRole::Coordinator:
        description = QObject::tr("A summary of school activity and approvals that need attention.");
        metrics = {QObject::tr("Students"), QObject::tr("Pending approvals"), QObject::tr("Reports this term")};
        break;
    case UserRole::Teacher:
        description = QObject::tr("A quick view of your classes, assignments, and evaluations.");
        metrics = {QObject::tr("Classes today"), QObject::tr("Assignments"), QObject::tr("Evaluations to grade")};
        break;
    case UserRole::Student:
        description = QObject::tr("A quick view of your courses and upcoming school work.");
        metrics = {QObject::tr("Current courses"), QObject::tr("Assignments due"), QObject::tr("Upcoming evaluations")};
        break;
    case UserRole::Parent:
        description = QObject::tr("A summary of your children's school activity and updates.");
        metrics = {QObject::tr("Children"), QObject::tr("New updates"), QObject::tr("Payments due")};
        break;
    }

    auto *page = new QWidget(parent);
    page->setObjectName(QStringLiteral("dashboardPage"));
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(18);
    auto *title = new QLabel(QObject::tr("Dashboard"), page);
    title->setStyleSheet(QStringLiteral("font-size: 24px; font-weight: 700; color: #0F172A;"));
    auto *subtitle = new QLabel(description, page);
    subtitle->setStyleSheet(QStringLiteral("font-size: 12px; color: #64748B;"));
    layout->addWidget(title);
    layout->addWidget(subtitle);

    auto *metricsRow = new QHBoxLayout;
    metricsRow->setSpacing(12);
    for (const QString &metric : metrics)
        metricsRow->addWidget(makeMetricCard(metric), 1);
    layout->addLayout(metricsRow);

    auto *activityTitle = new QLabel(QObject::tr("Recent activity"), page);
    activityTitle->setStyleSheet(QStringLiteral("font-size: 16px; font-weight: 600; color: #0F172A;"));
    auto *activity = new QFrame(page);
    activity->setStyleSheet(QStringLiteral(
        "QFrame { background: #FFFFFF; border: 1px solid #E2E8F0; border-radius: 12px; }"));
    auto *activityLayout = new QVBoxLayout(activity);
    activityLayout->setContentsMargins(20, 20, 20, 20);
    auto *empty = new QLabel(QObject::tr("Your latest updates and reminders will appear here."), activity);
    empty->setAlignment(Qt::AlignCenter);
    empty->setStyleSheet(QStringLiteral("color: #64748B; border: none; padding: 40px;"));
    activityLayout->addWidget(empty);
    layout->addWidget(activityTitle);
    layout->addWidget(activity, 1);
    return page;
}

QWidget *createModulePage(const QString &pageId, const PageSpec &spec, QWidget *parent)
{
    auto *page = new QWidget(parent);
    page->setObjectName(QStringLiteral("content_%1").arg(pageId));
    auto *root = new QVBoxLayout(page);
    root->setContentsMargins(4, 4, 4, 4);
    root->setSpacing(16);

    auto *headingRow = new QHBoxLayout;
    auto *heading = new QVBoxLayout;
    heading->setSpacing(4);
    auto *title = new QLabel(spec.title, page);
    title->setStyleSheet(QStringLiteral("font-size: 24px; font-weight: 700; color: #0F172A;"));
    auto *subtitle = new QLabel(spec.description, page);
    subtitle->setStyleSheet(QStringLiteral("font-size: 12px; color: #64748B;"));
    heading->addWidget(title);
    heading->addWidget(subtitle);
    headingRow->addLayout(heading, 1);
    QPushButton *action = nullptr;
    if (!spec.action.isEmpty()) {
        action = new QPushButton(spec.action, page);
        action->setStyleSheet(QStringLiteral(
            "QPushButton { background: #2563EB; color: white; border: none; border-radius: 8px; padding: 10px 14px; }"
            "QPushButton:hover { background: #3C7E44; color: white; }"));
        headingRow->addWidget(action, 0, Qt::AlignTop);
    }
    root->addLayout(headingRow);

    auto *metricsRow = new QHBoxLayout;
    metricsRow->setSpacing(12);
    for (const QString &metric : spec.metrics)
        metricsRow->addWidget(makeMetricCard(metric), 1);
    root->addLayout(metricsRow);

    auto *tools = new QHBoxLayout;
    auto *search = new QLineEdit(page);
    search->setPlaceholderText(QObject::tr("Search %1...").arg(spec.title.toLower()));
    search->setMinimumHeight(38);
    search->setStyleSheet(QStringLiteral(
        "QLineEdit { border: 1px solid #CBD5E1; border-radius: 8px; padding: 0 12px; background: white; }"
        "QLineEdit:focus { border: 1px solid #2563EB; }"));
    auto *statusFilter = new QComboBox(page);
    statusFilter->addItems({QObject::tr("All statuses"), QObject::tr("Pending"),
                            QObject::tr("In progress"), QObject::tr("Complete")});
    statusFilter->setMinimumHeight(38);
    statusFilter->setStyleSheet(QStringLiteral(
        "QComboBox { border: 1px solid #CBD5E1; border-radius: 8px; padding: 0 10px; background: white; }"));
    configureVisibleComboPopup(statusFilter);
    tools->addWidget(search, 1);
    tools->addWidget(statusFilter);
    root->addLayout(tools);

    auto *table = new QTableWidget(0, spec.columns.size(), page);
    table->setObjectName(QStringLiteral("recordsTable"));
    table->setHorizontalHeaderLabels(spec.columns);
    table->verticalHeader()->hide();
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->setStyleSheet(QStringLiteral(
        "QTableWidget { border: 1px solid #E2E8F0; border-radius: 10px; gridline-color: #F1F5F9; "
        "alternate-background-color: #F8FAFC; background: white; }"
        "QHeaderView::section { background: #F1F5F9; color: #334155; border: none; padding: 10px; font-weight: 600; }"));
    table->setMinimumHeight(330);
    root->addWidget(table, 1);

    auto *empty = new QLabel(spec.emptyMessage, page);
    empty->setAlignment(Qt::AlignCenter);
    empty->setStyleSheet(QStringLiteral("color: #64748B; padding: 10px;"));
    root->addWidget(empty);

    QObject::connect(search, &QLineEdit::textChanged, table, [table](const QString &query) {
        const QString needle = query.trimmed();
        for (int row = 0; row < table->rowCount(); ++row) {
            bool matches = needle.isEmpty();
            for (int column = 0; !matches && column < table->columnCount(); ++column) {
                if (auto *item = table->item(row, column))
                    matches = item->text().contains(needle, Qt::CaseInsensitive);
            }
            table->setRowHidden(row, !matches);
        }
    });
    QObject::connect(statusFilter, &QComboBox::currentTextChanged, table,
                     [table, columns = spec.columns](const QString &filter) {
        const int statusColumn = columns.indexOf(QStringLiteral("Status"));
        if (statusColumn < 0)
            return;
        for (int row = 0; row < table->rowCount(); ++row) {
            const auto *status = table->item(row, statusColumn);
            table->setRowHidden(row, filter != QObject::tr("All statuses")
                                       && status && status->text().compare(filter, Qt::CaseInsensitive) != 0);
        }
    });

    if (action) {
        QObject::connect(action, &QPushButton::clicked, page, [page, table, empty, spec] {
            QDialog dialog(page);
            dialog.setWindowTitle(spec.action);
            dialog.setMinimumWidth(420);
            auto *dialogLayout = new QVBoxLayout(&dialog);
            auto *form = new QFormLayout;
            form->setSpacing(12);
            QList<QLineEdit *> fields;
            for (const QString &column : spec.columns) {
                if (column.compare(QStringLiteral("Status"), Qt::CaseInsensitive) == 0)
                    continue;
                auto *input = new QLineEdit(&dialog);
                input->setPlaceholderText(QObject::tr("Enter %1").arg(column.toLower()));
                form->addRow(column, input);
                fields.append(input);
                if (fields.size() == 4)
                    break;
            }
            dialogLayout->addLayout(form);
            auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
            QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
            QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
            dialogLayout->addWidget(buttons);
            if (dialog.exec() != QDialog::Accepted)
                return;

            const int row = table->rowCount();
            table->insertRow(row);
            int inputIndex = 0;
            for (int column = 0; column < table->columnCount(); ++column) {
                const QString columnName = spec.columns.at(column);
                QString value = QStringLiteral("—");
                if (columnName.compare(QStringLiteral("Status"), Qt::CaseInsensitive) == 0) {
                    value = QObject::tr("Pending");
                } else if (inputIndex < fields.size()) {
                    value = fields.at(inputIndex)->text().trimmed();
                    if (value.isEmpty())
                        value = QStringLiteral("—");
                    ++inputIndex;
                }
                table->setItem(row, column, new QTableWidgetItem(value));
            }
            empty->setVisible(false);
        });
    }
    return page;
}

} // namespace

QWidget *createPage(const QString &pageId, UserRole role, QWidget *parent)
{
    if (pageId == QStringLiteral("dashboard_2"))
        return createDashboard(role, parent);
    if (pageId == QStringLiteral("settings_2"))
        return createSettingsPage(role, parent);
    if (pageId == QStringLiteral("institution_2"))
        return nullptr;

    const auto it = pageSpecs().constFind(pageId);
    if (it != pageSpecs().constEnd())
        return createModulePage(pageId, it.value(), parent);

    QString readable = pageId;
    readable.replace(QLatin1Char('_'), QLatin1Char(' '));
    return createModulePage(pageId,
        makeSpec(readable, QObject::tr("Review and manage %1.").arg(readable.toLower()),
                 QObject::tr("Add item"),
                 {QObject::tr("Name"), QObject::tr("Date"), QObject::tr("Status")},
                 {QObject::tr("Total"), QObject::tr("Pending"), QObject::tr("Updated")}), parent);
}

void setupPage(QWidget *page, const QString &pageId)
{
    if (!page)
        return;

    if (pageId == QStringLiteral("settings_2")) {
        const QString saveName = QStringLiteral("savePreferencesButton_%1").arg(pageId);
        if (auto *save = page->findChild<QPushButton *>(saveName)) {
            QObject::connect(save, &QPushButton::clicked, page, [page] {
                QMessageBox::information(page, QObject::tr("Settings"),
                                         QObject::tr("Preferences saved for this session."));
            });
        }
        return;
    }

    auto *search = page->findChild<QLineEdit *>(QStringLiteral("pageSearch_%1").arg(pageId));
    auto *statusFilter = page->findChild<QComboBox *>(QStringLiteral("statusFilter_%1").arg(pageId));
    auto *table = page->findChild<QTableWidget *>(QStringLiteral("recordsTable_%1").arg(pageId));
    auto *empty = page->findChild<QLabel *>(QStringLiteral("emptyState_%1").arg(pageId));
    auto *action = page->findChild<QPushButton *>(QStringLiteral("pageActionButton_%1").arg(pageId));

    if (statusFilter)
        configureVisibleComboPopup(statusFilter);

    if (table && empty)
        empty->setVisible(table->rowCount() == 0);

    if (search && statusFilter && table) {
        auto applyFilters = [search, statusFilter, table, empty] {
            const QString needle = search->text().trimmed();
            const int statusColumn = [&table] {
                for (int column = 0; column < table->columnCount(); ++column) {
                    auto *header = table->horizontalHeaderItem(column);
                    if (header && header->text().compare(QObject::tr("Status"), Qt::CaseInsensitive) == 0)
                        return column;
                }
                return -1;
            }();
            statusFilter->setEnabled(statusColumn >= 0);
            const QString selectedStatus = statusFilter->currentText();
            const bool filterByStatus = selectedStatus != QObject::tr("All statuses");
            for (int row = 0; row < table->rowCount(); ++row) {
                bool matchesText = needle.isEmpty();
                for (int column = 0; !matchesText && column < table->columnCount(); ++column) {
                    if (auto *item = table->item(row, column))
                        matchesText = item->text().contains(needle, Qt::CaseInsensitive);
                }
                const auto *status = statusColumn >= 0 ? table->item(row, statusColumn) : nullptr;
                const bool matchesStatus = !filterByStatus
                    || (status && status->text().compare(selectedStatus, Qt::CaseInsensitive) == 0);
                table->setRowHidden(row, !(matchesText && matchesStatus));
            }
            if (empty)
                empty->setVisible(table->rowCount() == 0);
        };
        QObject::connect(search, &QLineEdit::textChanged, page,
                         [applyFilters](const QString &) { applyFilters(); });
        QObject::connect(statusFilter, &QComboBox::currentTextChanged, page,
                         [applyFilters](const QString &) { applyFilters(); });
        applyFilters();
    }

    if (action && table && pageId == QStringLiteral("courses_subjects")) {
        auto columnIndex = [table](const QString &name) {
            for (int column = 0; column < table->columnCount(); ++column) {
                const auto *header = table->horizontalHeaderItem(column);
                if (header && header->text().compare(name, Qt::CaseInsensitive) == 0)
                    return column;
            }
            return -1;
        };
        const int courseColumn = columnIndex(QStringLiteral("Course"));
        const int levelColumn = columnIndex(QStringLiteral("Level"));
        const int teacherColumn = columnIndex(QStringLiteral("Teacher"));
        const int statusColumn = columnIndex(QStringLiteral("Status"));
        if (courseColumn < 0 || levelColumn < 0 || teacherColumn < 0 || statusColumn < 0) {
            qWarning("MenuPageFactory: la tabla de cursos no contiene las columnas requeridas.");
            action->setEnabled(false);
            return;
        }

        auto *repository = new CourseCatalogRepository(page);
        auto appendCourse = [table, empty, courseColumn, levelColumn, teacherColumn, statusColumn]
                            (const CourseCatalogRepository::Course &course) {
            const int row = table->rowCount();
            table->insertRow(row);
            table->setItem(row, courseColumn, new QTableWidgetItem(course.course));
            table->setItem(row, levelColumn, new QTableWidgetItem(course.level));
            table->setItem(row, teacherColumn, new QTableWidgetItem(
                                                    course.teacher.isEmpty()
                                                        ? QStringLiteral("—")
                                                        : course.teacher));
            table->setItem(row, statusColumn, new QTableWidgetItem(course.status));
            if (empty)
                empty->hide();
        };

        QString loadError;
        const auto savedCourses = repository->courses(&loadError);
        if (!loadError.isEmpty()) {
            QMessageBox::warning(page, QObject::tr("Courses & subjects"), loadError);
            action->setEnabled(false);
            return;
        }
        table->setRowCount(0);
        for (const auto &course : savedCourses)
            appendCourse(course);
        if (empty)
            empty->setVisible(savedCourses.isEmpty());

        QObject::connect(action, &QPushButton::clicked, page,
                         [page, action, repository, appendCourse] {
            QDialog dialog(page);
            dialog.setWindowTitle(action->text());
            dialog.setMinimumWidth(460);
            auto *dialogLayout = new QVBoxLayout(&dialog);
            auto *form = new QFormLayout;
            form->setSpacing(12);

            auto *level = new QComboBox(&dialog);
            level->setObjectName(QStringLiteral("courseLevelCombo"));
            level->addItem(QObject::tr("Selecciona un nivel"), QString());
            level->addItem(QObject::tr("Nivel Inicial"), QStringLiteral("initial"));
            level->addItem(QObject::tr("Nivel Primario"), QStringLiteral("primary"));
            level->addItem(QObject::tr("Nivel Secundario"), QStringLiteral("secondary"));
            auto *cycle = new QComboBox(&dialog);
            cycle->setObjectName(QStringLiteral("courseCycleCombo"));
            cycle->addItem(QObject::tr("Selecciona primero un nivel"));
            cycle->setEnabled(false);
            auto *grade = new QComboBox(&dialog);
            grade->setObjectName(QStringLiteral("courseGradeCombo"));
            grade->addItem(QObject::tr("Selecciona primero un nivel"));
            grade->setEnabled(false);
            auto *teacher = new QLineEdit(&dialog);
            teacher->setObjectName(QStringLiteral("courseTeacherEdit"));
            teacher->setPlaceholderText(QObject::tr("Enter teacher"));
            for (QComboBox *combo : {level, cycle, grade}) {
                combo->setMinimumHeight(38);
                combo->setStyleSheet(QStringLiteral(
                    "QComboBox { border: 1px solid #CBD5E1; border-radius: 8px; padding: 0 10px; background: white; }"));
                auto *popup = combo->view();
                popup->setMouseTracking(true);
                popup->viewport()->setMouseTracking(true);
                popup->setItemDelegate(new VisibleComboPopupDelegate(combo, popup));
            }
            form->addRow(QObject::tr("Level"), level);
            form->addRow(QObject::tr("Cycle"), cycle);
            form->addRow(QObject::tr("Grade"), grade);
            form->addRow(QObject::tr("Teacher"), teacher);
            dialogLayout->addLayout(form);

            auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
            auto *saveButton = buttons->button(QDialogButtonBox::Save);
            saveButton->setEnabled(false);
            QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
            QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
            dialogLayout->addWidget(buttons);

            auto updateSaveEnabled = [level, cycle, grade, saveButton] {
                const QString selectedLevel = level->currentData().toString();
                saveButton->setEnabled(selectedLevel == QLatin1String("initial")
                                       || ((selectedLevel == QLatin1String("primary")
                                            || selectedLevel == QLatin1String("secondary"))
                                           && cycle->currentIndex() > 0
                                           && grade->currentIndex() > 0));
            };
            QObject::connect(level, qOverload<int>(&QComboBox::currentIndexChanged), &dialog,
                             [level, cycle, grade, updateSaveEnabled] {
                cycle->clear();
                grade->clear();
                const QString selectedLevel = level->currentData().toString();
                if (selectedLevel == QLatin1String("initial")) {
                    cycle->addItem(QObject::tr("No aplica"));
                    grade->addItem(QObject::tr("No aplica"));
                    cycle->setEnabled(false);
                    grade->setEnabled(false);
                } else if (selectedLevel == QLatin1String("primary")
                           || selectedLevel == QLatin1String("secondary")) {
                    cycle->addItem(QObject::tr("Selecciona un ciclo"), QString());
                    cycle->addItem(QObject::tr("Primer ciclo"), QStringLiteral("first"));
                    cycle->addItem(QObject::tr("Segundo ciclo"), QStringLiteral("second"));
                    grade->addItem(QObject::tr("Selecciona un grado"), QString());
                    cycle->setEnabled(true);
                    grade->setEnabled(false);
                } else {
                    cycle->addItem(QObject::tr("Selecciona primero un nivel"));
                    grade->addItem(QObject::tr("Selecciona primero un nivel"));
                    cycle->setEnabled(false);
                    grade->setEnabled(false);
                }
                updateSaveEnabled();
            });
            QObject::connect(cycle, qOverload<int>(&QComboBox::currentIndexChanged), &dialog,
                             [cycle, grade, updateSaveEnabled] {
                grade->clear();
                const QString selectedCycle = cycle->currentData().toString();
                if (selectedCycle.isEmpty()) {
                    grade->addItem(QObject::tr("Selecciona un grado"), QString());
                    grade->setEnabled(false);
                } else {
                    grade->addItem(QObject::tr("Selecciona un grado"), QString());
                    const QStringList grades = selectedCycle == QLatin1String("first")
                        ? QStringList{QStringLiteral("1.º"), QStringLiteral("2.º"), QStringLiteral("3.º")}
                        : QStringList{QStringLiteral("4.º"), QStringLiteral("5.º"), QStringLiteral("6.º")};
                    for (const QString &gradeText : grades)
                        grade->addItem(gradeText, gradeText);
                    grade->setEnabled(true);
                }
                updateSaveEnabled();
            });
            QObject::connect(grade, qOverload<int>(&QComboBox::currentIndexChanged), &dialog,
                             updateSaveEnabled);
            level->setCurrentIndex(0);

            if (dialog.exec() != QDialog::Accepted)
                return;

            CourseCatalogRepository::Course added;
            QString error;
            if (!repository->addCourse(level->currentData().toString(),
                                       cycle->currentData().toString(),
                                       grade->currentData().toString(),
                                       teacher->text(), &error, &added)) {
                QMessageBox::warning(page, action->text(), error);
                return;
            }
            appendCourse(added);
        });
        return;
    }

    if (action && table) {
        QObject::connect(action, &QPushButton::clicked, page, [page, action, table, empty] {
            QDialog dialog(page);
            dialog.setWindowTitle(action->text());
            dialog.setMinimumWidth(420);
            auto *dialogLayout = new QVBoxLayout(&dialog);
            auto *form = new QFormLayout;
            form->setSpacing(12);
            QList<QLineEdit *> fields;
            QStringList columns;
            for (int column = 0; column < table->columnCount(); ++column) {
                auto *header = table->horizontalHeaderItem(column);
                columns.append(header ? header->text() : QObject::tr("Field %1").arg(column + 1));
                if (columns.last().compare(QObject::tr("Status"), Qt::CaseInsensitive) == 0)
                    continue;
                auto *input = new QLineEdit(&dialog);
                input->setPlaceholderText(QObject::tr("Enter %1").arg(columns.last().toLower()));
                form->addRow(columns.last(), input);
                fields.append(input);
                if (fields.size() == 4)
                    break;
            }
            dialogLayout->addLayout(form);
            auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
            QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
            QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
            dialogLayout->addWidget(buttons);
            if (dialog.exec() != QDialog::Accepted)
                return;

            const int row = table->rowCount();
            table->insertRow(row);
            int inputIndex = 0;
            for (int column = 0; column < table->columnCount(); ++column) {
                QString value = QStringLiteral("—");
                if (columns.value(column).compare(QObject::tr("Status"), Qt::CaseInsensitive) == 0) {
                    value = QObject::tr("Pending");
                } else if (inputIndex < fields.size()) {
                    value = fields.at(inputIndex)->text().trimmed();
                    if (value.isEmpty())
                        value = QStringLiteral("—");
                    ++inputIndex;
                }
                table->setItem(row, column, new QTableWidgetItem(value));
            }
            if (empty)
                empty->hide();
        });
    }
}

} // namespace MenuPageFactory
