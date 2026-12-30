#ifndef MAINMENUWINDOW_H
#define MAINMENUWINDOW_H

#include "userrole.h"
#include "course_roster_repository.h"
#include "school_calendar_repository.h"
#include "school_year_repository.h"

#include <QHash>
#include <QMainWindow>

class QAbstractButton;
class QButtonGroup;
class QKeyEvent;
class QPushButton;
class QStackedWidget;
class QWidget;
class CourseOrganizationController;
class SchoolCalendarWidget;

// Esta clase crea el host de ventana en C++. Cada rol carga el formulario de pantalla que le
// corresponde; aquí se conserva el comportamiento compartido de navegación y sesión.
//
// Todos los roles comparten Dashboard, Settings y Sign out. Coordinator y Teacher también
// tienen Institution; Coordinator tiene su sección, Teacher la suya, y Student y Parent tienen
// sus secciones respectivas. El formulario de cada rol define ese orden en ambas barras.
//
// setRole() instala el diseño del rol y empieza de cero: submenús flotantes cerrados, Dashboard
// marcado y el menú arriba del todo. main.cpp lo llama en cada inicio de sesión.
//
// Esta clase lee el diseño por su ESTRUCTURA, no por los nombres de los botones, así que
// renombrar un botón en Designer no la rompe. Para cambiar un rol se edita su formulario de
// pantalla; la lógica permanece compartida. Las entradas de la barra ancha
// y los iconos de la estrecha tienen que estar en el mismo orden.
//
// Cerrar sesión: Sign out, que es la ÚLTIMA entrada de cada barra, emite logoutRequested()
// y main.cpp lleva al inicio de sesión. También vale un botón con objectName "logoutButton"
// (QPushButton), que se comporta igual. Solo si el .ui no tuviera ninguno de esos botones,
// la tecla Esc cierra sesión para que la pantalla no sea un callejón sin salida.
//
// Submenús flotantes: solo se abren al pulsar el icono compacto de una sección. Sus opciones
// aparecen en un QMenu junto al icono y salen de los botones agrupados en el formulario del rol.
// El menú ancho conserva sus desplegables normales debajo de los encabezados.
//
// Opción seleccionada: en cada barra solo una opción está marcada a la vez (el color lo
// pone la hoja de estilos del .ui, estado :checked) y las dos barras muestran siempre la
// misma. Pulsar el icono de una sección abre el popup; al elegir una opción se actualiza la
// selección en ambas barras. Los botones de sección de la barra ancha no son opciones:
// solo abren y cierran su desplegable. Sign out sí se marca como cualquier otra opción
// mientras se contesta la pregunta; al cerrar sesión la selección vuelve a Dashboard. Si una
// opción se elige en el menú flotante, la barra ancha y la estrecha se actualizan juntas.
//
// Esta clase administra las vistas del menú y emite logoutRequested(); main.cpp decide cuándo
// volver al login.
class MainMenuWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainMenuWindow(QWidget *parent = nullptr);
    ~MainMenuWindow() override;

    // Instala la interfaz propia del rol y reinicia el estado de navegación.
    void setRole(UserRole role, const QString &userEmail = QString(),
                 const QString &displayName = QString(), const QString &accountId = QString(),
                 const QString &curricularArea = QString());

signals:
    // El usuario quiere cerrar sesión y volver al inicio de sesión.
    void logoutRequested();

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    void setupSections();
    void showFloatingSubmenu(QPushButton *head, QPushButton *anchor);
    void setupContentPages(UserRole role);
    void setupSchoolYearSelector();
    void showContentPage(const QString &pageId);
    void setupOptionSelection();
    void setupLogout();
    void requestLogout();

    SchoolYearRepository m_schoolYearRepository;
    CourseRosterRepository m_courseRosterRepository;
    SchoolCalendarRepository m_schoolCalendarRepository;
    QWidget *m_roleMenu = nullptr;
    CourseOrganizationController *m_gradeOrganizationController = nullptr;
    SchoolCalendarWidget *m_schoolCalendarWidget = nullptr;
    QString m_userEmail;
    QString m_curricularArea;
    QString m_selectedSchoolYear = QStringLiteral("2026-2027");
    QStackedWidget *m_contentStack = nullptr;
    QHash<QString, QWidget *> m_contentPages;
    QButtonGroup *m_wideGroup = nullptr;
    QButtonGroup *m_narrowGroup = nullptr;
    bool m_hasLogoutButton = false;
    QAbstractButton *m_lastOption = nullptr;  // última opción (barra ancha) distinta de Sign out
    bool m_restoringSelection = false;        // true mientras se devuelve la selección tras un «No»
    bool m_selectingFromFloatingSubmenu = false; // evita abrir el desplegable ancho al elegir el popup
};

#endif // MAINMENUWINDOW_H
