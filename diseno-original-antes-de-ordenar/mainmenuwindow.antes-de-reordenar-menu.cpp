#include "mainmenuwindow.h"
#include "ui_mainmenuwindow.h"

#include <QButtonGroup>
#include <QHash>
#include <QKeyEvent>
#include <QMessageBox>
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

    // Sign out (barra ancha y estrecha) y, si el diseño lo trae, un botón "logoutButton":
    // todos preguntan antes de cerrar sesión.
    for (const char *name : {"pushButton_17", "pushButton_11", "logoutButton"}) {
        if (auto *button = findChild<QPushButton *>(QLatin1String(name))) {
            m_hasLogoutButton = true;
            connect(button, &QPushButton::clicked, this, &MainMenuWindow::requestLogout);
        }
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
    QAbstractButton *signOut = findChild<QPushButton *>(QStringLiteral("pushButton_17"));
    connect(wideGroup, &QButtonGroup::buttonToggled, this,
            [this, signOut, narrowOf, headOf](QAbstractButton *wide, bool checked) {
                if (!checked)
                    return;
                if (wide != signOut)
                    m_lastOption = wide; // a esta opción se vuelve si el usuario dice «No» al salir
                if (auto *narrow = narrowOf.value(wide))
                    narrow->setChecked(true);
                if (!m_restoringSelection)
                    if (auto *head = headOf.value(wide->parentWidget()))
                        if (!head->isChecked())
                            head->setChecked(true);
            });
    // Icono marcado en la barra estrecha -> su opción en la ancha (si ya hay una opción de esa
    // sección marcada, se queda como está). Se hace al marcarse el icono y no al terminar el
    // clic: Qt avisa primero al propio botón (Sign out abre su pregunta) y después al grupo, y
    // copiar la selección tan tarde la dejaría marcada otra vez después de contestar.
    connect(narrowGroup, &QButtonGroup::buttonToggled, this,
            [wideGroup, narrowOf, firstWideOf](QAbstractButton *narrow, bool checked) {
                if (!checked)
                    return;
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
    if (QAbstractButton *current = wideGroup->checkedButton()) {
        m_lastOption = current;
        if (auto *narrow = narrowOf.value(current))
            narrow->setChecked(true);
    }
}

void MainMenuWindow::requestLogout()
{
    if (confirmLogout()) {
        emit logoutRequested();
        return;
    }
    // «No»: Sign out se desmarca devolviendo la selección a donde estaba (sin reabrir un
    // desplegable que el usuario haya cerrado mientras tanto).
    if (m_lastOption) {
        m_restoringSelection = true;
        m_lastOption->setChecked(true);
        m_restoringSelection = false;
    }
}

bool MainMenuWindow::confirmLogout()
{
    QMessageBox box(QMessageBox::Question, tr("Cerrar sesión"),
                    tr("¿Estás seguro de que quieres cerrar sesión?"),
                    QMessageBox::Yes | QMessageBox::No, this);
    box.setObjectName(QStringLiteral("logoutConfirmBox"));
    box.setInformativeText(tr("Volverás a la pantalla de inicio de sesión."));
    box.button(QMessageBox::Yes)->setText(tr("Sí"));
    box.button(QMessageBox::No)->setText(tr("No"));
    // Lo seguro por defecto: Intro o Esc no cierran la sesión.
    box.setDefaultButton(QMessageBox::No);
    box.setEscapeButton(QMessageBox::No);
    return box.exec() == QMessageBox::Yes;
}

MainMenuWindow::~MainMenuWindow()
{
    delete ui;
}

void MainMenuWindow::keyPressEvent(QKeyEvent *event)
{
    // Salida de emergencia solo si el diseño no tiene ningún botón de cerrar sesión.
    if (!m_hasLogoutButton && event->key() == Qt::Key_Escape) {
        emit logoutRequested();
        return;
    }
    QMainWindow::keyPressEvent(event);
}
