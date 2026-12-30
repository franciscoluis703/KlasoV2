#include "parent_or_mother_grades.h"

#include <QLabel>
#include <QVBoxLayout>

ParentOrMotherGradesPage::ParentOrMotherGradesPage(QWidget *parent)
    : QWidget(parent)
{
    // El módulo conserva su estructura C++ y presenta una base visual sencilla.
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(12);

    auto *titleLabel = new QLabel(tr("Calificaciones"), this);
    titleLabel->setStyleSheet(QStringLiteral("font-size: 24px; font-weight: 700; color: #0F172A;"));
    layout->addWidget(titleLabel);

    auto *descriptionLabel = new QLabel(tr("Resultados académicos compartidos por la escuela."), this);
    descriptionLabel->setWordWrap(true);
    descriptionLabel->setStyleSheet(QStringLiteral("font-size: 13px; color: #64748B;"));
    layout->addWidget(descriptionLabel);
    layout->addStretch();
}
