#include "school_year_selector_controller.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QWidget>

#include <utility>

SchoolYearSelectorController::SchoolYearSelectorController(
    QWidget *roleMenu, SchoolYearRepository &repository,
    const QString &preferredYear, YearChanged onYearChanged)
    : QObject(roleMenu)
    , m_roleMenu(roleMenu)
    , m_repository(repository)
    , m_selector(roleMenu->findChild<QComboBox *>(QStringLiteral("schoolYearSelector")))
    , m_createButton(roleMenu->findChild<QPushButton *>(QStringLiteral("addSchoolYearButton")))
    , m_onYearChanged(std::move(onYearChanged))
{
    if (!m_selector)
        return;

    reloadYears(preferredYear);
    connect(m_selector, &QComboBox::currentTextChanged, this, [this](const QString &year) {
        if (m_onYearChanged)
            m_onYearChanged(year);
    });

    if (m_createButton) {
        connect(m_createButton, &QPushButton::clicked, this, [this] { createSchoolYear(); });
    }
    if (m_onYearChanged && !m_selector->currentText().isEmpty())
        m_onYearChanged(m_selector->currentText());
}

void SchoolYearSelectorController::reloadYears(const QString &preferredYear)
{
    QString error;
    const QStringList yearList = m_repository.years(&error);
    if (!error.isEmpty()) {
        QMessageBox::warning(m_roleMenu, tr("School Year"),
                             tr("No se pudo cargar la lista de años escolares.\n%1").arg(error));
        return;
    }

    const QSignalBlocker blocker(m_selector);
    m_selector->clear();
    m_selector->addItems(yearList);
    int index = m_selector->findText(preferredYear);
    if (index < 0 && !yearList.isEmpty())
        index = m_selector->count() - 1;
    if (index >= 0)
        m_selector->setCurrentIndex(index);
}

void SchoolYearSelectorController::createSchoolYear()
{
    QString error;
    const QStringList existingYears = m_repository.years(&error);
    if (!error.isEmpty()) {
        QMessageBox::warning(m_roleMenu, tr("Crear año escolar"), error);
        return;
    }

    int nextYear = 2026;
    for (const QString &year : existingYears) {
        const int startYear = year.section(QLatin1Char('-'), 0, 0).toInt();
        nextYear = qMax(nextYear, startYear + 1);
    }

    QDialog dialog(m_roleMenu);
    dialog.setWindowTitle(tr("Crear año escolar"));
    dialog.setMinimumWidth(390);
    auto *layout = new QVBoxLayout(&dialog);
    auto *form = new QFormLayout;
    form->setSpacing(12);
    auto *startYear = new QSpinBox(&dialog);
    startYear->setRange(2000, 2099);
    startYear->setValue(nextYear);
    startYear->setMinimumHeight(34);
    auto *preview = new QLabel(&dialog);
    preview->setStyleSheet(QStringLiteral("font-weight: 600; color: #334155;"));
    auto updatePreview = [startYear, preview] {
        preview->setText(QStringLiteral("%1-%2").arg(startYear->value()).arg(startYear->value() + 1));
    };
    updatePreview();
    connect(startYear, qOverload<int>(&QSpinBox::valueChanged), &dialog,
            [updatePreview](int) { updatePreview(); });
    form->addRow(tr("Año inicial"), startYear);
    form->addRow(tr("Año escolar"), preview);
    layout->addLayout(form);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Save)->setText(tr("Crear"));
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QString createdYear;
    if (!m_repository.create(startYear->value(), &createdYear, &error)) {
        QMessageBox::warning(m_roleMenu, tr("Crear año escolar"), error);
        return;
    }
    reloadYears(createdYear);
    if (m_onYearChanged)
        m_onYearChanged(createdYear);
}
