#include "course_organization_controller.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

namespace {

QComboBox *courseCombo(QWidget *parent)
{
    auto *combo = new QComboBox(parent);
    combo->addItems(CourseRosterRepository::courses());
    combo->setMinimumHeight(38);
    combo->setStyleSheet(QStringLiteral(
        "QComboBox { border: 1px solid #CBD5E1; border-radius: 8px; padding: 0 10px; background: white; }"));
    return combo;
}

QComboBox *sectionCombo(QWidget *parent)
{
    auto *combo = new QComboBox(parent);
    combo->addItems(CourseRosterRepository::sections());
    combo->setMinimumHeight(38);
    combo->setStyleSheet(QStringLiteral(
        "QComboBox { border: 1px solid #CBD5E1; border-radius: 8px; padding: 0 10px; background: white; }"));
    return combo;
}

} // namespace

CourseOrganizationController::CourseOrganizationController(QWidget *page,
                                                             CourseRosterRepository &repository,
                                                             const QString &schoolYear)
    : QObject(page)
    , m_page(page)
    , m_repository(repository)
    , m_schoolYear(schoolYear)
{
    m_courseFilter = page->findChild<QComboBox *>(QStringLiteral("courseFilter_grade_organization"));
    m_sectionFilter = page->findChild<QComboBox *>(QStringLiteral("sectionFilter_grade_organization"));
    m_search = page->findChild<QLineEdit *>(QStringLiteral("pageSearch_grade_organization"));
    m_table = page->findChild<QTableWidget *>(QStringLiteral("rosterTable_grade_organization"));
    m_emptyState = page->findChild<QLabel *>(QStringLiteral("emptyState_grade_organization"));
    m_registeredCount = page->findChild<QLabel *>(QStringLiteral("registeredStudentCount"));
    m_assignedCount = page->findChild<QLabel *>(QStringLiteral("assignedStudentCount"));

    if (!m_courseFilter || !m_sectionFilter || !m_search || !m_table || !m_emptyState)
        return;

    m_courseFilter->clear();
    m_courseFilter->addItem(tr("Todos los cursos"), QString());
    for (const QString &course : CourseRosterRepository::courses())
        m_courseFilter->addItem(course, course);
    m_sectionFilter->clear();
    m_sectionFilter->addItem(tr("Todas las secciones"), QString());
    for (const QString &section : CourseRosterRepository::sections())
        m_sectionFilter->addItem(section, section);

    m_table->setColumnCount(4);
    m_table->setHorizontalHeaderLabels({tr("ID de cuenta"), tr("Estudiante"), tr("Curso"), tr("Sección")});
    m_table->verticalHeader()->hide();
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);

    connect(m_courseFilter, qOverload<int>(&QComboBox::currentIndexChanged),
            this, [this] { applyFilters(); });
    connect(m_sectionFilter, qOverload<int>(&QComboBox::currentIndexChanged),
            this, [this] { applyFilters(); });
    connect(m_search, &QLineEdit::textChanged, this, [this] { applyFilters(); });

    if (auto *assign = page->findChild<QPushButton *>(QStringLiteral("assignStudentButton_grade_organization")))
        connect(assign, &QPushButton::clicked, this, [this] { assignStudent(); });
    if (auto *move = page->findChild<QPushButton *>(QStringLiteral("moveStudentButton_grade_organization")))
        connect(move, &QPushButton::clicked, this, [this] { moveSelectedStudent(); });
    if (auto *remove = page->findChild<QPushButton *>(QStringLiteral("removeStudentButton_grade_organization")))
        connect(remove, &QPushButton::clicked, this, [this] { unassignSelectedStudent(); });

    refresh();
}

void CourseOrganizationController::setSchoolYear(const QString &schoolYear)
{
    if (m_schoolYear == schoolYear)
        return;
    m_schoolYear = schoolYear;
    refresh();
}

void CourseOrganizationController::refresh()
{
    QString error;
    m_students = m_repository.students(m_schoolYear, &error);
    if (!error.isEmpty()) {
        QMessageBox::warning(m_page, tr("Estudiantes por curso"),
                             tr("No se pudo cargar la lista de estudiantes.\n%1").arg(error));
    }
    if (m_registeredCount)
        m_registeredCount->setText(QString::number(m_students.size()));
    if (m_assignedCount) {
        qsizetype assigned = 0;
        for (const auto &student : m_students)
            assigned += !student.course.isEmpty();
        m_assignedCount->setText(QString::number(assigned));
    }
    applyFilters();
}

void CourseOrganizationController::applyFilters()
{
    if (!m_table)
        return;

    const QString selectedCourse = m_courseFilter->currentData().toString();
    const QString selectedSection = m_sectionFilter->currentData().toString();
    const QString needle = m_search->text().trimmed();
    m_table->setRowCount(0);

    for (const auto &student : m_students) {
        if (!selectedCourse.isEmpty() && student.course != selectedCourse)
            continue;
        if (!selectedSection.isEmpty() && student.section != selectedSection)
            continue;
        if (!needle.isEmpty()
            && !student.name.contains(needle, Qt::CaseInsensitive)
            && !student.accountId.contains(needle, Qt::CaseInsensitive))
            continue;

        const int row = m_table->rowCount();
        m_table->insertRow(row);
        auto *account = new QTableWidgetItem(student.accountId);
        account->setData(Qt::UserRole, QVariant::fromValue(student.userId));
        m_table->setItem(row, 0, account);
        m_table->setItem(row, 1, new QTableWidgetItem(student.name));
        m_table->setItem(row, 2, new QTableWidgetItem(
            student.course.isEmpty() ? tr("Sin asignar") : student.course));
        m_table->setItem(row, 3, new QTableWidgetItem(student.section));
    }

    if (m_emptyState) {
        if (m_students.isEmpty())
            m_emptyState->setText(tr("Aún no hay cuentas de estudiantes. Registra estudiantes para comenzar."));
        else if (m_table->rowCount() == 0)
            m_emptyState->setText(tr("No hay estudiantes que coincidan con estos filtros."));
        m_emptyState->setVisible(m_table->rowCount() == 0);
    }
}

