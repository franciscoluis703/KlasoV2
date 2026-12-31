#include "mainmenuwindow.h"
#include "classrooms_controller.h"
#include "menupagefactory.h"
#include "school_year_selector_controller.h"
#include "school_calendar_widget.h"
#include "rolemenu_coordinator.h"
#include "rolemenu_parent.h"
#include "rolemenu_student.h"
#include "rolemenu_teacher.h"

#include <QButtonGroup>
#include <QAction>
#include <QFrame>
#include <QHash>
#include <QKeyEvent>
#include <QLabel>
#include <QMenu>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QStackedWidget>
#include <QTimer>

namespace {

QWidget *createRoleMenu(UserRole role, QWidget *parent)
{
    switch (role) {
    case UserRole::Coordinator: return new CoordinatorRoleMenu(parent);
    case UserRole::Teacher:     return new TeacherRoleMenu(parent);
    case UserRole::Student:     return new StudentRoleMenu(parent);
    case UserRole::Parent:      return new ParentRoleMenu(parent);
    }
    return nullptr;
}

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

// Lo que hay en el menú del rol, leído por su ESTRUCTURA y no por los nombres de los botones:
// así renombrar un botón en Designer, o añadir una opción, no rompe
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
{
    // El host se crea en C++; los únicos formularios .ui de pantallas son login, registro y roles.
    setWindowTitle(tr("Menú principal"));
    resize(1231, 857);
    setRole(UserRole::Coordinator);
}

// Instala la pantalla completa del rol. El formulario de cada rol trae su cabecera, navegación y
// área de contenido; el comportamiento de navegación y sesión se mantiene compartido aquí.
void MainMenuWindow::setRole(UserRole role, const QString &userEmail, const QString &displayName,
                             const QString &accountId, const QString &curricularArea)
{
    m_gradeOrganizationController = nullptr;
    m_schoolCalendarWidget = nullptr;
    m_userEmail = userEmail.trimmed();
    m_curricularArea = curricularArea.trimmed();
    delete m_wideGroup;
    m_wideGroup = nullptr;
    delete m_narrowGroup;
    m_narrowGroup = nullptr;
    if (QWidget *oldScreen = takeCentralWidget()) {
        delete oldScreen;
        m_roleMenu = nullptr;
    }
    m_contentPages.clear();
    m_contentStack = nullptr;
    m_selectingFromFloatingSubmenu = false;
    m_roleMenu = createRoleMenu(role, this);
    if (!m_roleMenu) {
        qWarning("MainMenuWindow: no hay un diseño para el rol seleccionado");
        return;
    }

    auto *nameLabel = m_roleMenu->findChild<QLabel *>(QStringLiteral("label_4"));
    auto *idLabel = m_roleMenu->findChild<QLabel *>(QStringLiteral("profileIdLabel"));
    auto *areaLabel = m_roleMenu->findChild<QLabel *>(QStringLiteral("profileAreaLabel"));
    if (!nameLabel || !idLabel || !areaLabel)
        qWarning("MainMenuWindow: el encabezado del rol no contiene todos los datos del perfil");
    if (nameLabel) {
        const QString shownName = displayName.trimmed().isEmpty()
                                      ? tr("No disponible")
                                      : displayName.trimmed();
        nameLabel->setText(tr("Nombre: %1").arg(shownName));
        nameLabel->setWordWrap(true);
    }
    if (idLabel) {
        const QString shownId = accountId.trimmed().isEmpty()
                                    ? tr("No disponible")
                                    : accountId.trimmed();
        idLabel->setText(tr("ID: %1").arg(shownId));
        idLabel->setWordWrap(true);
    }
    if (areaLabel) {
        const QString shownArea = curricularArea.trimmed().isEmpty()
                                      ? tr("No especificada")
                                      : curricularArea.trimmed();
        areaLabel->setText(tr("Asignatura: %1").arg(shownArea));
        areaLabel->setWordWrap(true);
    }

    // Oculta la barra lateral de iconos al iniciar el menú para el rol seleccionado.
    // El widget se mantiene creado en el .ui para poder volver a mostrarlo desde la aplicación.
    if (QWidget *iconOnlyMenu = m_roleMenu->findChild<QWidget *>(QStringLiteral("icon_only_widget")))
        iconOnlyMenu->setHidden(true);

    setCentralWidget(m_roleMenu);
    m_lastOption = nullptr;
    m_restoringSelection = false;
    m_hasLogoutButton = false;
    setupSections();
    setupContentPages(role);
    setupSchoolYearSelector();
    setupOptionSelection();
    setupLogout();
}

// Mantiene los desplegables normales en el menú ancho y prepara popups para los iconos compactos.
// Los botones originales se conservan para leer sus textos y navegar a cada pantalla.
void MainMenuWindow::setupSections()
{
    const MenuStructure menu = readMenuStructure(this);
    for (const Section &section : menu.sections) {
        if (!section.head || !section.dropdown) {
            qWarning("MainMenuWindow: una sección del menú no tiene botón o desplegable; se omite");
            continue;
        }

        // El menú ancho conserva su comportamiento original: mostrar la lista debajo del encabezado.
        section.dropdown->setVisible(section.head->isChecked());

        // El icono compacto equivalente abre el mismo submenú junto a ese icono.
        const qsizetype entryIndex = menu.wideEntries.indexOf(section.head);
        if (entryIndex >= 0 && entryIndex < menu.narrowIcons.size()) {
            QPushButton *icon = menu.narrowIcons.at(entryIndex);
            connect(icon, &QPushButton::clicked, this,
                    [this, head = section.head, anchor = icon] {
                        showFloatingSubmenu(head, anchor);
                    });
        }
    }
}

void MainMenuWindow::showFloatingSubmenu(QPushButton *head, QPushButton *anchor)
{
    // Busca las opciones que el .ui agrupa dentro del desplegable de este encabezado.
    for (const Section &section : readMenuStructure(this).sections) {
        if (section.head != head || section.options.isEmpty())
            continue;

        auto *menu = new QMenu(m_roleMenu);
        menu->setAttribute(Qt::WA_DeleteOnClose);
        menu->setStyleSheet(QStringLiteral(
            "QMenu { background: #202938; color: #E2E8F0; border: 1px solid #334155; padding: 4px; }"
            "QMenu::item { padding: 9px 18px; border-radius: 5px; background: transparent; }"
            "QMenu::item:selected { background: rgba(42, 57, 50, 128); color: #E2E8F0; }"
            "QMenu::item:pressed { background: rgba(38, 54, 47, 128); }"));

        for (QPushButton *option : section.options) {
            QAction *action = menu->addAction(option->text());
            action->setCheckable(true);
            action->setChecked(option->isChecked());

            // Marcar el botón oculto ejecuta la navegación compartida sin abrir el desplegable ancho.
            connect(action, &QAction::triggered, this, [this, option] {
                m_selectingFromFloatingSubmenu = true;
                option->setChecked(true);
                m_selectingFromFloatingSubmenu = false;
            });
        }

        // Coloca el popup justo a la derecha del botón ancho o compacto que se pulsó.
        menu->popup(anchor->mapToGlobal(QPoint(anchor->width() + 4, 0)));
        return;
    }
}

void MainMenuWindow::setupContentPages(UserRole role)
{
    m_contentStack = m_roleMenu->findChild<QStackedWidget *>(QStringLiteral("stackedWidget"));
    if (!m_contentStack) {
        qWarning("MainMenuWindow: la interfaz del rol no contiene stackedWidget");
        return;
    }

    for (int index = m_contentStack->count() - 1; index >= 0; --index) {
        QWidget *page = m_contentStack->widget(index);
        if (page->property("pageId").toString() == QStringLiteral("institution_2")) {
            m_contentStack->removeWidget(page);
            delete page;
        }
    }

    // Las páginas declaradas en el .ui se registran primero para que Designer y la aplicación
    // usen exactamente los mismos widgets. La fábrica solo completa páginas ausentes.
    for (int index = 0; index < m_contentStack->count(); ++index) {
        QWidget *page = m_contentStack->widget(index);
        const QString pageId = page->property("pageId").toString();
        if (pageId.isEmpty())
            continue;
        if (pageId == QStringLiteral("school_calendar")) {
            auto *calendar = new SchoolCalendarWidget(m_schoolCalendarRepository, m_userEmail,
                m_curricularArea, m_selectedSchoolYear,
                role == UserRole::Teacher || role == UserRole::Coordinator,
                m_contentStack);
            m_contentStack->removeWidget(page);
            m_contentStack->insertWidget(index, calendar);
            delete page;
            m_contentPages.insert(pageId, calendar);
            m_schoolCalendarWidget = calendar;
            continue;
        }
        m_contentPages.insert(pageId, page);
        MenuPageFactory::setupPage(page, pageId);
        if (role == UserRole::Teacher && pageId == QStringLiteral("grade_organization"))
            m_gradeOrganizationController = new CourseOrganizationController(
                page, m_courseRosterRepository, m_selectedSchoolYear);
    }

    const MenuStructure menu = readMenuStructure(this);
    auto addPage = [this, role](QPushButton *button) {
        if (!button || m_contentPages.contains(button->objectName()))
            return;
        if (button->objectName() == QStringLiteral("school_calendar")) {
            auto *calendar = new SchoolCalendarWidget(m_schoolCalendarRepository, m_userEmail,
                m_curricularArea, m_selectedSchoolYear,
                role == UserRole::Teacher || role == UserRole::Coordinator,
                m_contentStack);
            m_contentPages.insert(button->objectName(), calendar);
            m_contentStack->addWidget(calendar);
            m_schoolCalendarWidget = calendar;
            return;
        }
        QWidget *page = MenuPageFactory::createPage(button->objectName(), role, m_contentStack);
        if (!page)
            return;
        m_contentPages.insert(button->objectName(), page);
        m_contentStack->addWidget(page);
        MenuPageFactory::setupPage(page, button->objectName());
        if (role == UserRole::Teacher
            && button->objectName() == QStringLiteral("grade_organization"))
            m_gradeOrganizationController = new CourseOrganizationController(
                page, m_courseRosterRepository, m_selectedSchoolYear);
    };

    for (qsizetype i = 0; i < menu.wideEntries.size(); ++i) {
        QPushButton *entry = menu.wideEntries.at(i);
        const qsizetype sectionIndex = menu.sectionOfHead.value(entry, -1);
        const bool isSignOut = i == menu.wideEntries.size() - 1 && !menu.isHead(entry);
        const bool isInstitutionSection = entry->objectName() == QStringLiteral("institution_2");
        if (!isSignOut && !isInstitutionSection)
            addPage(entry);

        if (sectionIndex < 0)
            continue;
        const Section &section = menu.sections.at(sectionIndex);
        for (QPushButton *option : section.options)
            addPage(option);

        if (isInstitutionSection)
            continue;
        const QString sectionPageId = entry->objectName();
        connect(entry, &QPushButton::toggled, this,
                [this, sectionPageId](bool checked) {
                    if (checked)
                        showContentPage(sectionPageId);
                });
    }

    if (!menu.wideEntries.isEmpty())
        showContentPage(menu.wideEntries.first()->objectName());
}

void MainMenuWindow::setupSchoolYearSelector()
{
    new SchoolYearSelectorController(
        m_roleMenu, m_schoolYearRepository, m_selectedSchoolYear,
        [this](const QString &schoolYear) {
            m_selectedSchoolYear = schoolYear;
            if (m_gradeOrganizationController)
                m_gradeOrganizationController->setSchoolYear(schoolYear);
            if (m_schoolCalendarWidget)
                m_schoolCalendarWidget->setSchoolYear(schoolYear);
        });
}

void MainMenuWindow::showContentPage(const QString &pageId)
{
    if (m_contentStack)
        if (QWidget *page = m_contentPages.value(pageId))
            m_contentStack->setCurrentWidget(page);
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

    m_wideGroup = new QButtonGroup(this);       // exclusivo: una opción marcada a la vez
    m_narrowGroup = new QButtonGroup(this);
    QButtonGroup *wideGroup = m_wideGroup;
    QButtonGroup *narrowGroup = m_narrowGroup;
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

    // Opción elegida en la barra ancha (o cambiada desde código) -> el mismo icono en la estrecha.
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
                    if (!m_selectingFromFloatingSubmenu && !head->isChecked())
                        head->setChecked(true);
                showContentPage(wide->objectName());
                if (scroll) {   // el desplegable recién abierto aún no tiene su tamaño: se espera un instante
                    QTimer::singleShot(0, scroll, [scroll, wide = QPointer<QAbstractButton>(wide)] {
                        if (scroll && wide)
                            scroll->ensureWidgetVisible(wide, 0, 0);
                    });
                }
            });
    // Un icono compacto de opción simple selecciona su página al marcarse. Los iconos de sección
    // quedan para abrir el popup y no cambian la página hasta que se elige una opción.
    connect(narrowGroup, &QButtonGroup::buttonToggled, this,
            [wideGroup, narrowOf, firstWideOf, headOf](QAbstractButton *narrow, bool checked) {
                if (!checked)
                    return;
                QAbstractButton *current = wideGroup->checkedButton();
                if (current && narrowOf.value(current) == narrow)
                    return;
                if (auto *wide = firstWideOf.value(narrow)) {
                    // El icono de una sección abre su popup; no selecciona la primera opción antes.
                    if (headOf.contains(wide))
                        return;
                    wide->setChecked(true);
                }
            });

    // Al cerrar sesión se vuelve a la primera entrada (Dashboard), para que Sign out no siga
    // marcado al volver a entrar.
    if (!menu.wideEntries.isEmpty() && !menu.isHead(menu.wideEntries.first())) {
        QPushButton *home = menu.wideEntries.first();
        connect(this, &MainMenuWindow::logoutRequested, home, [home] { home->setChecked(true); });
    }

    // Estado inicial: el que trae el diseño (Dashboard); la barra estrecha lo copia.
    if (QAbstractButton *current = wideGroup->checkedButton()) {
        m_lastOption = current;
        if (auto *narrow = narrowOf.value(current))
            narrow->setChecked(true);
    }
}

