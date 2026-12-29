#ifndef MAINMENUWINDOW_H
#define MAINMENUWINDOW_H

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
// Cerrar sesión: los botones Sign out (barra ancha y estrecha) preguntan «¿Estás seguro
// de que quieres cerrar sesión?». Si el usuario responde Sí se emite logoutRequested()
// y main.cpp lleva al inicio de sesión; si responde No no pasa nada y se queda la opción
// que tenía seleccionada. También vale un botón con objectName "logoutButton"
// (QPushButton), que se comporta igual. Solo si el .ui no tuviera ninguno de esos
// botones, la tecla Esc cierra sesión (sin preguntar) para que la pantalla no sea un
// callejón sin salida.
//
// Desplegables: los de Students, Teacher y Coordinator arrancan cerrados y su
// botón los abre y los cierra (marcado = abierto; la conexión está en el .ui).
// En Designer se ven siempre abiertos para poder editarlos.
//
// Opción seleccionada: en cada barra solo una opción está marcada a la vez
// (el color lo pone la hoja de estilos del .ui, estado :checked) y las dos
// barras muestran siempre la misma. Pulsar un icono de sección en la barra
// estrecha (Students, Teacher, Coordinator) selecciona la primera opción de esa
// sección en la barra ancha. Los botones Students/Teacher/Coordinator de la
// barra ancha no son opciones: solo abren y cierran su desplegable. Sign out sí se
// marca como cualquier otra opción mientras se contesta la pregunta; al cerrar sesión
// la selección vuelve a Dashboard. Si una opción se selecciona estando su desplegable
// cerrado (por ejemplo desde la barra estrecha), el desplegable se abre para que se
// vea cuál es.
//
// Esta clase no sabe nada de otras pantallas: solo emite señales. main.cpp es
// quien cambia de una pantalla a otra.
class MainMenuWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainMenuWindow(QWidget *parent = nullptr);
    ~MainMenuWindow() override;

signals:
    // El usuario quiere cerrar sesión y volver al inicio de sesión.
    void logoutRequested();

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    void setupSections();
    void setupOptionSelection();
    void requestLogout();   // pregunta y, si el usuario dice que sí, emite logoutRequested()
    bool confirmLogout();   // el diálogo «¿Estás seguro de que quieres cerrar sesión?»; true = Sí

    Ui::MainMenuWindow *ui;
    bool m_hasLogoutButton = false;
    QAbstractButton *m_lastOption = nullptr;  // última opción (barra ancha) distinta de Sign out
    bool m_restoringSelection = false;        // true mientras se devuelve la selección tras un «No»
};

#endif // MAINMENUWINDOW_H
