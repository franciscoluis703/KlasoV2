#include "mainmenuwindow.h"
#include "ui_mainmenuwindow.h"

#include <QButtonGroup>
#include <QFrame>
#include <QHash>
#include <QKeyEvent>
#include <QMessageBox>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>

namespace {

// Un QFrame a secas. Un QScrollArea también es un QFrame, y aquí no cuenta.
bool isPlainFrame(const QObject *object)
{
    return object && object->metaObject() == &QFrame::staticMetaObject;
}

bool hasPlainFrameChild(const QObject *object)
{
    for (const QObject *child : object->children())
        if (isPlainFrame(child))
            return true;
    return false;
}

// Una sección de la barra ancha: su botón (marcado = desplegable abierto) y lo que hay dentro.
struct Section {
    QWidget *frame = nullptr;         // el QFrame de la sección (botón + desplegable)
    QPushButton *head = nullptr;
    QWidget *dropdown = nullptr;
    QList<QPushButton *> options;
};

// Lo que hay en el diseño (mainmenuwindow.ui), leído por su ESTRUCTURA y no por los nombres de
// los botones: así renombrar un botón en Designer, o añadir una opción o una sección, no rompe
// nada. La forma que espera:
//   menuContainer          barra ancha (los botones pueden estar dentro de un QScrollArea)
//     botón suelto         Dashboard, Settings, Sign out: una opción por sí solos
//     QFrame (sección)     un botón (el de la sección) + un QFrame (el desplegable) con las opciones
//   icon_only_widget       barra estrecha: un botón por cada entrada de la ancha, en el mismo orden
struct MenuStructure {
    QList<QPushButton *> wideEntries;   // botones sueltos y botón de cada sección, en orden
    QList<QPushButton *> narrowIcons;   // un icono por cada una de las anteriores
    QList<Section> sections;
    QHash<QPushButton *, qsizetype> sectionOfHead;   // botón de sección -> posición en sections

    bool isHead(QPushButton *button) const { return sectionOfHead.contains(button); }
};

MenuStructure readMenuStructure(const QWidget *window)
{
    MenuStructure menu;
    if (const auto *bar = window->findChild<QWidget *>(QStringLiteral("icon_only_widget")))
        menu.narrowIcons = bar->findChildren<QPushButton *>();

    const auto *wide = window->findChild<QWidget *>(QStringLiteral("menuContainer"));
    if (!wide)
        return menu;

    QHash<const QObject *, qsizetype> sectionOfFrame;   // marco de la sección -> posición
    auto sectionIn = [&](const QObject *frame) -> Section & {
        auto it = sectionOfFrame.constFind(frame);
        if (it == sectionOfFrame.constEnd()) {
            menu.sections.append(Section());
            it = sectionOfFrame.insert(frame, menu.sections.size() - 1);
        }
        return menu.sections[it.value()];
    };

    // findChildren recorre en el orden del diseño (el mismo en que se ven los botones).
    for (QPushButton *button : wide->findChildren<QPushButton *>()) {
        QWidget *parent = button->parentWidget();
        if (isPlainFrame(parent) && isPlainFrame(parent->parentWidget())) {
            // Opción de un desplegable: un QFrame dentro del QFrame de la sección.
            Section &section = sectionIn(parent->parentWidget());
            section.frame = parent->parentWidget();
            section.dropdown = parent;
            section.options.append(button);
        } else if (isPlainFrame(parent) && hasPlainFrameChild(parent)) {
            // Botón de una sección: está en el QFrame de la sección, junto a su desplegable.
            Section &section = sectionIn(parent);
            section.frame = parent;
            section.head = button;
            for (QObject *child : parent->children())
                if (isPlainFrame(child))
                    section.dropdown = static_cast<QWidget *>(child);
            menu.wideEntries.append(button);
            menu.sectionOfHead.insert(button, sectionOfFrame.value(parent));
        } else {
            menu.wideEntries.append(button);   // botón suelto
        }
    }
    return menu;
}

} // namespace

