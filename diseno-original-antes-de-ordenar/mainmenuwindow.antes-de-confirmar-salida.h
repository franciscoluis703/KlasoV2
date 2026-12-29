#ifndef MAINMENUWINDOW_H
#define MAINMENUWINDOW_H

#include <QMainWindow>

class QKeyEvent;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainMenuWindow;
}
QT_END_NAMESPACE

// Menú principal. El diseño vive en mainmenuwindow.ui (Qt Designer) y se llega
// aquí al iniciar sesión; esta clase solo le añade el comportamiento.
//
// Para poder cerrar sesión, ponle a un botón del .ui el objectName
// "logoutButton" (QPushButton): al pulsarlo se vuelve al inicio de sesión.
// Mientras el .ui no tenga ese botón, la tecla Esc hace lo mismo para que la
// pantalla en blanco no sea un callejón sin salida; en cuanto exista el botón,
// Esc deja de cerrar sesión.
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
// marca como cualquier otra opción; al cerrar sesión la selección vuelve a Dashboard. Si una opción
// se selecciona estando su desplegable cerrado (por ejemplo desde la barra
// estrecha), el desplegable se abre para que se vea cuál es.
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

    Ui::MainMenuWindow *ui;
    bool m_hasLogoutButton = false;
};

#endif // MAINMENUWINDOW_H
