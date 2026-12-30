#ifndef MAINMENUWINDOW_H
#define MAINMENUWINDOW_H

#include "userrole.h"
#include "course_roster_repository.h"
#include "school_year_repository.h"

#include <QHash>
#include <QMainWindow>

class QAbstractButton;
class QButtonGroup;
class QKeyEvent;
class QStackedWidget;
class QWidget;
class CourseOrganizationController;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainMenuWindow;
}
QT_END_NAMESPACE

// mainmenuwindow.ui define el host de ventana. Cada rol carga su propio rolemenu_*.ui,
// que contiene la pantalla completa; esta clase conserva el comportamiento compartido.
//
// Todos los roles comparten Dashboard, Settings y Sign out. Coordinator y Teacher también
// tienen Institution; Coordinator tiene su sección, Teacher la suya, y Student y Parent tienen
// sus secciones respectivas. Cada archivo rolemenu_*.ui define ese orden en ambas barras.
//
// setRole() instala el diseño del rol y empieza de cero: desplegables cerrados, Dashboard
// marcado y el menú arriba del todo. main.cpp lo llama en cada inicio de sesión.
//
// Esta clase lee el diseño por su ESTRUCTURA, no por los nombres de los botones, así que
// renombrar un botón en Designer no la rompe. Para cambiar un rol se edita su archivo
// rolemenu_*.ui; el shell y la lógica permanecen compartidos. Las entradas de la barra ancha
// y los iconos de la estrecha tienen que estar en el mismo orden.
//
// Cerrar sesión: Sign out, que es la ÚLTIMA entrada de cada barra, pregunta «¿Estás seguro
// de que quieres cerrar sesión?». Si el usuario responde Sí se emite logoutRequested() y
// main.cpp lleva al inicio de sesión; si responde No no pasa nada y se queda la opción que
// tenía seleccionada. También vale un botón con objectName "logoutButton" (QPushButton),
// que se comporta igual. Solo si el .ui no tuviera ninguno de esos botones, la tecla Esc
// cierra sesión (sin preguntar) para que la pantalla no sea un callejón sin salida.
//
// Desplegables: arrancan cerrados y el botón de cada sección los abre y los cierra (marcado
// = abierto; la conexión está en el .ui). En Designer se ven siempre abiertos para poder
// editarlos. Como con todos abiertos el menú no cabe, las secciones van dentro de un
// QScrollArea (Settings y Sign out quedan fijos abajo).
//
// Opción seleccionada: en cada barra solo una opción está marcada a la vez (el color lo
// pone la hoja de estilos del .ui, estado :checked) y las dos barras muestran siempre la
// misma. Pulsar el icono de una sección en la barra estrecha selecciona la primera opción de
// esa sección en la barra ancha. Los botones de sección de la barra ancha no son opciones:
// solo abren y cierran su desplegable. Sign out sí se marca como cualquier otra opción
// mientras se contesta la pregunta; al cerrar sesión la selección vuelve a Dashboard. Si una
// opción se selecciona estando su desplegable cerrado (por ejemplo desde la barra estrecha),
// el desplegable se abre y se desplaza hasta que se vea cuál es.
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
    void setRole(UserRole role);

signals:
    // El usuario quiere cerrar sesión y volver al inicio de sesión.
    void logoutRequested();

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    void setupSections();
    void setupContentPages(UserRole role);
    void setupSchoolYearSelector();
    void showContentPage(const QString &pageId);
    void setupOptionSelection();
    void setupLogout();
    void requestLogout();   // pregunta y, si el usuario dice que sí, emite logoutRequested()
    bool confirmLogout();   // el diálogo «¿Estás seguro de que quieres cerrar sesión?»; true = Sí

    Ui::MainMenuWindow *ui;
    SchoolYearRepository m_schoolYearRepository;
    CourseRosterRepository m_courseRosterRepository;
    QWidget *m_roleMenu = nullptr;
    CourseOrganizationController *m_gradeOrganizationController = nullptr;
    QString m_selectedSchoolYear = QStringLiteral("2026-2027");
    QStackedWidget *m_contentStack = nullptr;
    QHash<QString, QWidget *> m_contentPages;
    QButtonGroup *m_wideGroup = nullptr;
    QButtonGroup *m_narrowGroup = nullptr;
    bool m_hasLogoutButton = false;
    QAbstractButton *m_lastOption = nullptr;  // última opción (barra ancha) distinta de Sign out
    bool m_restoringSelection = false;        // true mientras se devuelve la selección tras un «No»
};

#endif // MAINMENUWINDOW_H