MainMenuWindow::MainMenuWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainMenuWindow)
{
    ui->setupUi(this);
    setupSections();
    setupOptionSelection();
    setupLogout();
}

// Deja solo la sección del rol (y su icono en la barra estrecha) y reinicia el menú. Dashboard,
// Settings y Sign out no pertenecen a ninguna sección y los ven todos los roles.
void MainMenuWindow::setRole(UserRole role)
{
    const MenuStructure menu = readMenuStructure(this);
    const bool mirrored = menu.wideEntries.size() == menu.narrowIcons.size();

    for (qsizetype i = 0; i < menu.wideEntries.size(); ++i) {
        QPushButton *entry = menu.wideEntries.at(i);
        const qsizetype sectionIndex = menu.sectionOfHead.value(entry, -1);
        if (sectionIndex < 0)
            continue;
        const Section &section = menu.sections.at(sectionIndex);
        const QVariant owner = section.frame->property("userRole");
        if (!owner.isValid()) {
            qWarning("MainMenuWindow: la sección «%s» no tiene la propiedad userRole en el diseño; "
                     "no la verá ningún rol", qPrintable(entry->text()));
        }
        const bool visible = owner.toString() == UserRoles::id(role);
        section.frame->setVisible(visible);
        if (mirrored)
            menu.narrowIcons.at(i)->setVisible(visible);
        entry->setChecked(false); // desplegable cerrado (la conexión toggled -> setVisible del .ui)
    }

    // Sesión nueva: Dashboard marcado y el menú arriba del todo.
    if (!menu.wideEntries.isEmpty() && !menu.isHead(menu.wideEntries.first()))
        menu.wideEntries.first()->setChecked(true);
    if (const auto *wide = findChild<QWidget *>(QStringLiteral("menuContainer")))
        if (auto *scroll = wide->findChild<QScrollArea *>())
            scroll->verticalScrollBar()->setValue(0);
}

// Los desplegables parten cerrados (el botón de cada sección está sin marcar). Abrirlos y
// cerrarlos lo hace la conexión toggled -> setVisible del .ui; aquí solo se fija el estado
// inicial, para que Designer pueda seguir mostrándolos abiertos al editar.
void MainMenuWindow::setupSections()
{
    for (const Section &section : readMenuStructure(this).sections) {
        if (!section.head || !section.dropdown) {
            qWarning("MainMenuWindow: una sección del menú no tiene botón o desplegable; se omite");
            continue;
        }
        section.dropdown->setVisible(section.head->isChecked());
    }
}

