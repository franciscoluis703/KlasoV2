#include "mainmenuwindow.h"
#include "ui_mainmenuwindow.h"

#include <QButtonGroup>
#include <QHash>
#include <QKeyEvent>
#include <QPushButton>

namespace {

// Botón de cada sección y el desplegable que abre.
const struct { const char *head; const char *dropdown; } kSections[] = {
    {"pushButton_13", "student_dropdown"},
    {"pushButton_14", "teacher_dropdown"},
    {"pushButton_15", "coordinator_dropdown"},
};

} // namespace

MainMenuWindow::MainMenuWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainMenuWindow)
{
    ui->setupUi(this);
    setupSections();
    setupOptionSelection();

    if (auto *logoutButton = findChild<QPushButton *>(QStringLiteral("logoutButton"))) {
        m_hasLogoutButton = true;
        connect(logoutButton, &QPushButton::clicked, this, &MainMenuWindow::logoutRequested);
    }
}

// Los desplegables parten cerrados (el botón de cada sección está sin marcar). Abrirlos y
// cerrarlos lo hace la conexión toggled -> setVisible del .ui; aquí solo se fija el estado
// inicial, para que Designer pueda seguir mostrándolos abiertos al editar.
void MainMenuWindow::setupSections()
{
    for (const auto &section : kSections) {
        auto *head = findChild<QPushButton *>(QLatin1String(section.head));
        auto *dropdown = findChild<QWidget *>(QLatin1String(section.dropdown));
        if (!head || !dropdown) {
            qWarning("MainMenuWindow: falta %s o %s en el diseño; se omite esa sección",
                     section.head, section.dropdown);
            continue;
        }
        dropdown->setVisible(head->isChecked());
    }
}

// Cada fila: una opción de la barra ancha y el icono de la barra estrecha que la
// representa (las opciones de una sección comparten el icono de la sección). La
// primera opción de cada icono es la que se selecciona al pulsar ese icono.
void MainMenuWindow::setupOptionSelection()
{
    static const struct { const char *wide; const char *narrow; } rows[] = {
        {"pushButton_2", "pushButton"},     // Dashboard
        {"pushButton_12", "pushButton_4"},  // Institution
        {"pushButton_18", "pushButton_5"},  // Students: Student information
        {"pushButton_19", "pushButton_5"},  //          Student evaluations
        {"pushButton_20", "pushButton_5"},  //          Student assignments
        {"pushButton_28", "pushButton_5"},  //          Final student grades
        {"pushButton_21", "pushButton_6"},  // Teacher: Planning
        {"pushButton_22", "pushButton_6"},  //          Anecdotal record
        {"pushButton_23", "pushButton_6"},  //          Class schedule
        {"pushButton_27", "pushButton_6"},  //          School calendar
        {"pushButton_24", "pushButton_7"},  // Coordinator: Student information
        {"pushButton_25", "pushButton_7"},  //              Student payments
        {"pushButton_16", "pushButton_10"}, // Settings
        {"pushButton_17", "pushButton_11"}, // Sign out (se marca como las demás opciones)
    };

    auto *wideGroup = new QButtonGroup(this);   // exclusivo: una opción marcada a la vez
    auto *narrowGroup = new QButtonGroup(this);
    QHash<QAbstractButton *, QAbstractButton *> narrowOf;    // opción ancha -> su icono
    QHash<QAbstractButton *, QAbstractButton *> firstWideOf; // icono -> su primera opción

    for (const auto &row : rows) {
        auto *wide = findChild<QPushButton *>(QLatin1String(row.wide));
        auto *narrow = findChild<QPushButton *>(QLatin1String(row.narrow));
        if (!wide || !narrow) {
            qWarning("MainMenuWindow: falta el botón %s o %s en el diseño; se omite esa opción",
                     row.wide, row.narrow);
            continue;
        }
        wide->setCheckable(true);
        narrow->setCheckable(true);
        wideGroup->addButton(wide);
        narrowGroup->addButton(narrow);
        narrowOf.insert(wide, narrow);
        if (!firstWideOf.contains(narrow))
            firstWideOf.insert(narrow, wide);
    }

    // Desplegable -> botón que lo abre, para abrirlo si se selecciona una opción de dentro.
    QHash<QWidget *, QAbstractButton *> headOf;
    for (const auto &section : kSections) {
        auto *head = findChild<QPushButton *>(QLatin1String(section.head));
        auto *dropdown = findChild<QWidget *>(QLatin1String(section.dropdown));
        if (head && dropdown)
            headOf.insert(dropdown, head);
    }

    // Opción elegida en la barra ancha (o cambiada desde código) -> el mismo icono en la
    // estrecha, y su desplegable abierto.
    connect(wideGroup, &QButtonGroup::buttonToggled, this,
            [narrowOf, headOf](QAbstractButton *wide, bool checked) {
                if (!checked)
                    return;
                if (auto *narrow = narrowOf.value(wide))
                    narrow->setChecked(true);
                if (auto *head = headOf.value(wide->parentWidget()))
                    if (!head->isChecked())
                        head->setChecked(true);
            });
    // Icono pulsado en la barra estrecha -> su opción en la ancha (si ya hay una opción de esa
    // sección marcada, se queda como está).
    connect(narrowGroup, &QButtonGroup::buttonClicked, this,
            [wideGroup, narrowOf, firstWideOf](QAbstractButton *narrow) {
                QAbstractButton *current = wideGroup->checkedButton();
                if (current && narrowOf.value(current) == narrow)
                    return;
                if (auto *wide = firstWideOf.value(narrow))
                    wide->setChecked(true);
            });

    // Al cerrar sesión se vuelve a Dashboard, para que Sign out no siga marcado al volver a entrar.
    if (auto *home = findChild<QPushButton *>(QStringLiteral("pushButton_2")))
        connect(this, &MainMenuWindow::logoutRequested, this, [home] { home->setChecked(true); });

    // Estado inicial: el que trae el diseño (Dashboard); la barra estrecha lo copia.
    if (QAbstractButton *current = wideGroup->checkedButton())
        if (auto *narrow = narrowOf.value(current))
            narrow->setChecked(true);
}

MainMenuWindow::~MainMenuWindow()
{
    delete ui;
}

void MainMenuWindow::keyPressEvent(QKeyEvent *event)
{
    // Salida de emergencia mientras el diseño no tenga botón de cerrar sesión.
    if (!m_hasLogoutButton && event->key() == Qt::Key_Escape) {
        emit logoutRequested();
        return;
    }
    QMainWindow::keyPressEvent(event);
}