// Conecta los botones de salida por nombre o texto, sin depender de su posición en el diseño.
void MainMenuWindow::setupLogout()
{
    for (QPushButton *button : m_roleMenu->findChildren<QPushButton *>()) {
        const QString objectName = button->objectName();
        const bool namedLogout = objectName.compare(QStringLiteral("logoutButton"),
                                                     Qt::CaseInsensitive) == 0
                                 || objectName.startsWith(QStringLiteral("singout"),
                                                          Qt::CaseInsensitive);
        const bool labeledLogout = button->text().trimmed().compare(
                                       QStringLiteral("Sign out"), Qt::CaseInsensitive) == 0
                                   || button->toolTip().trimmed().compare(
                                       QStringLiteral("Sign out"), Qt::CaseInsensitive) == 0;
        if (!namedLogout && !labeledLogout)
            continue;
        m_hasLogoutButton = true;
        connect(button, &QPushButton::clicked, this, &MainMenuWindow::requestLogout);
    }
}

void MainMenuWindow::requestLogout()
{
    emit logoutRequested();
}

MainMenuWindow::~MainMenuWindow() = default;

void MainMenuWindow::keyPressEvent(QKeyEvent *event)
{
    // Salida de emergencia solo si el diseño no tiene ningún botón de cerrar sesión.
    if (!m_hasLogoutButton && event->key() == Qt::Key_Escape) {
        emit logoutRequested();
        return;
    }
    QMainWindow::keyPressEvent(event);
}
