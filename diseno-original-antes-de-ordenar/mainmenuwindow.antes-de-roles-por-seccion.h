#ifndef MAINMENUWINDOW_H
#define MAINMENUWINDOW_H

#include "userrole.h"

#include <QMainWindow>

class QAbstractButton;
class QKeyEvent;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainMenuWindow;
}
QT_END_NAMESPACE

// Menú principal. El diseño vive en mainmenuwindow.ui (Qt Designer) y se llega
// aquí al iniciar sesión; esta clase solo le añade el comportamiento.
//
// Orden del menú (barra ancha; la estrecha trae un icono por cada entrada, en el mismo orden):
// Dashboard; Institution, Coordinator, Teacher, Students y Parents (cada una con su
// desplegable de opciones); Settings; Sign out.
//
// Roles: setRole() deja en el menú solo la sección del rol (más Dashboard, Settings y Sign
// out), en las dos barras, y empieza de cero: desplegables cerrados, Dashboard marcado y el
// menú arriba del todo. main.cpp lo llama en cada inicio de sesión con el rol elegido en el
// login. Cada sección dice de qué rol es con la propiedad "userRole" de su QFrame en el .ui
// (Designer: propiedades dinámicas; valores en userrole.h). Una sección sin esa propiedad no
// la ve nadie. Sin llamar a setRole() se ve todo, que es lo que se edita en Designer.
//
// Esta clase lee el diseño por su ESTRUCTURA, no por los nombres de los botones, así que
// renombrar un botón en Designer no la rompe y añadir una opción (un botón más dentro de
// un desplegable) o una sección no pide tocar el código. Para añadir una sección:
// copiar una existente (el QFrame entero), poner su icono en la barra estrecha en la misma
// posición y conectar toggled(bool) del botón de la sección con setVisible(bool) de su
// desplegable. Las entradas de la barra ancha y los iconos de la estrecha tienen que ser
// las mismas y estar en el mismo orden (si no, avisa en la consola y no las sincroniza).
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
// Esta clase no sabe nada de otras pantallas: solo emite señales. main.cpp es
// quien cambia de una pantalla a otra.
class MainMenuWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainMenuWindow(QWidget *parent = nullptr);
    ~MainMenuWindow() override;

    // Deja visible solo la sección de `role` y reinicia el menú (ver arriba).
    void setRole(UserRole role);

signals:
    // El usuario quiere cerrar sesión y volver al inicio de sesión.
    void logoutRequested();

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    void setupSections();
    void setupOptionSelection();
    void setupLogout();
    void requestLogout();   // pregunta y, si el usuario dice que sí, emite logoutRequested()
    bool confirmLogout();   // el diálogo «¿Estás seguro de que quieres cerrar sesión?»; true = Sí

    Ui::MainMenuWindow *ui;
    bool m_hasLogoutButton = false;
    QAbstractButton *m_lastOption = nullptr;  // última opción (barra ancha) distinta de Sign out
    bool m_restoringSelection = false;        // true mientras se devuelve la selección tras un «No»
};

#endif // MAINMENUWINDOW_H