// Qué opción está marcada en cada barra, y que las dos barras muestren siempre la misma. Las
// entradas de la barra ancha y los iconos de la estrecha se emparejan por su posición; las
// opciones de una sección comparten el icono de la sección, y la primera es la que se
// selecciona al pulsar ese icono.
void MainMenuWindow::setupOptionSelection()
{
    const MenuStructure menu = readMenuStructure(this);
    const bool mirrored = menu.wideEntries.size() == menu.narrowIcons.size();
    if (!mirrored) {
        qWarning("MainMenuWindow: la barra ancha tiene %lld entradas y la estrecha %lld iconos; "
                 "tienen que ser las mismas y en el mismo orden. Las barras no se sincronizan.",
                 static_cast<long long>(menu.wideEntries.size()),
                 static_cast<long long>(menu.narrowIcons.size()));
    }

    auto *wideGroup = new QButtonGroup(this);   // exclusivo: una opción marcada a la vez
    auto *narrowGroup = new QButtonGroup(this);
    QHash<QAbstractButton *, QAbstractButton *> narrowOf;    // opción ancha -> su icono
    QHash<QAbstractButton *, QAbstractButton *> firstWideOf; // icono -> su primera opción
    QHash<QAbstractButton *, QAbstractButton *> headOf;      // opción -> botón de su sección

    for (qsizetype i = 0; i < menu.wideEntries.size(); ++i) {
        QPushButton *entry = menu.wideEntries.at(i);
        QPushButton *icon = mirrored ? menu.narrowIcons.at(i) : nullptr;
        const qsizetype sectionIndex = menu.sectionOfHead.value(entry, -1);
        const QList<QPushButton *> options = sectionIndex >= 0 ? menu.sections.at(sectionIndex).options
                                                               : QList<QPushButton *>{entry};
        if (icon && !options.isEmpty()) {
            icon->setCheckable(true);
            narrowGroup->addButton(icon);
            firstWideOf.insert(icon, options.first());
        }
        for (QPushButton *option : options) {
            option->setCheckable(true);
            wideGroup->addButton(option);
            if (icon)
                narrowOf.insert(option, icon);
            if (sectionIndex >= 0)
                headOf.insert(option, entry);
        }
    }

    // Sign out es la última entrada del menú (si no es una sección).
    QAbstractButton *signOut = nullptr;
    if (!menu.wideEntries.isEmpty() && !menu.isHead(menu.wideEntries.last()))
        signOut = menu.wideEntries.last();

    // Con tantas secciones abiertas el menú no cabe y se desplaza: la opción elegida se trae a la vista.
    QPointer<QScrollArea> scroll;
    if (const auto *wide = findChild<QWidget *>(QStringLiteral("menuContainer")))
        scroll = wide->findChild<QScrollArea *>();

    // Opción elegida en la barra ancha (o cambiada desde código) -> el mismo icono en la
    // estrecha, y su desplegable abierto.
    connect(wideGroup, &QButtonGroup::buttonToggled, this,
            [this, signOut, narrowOf, headOf, scroll](QAbstractButton *wide, bool checked) {
                if (!checked)
                    return;
                if (wide != signOut)
                    m_lastOption = wide; // a esta opción se vuelve si el usuario dice «No» al salir
                if (auto *narrow = narrowOf.value(wide))
                    narrow->setChecked(true);
                if (m_restoringSelection)
                    return;
                if (auto *head = headOf.value(wide))
                    if (!head->isChecked())
                        head->setChecked(true);
                if (scroll) {   // el desplegable recién abierto aún no tiene su tamaño: se espera un instante
                    QTimer::singleShot(0, scroll, [scroll, wide = QPointer<QAbstractButton>(wide)] {
                        if (scroll && wide)
                            scroll->ensureWidgetVisible(wide, 0, 0);
                    });
                }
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

    // Al cerrar sesión se vuelve a la primera entrada (Dashboard), para que Sign out no siga
    // marcado al volver a entrar.
    if (!menu.wideEntries.isEmpty() && !menu.isHead(menu.wideEntries.first())) {
        QPushButton *home = menu.wideEntries.first();
        connect(this, &MainMenuWindow::logoutRequested, this, [home] { home->setChecked(true); });
    }

    // Estado inicial: el que trae el diseño (Dashboard); la barra estrecha lo copia.
    if (QAbstractButton *current = wideGroup->checkedButton()) {
        m_lastOption = current;
        if (auto *narrow = narrowOf.value(current))
            narrow->setChecked(true);
    }
}

// Los dos botones Sign out (barra ancha y estrecha: la última entrada de cada una) y, si el
// diseño lo trae, un botón llamado logoutButton preguntan antes de cerrar sesión.
void MainMenuWindow::setupLogout()
{
    const MenuStructure menu = readMenuStructure(this);
    QList<QPushButton *> buttons;
    if (!menu.wideEntries.isEmpty() && !menu.isHead(menu.wideEntries.last()))
        buttons.append(menu.wideEntries.last());
    if (!menu.narrowIcons.isEmpty())
        buttons.append(menu.narrowIcons.last());
    if (auto *extra = findChild<QPushButton *>(QStringLiteral("logoutButton")))
        buttons.append(extra);

    for (QPushButton *button : std::as_const(buttons)) {
        m_hasLogoutButton = true;
        connect(button, &QPushButton::clicked, this, &MainMenuWindow::requestLogout);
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