void CourseOrganizationController::assignStudent()
{
    QString error;
    const auto students = m_repository.students(m_schoolYear, &error);
    if (!error.isEmpty()) {
        QMessageBox::warning(m_page, tr("Asignar estudiante"), error);
        return;
    }

    QDialog dialog(m_page);
    dialog.setWindowTitle(tr("Asignar estudiante a un curso"));
    dialog.setMinimumWidth(440);
    auto *layout = new QVBoxLayout(&dialog);
    auto *form = new QFormLayout;
    form->setSpacing(12);
    auto *studentCombo = new QComboBox(&dialog);
    for (const auto &student : students) {
        if (student.course.isEmpty()) {
            const QString label = student.accountId.isEmpty()
                ? student.name : QStringLiteral("%1 · %2").arg(student.name, student.accountId);
            studentCombo->addItem(label, QVariant::fromValue(student.userId));
        }
    }
    auto *course = courseCombo(&dialog);
    auto *section = sectionCombo(&dialog);
    form->addRow(tr("Estudiante"), studentCombo);
    form->addRow(tr("Curso"), course);
    form->addRow(tr("Sección"), section);
    layout->addLayout(form);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Save)->setText(tr("Asignar"));
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);

    if (studentCombo->count() == 0) {
        QMessageBox::information(m_page, tr("Asignar estudiante"),
            students.isEmpty() ? tr("No hay cuentas de estudiantes registradas todavía.")
                               : tr("Todos los estudiantes ya tienen un curso asignado. Usa Mover curso para reorganizarlos."));
        return;
    }
    if (dialog.exec() != QDialog::Accepted)
        return;
    if (!m_repository.assign(studentCombo->currentData().toLongLong(), m_schoolYear, course->currentText(),
                             section->currentText(), &error)) {
        QMessageBox::warning(m_page, tr("Asignar estudiante"), error);
        return;
    }
    refresh();
}

void CourseOrganizationController::moveSelectedStudent()
{
    const qint64 studentId = selectedStudentId();
    if (studentId <= 0) {
        QMessageBox::information(m_page, tr("Mover estudiante"),
                                 tr("Selecciona un estudiante de la lista primero."));
        return;
    }

    const auto it = std::find_if(m_students.cbegin(), m_students.cend(), [studentId](const auto &student) {
        return student.userId == studentId;
    });
    if (it == m_students.cend())
        return;

    QDialog dialog(m_page);
    dialog.setWindowTitle(tr("Cambiar curso y sección"));
    dialog.setMinimumWidth(400);
    auto *layout = new QVBoxLayout(&dialog);
    auto *form = new QFormLayout;
    auto *course = courseCombo(&dialog);
    auto *section = sectionCombo(&dialog);
    course->setCurrentText(it->course.isEmpty() ? CourseRosterRepository::courses().first() : it->course);
    section->setCurrentText(it->section.isEmpty() ? CourseRosterRepository::sections().first() : it->section);
    form->addRow(tr("Nuevo curso"), course);
    form->addRow(tr("Nueva sección"), section);
    layout->addLayout(form);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Save)->setText(tr("Guardar cambio"));
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QString error;
    if (!m_repository.assign(studentId, m_schoolYear, course->currentText(),
                             section->currentText(), &error)) {
        QMessageBox::warning(m_page, tr("Mover estudiante"), error);
        return;
    }
    refresh();
}

void CourseOrganizationController::unassignSelectedStudent()
{
    const qint64 studentId = selectedStudentId();
    if (studentId <= 0) {
        QMessageBox::information(m_page, tr("Quitar asignación"),
                                 tr("Selecciona un estudiante de la lista primero."));
        return;
    }
    auto it = std::find_if(m_students.cbegin(), m_students.cend(), [studentId](const auto &student) {
        return student.userId == studentId;
    });
    if (it == m_students.cend() || it->course.isEmpty())
        return;

    if (QMessageBox::question(m_page, tr("Quitar asignación"),
                              tr("¿Quitar a %1 de %2, sección %3?").arg(it->name, it->course, it->section))
        != QMessageBox::Yes)
        return;

    QString error;
    if (!m_repository.unassign(studentId, m_schoolYear, &error)) {
        QMessageBox::warning(m_page, tr("Quitar asignación"), error);
        return;
    }
    refresh();
}

qint64 CourseOrganizationController::selectedStudentId() const
{
    if (!m_table || !m_table->currentItem())
        return 0;
    const int row = m_table->currentRow();
    const auto *account = m_table->item(row, 0);
    return account ? account->data(Qt::UserRole).toLongLong() : 0;
}
