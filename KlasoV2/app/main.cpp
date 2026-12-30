#include "authservice.h"
#include "loginwindow.h"
#include "mainmenuwindow.h"
#include "registerwindow.h"
#include "screenplacement.h"

#include <QApplication>
#include <QIcon>

namespace {

// Muestra primero la nueva y después oculta la anterior para que nunca falte
// una ventana visible (si no, Qt cerraría la aplicación al quedarse sin ventanas).
void showInsteadOf(QWidget &from, QWidget &to)
{
    to.show();
    to.raise();
    to.activateWindow();
    from.hide();
}

// Cambia entre pantallas de tamaño parecido (inicio de sesión <-> registro):
// `to` aparece justo donde estaba `from` y con su mismo tamaño.
void switchScreen(QWidget &from, QWidget &to)
{
    to.setGeometry(from.geometry());
    showInsteadOf(from, to);
}

// Cambia a una pantalla con su propio tamaño de diseño (inicio de sesión <->
// menú principal): `to` conserva su tamaño, se centra sobre `from` y no se sale
// del monitor. Sin esto el menú (1231x857) se abría con el tamaño del login
// (800x700) y se recortaba, y al cerrar sesión el login heredaba el del menú.
void switchScreenKeepingSize(QWidget &from, QWidget &to)
{
    ScreenPlacement::placeOver(from, to);
    showInsteadOf(from, to);
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("Klaso"));
    // Logo de Klaso como icono de todas las ventanas (y del Dock en macOS).
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/logo/logo-512.png")));

    // Una sola base de datos de usuarios compartida por todas las pantallas.
    AuthService auth;

    LoginWindow login(auth);
    RegisterWindow registration(auth);
    MainMenuWindow mainMenu;

    // Mapa de navegación. Cada pantalla solo emite señales; aquí se decide a
    // dónde lleva cada una. Las pantallas nuevas se enganchan en este punto.
    QObject::connect(&login, &LoginWindow::registerRequested, &registration,
                     [&] { switchScreen(login, registration); });
    QObject::connect(&registration, &RegisterWindow::backToLoginRequested, &login,
                     [&] { switchScreen(registration, login); });
    QObject::connect(&registration, &RegisterWindow::accountCreated, &login,
                     [&](const QString &email, const QString &accountId) {
                         login.showAccountCreated(email, accountId);
                         switchScreen(registration, login);
                     });

    // Inicio de sesión correcto -> menú principal con el diseño del rol elegido;
    // cerrar sesión -> de nuevo al login, vacío.
    QObject::connect(&login, &LoginWindow::loginSucceeded, &mainMenu,
                     [&](const QString &name, const QString &email, const QString &accountId,
                         const QString &curricularArea, UserRole role) {
                         mainMenu.setRole(role, email, name, accountId, curricularArea);
                         switchScreenKeepingSize(login, mainMenu);
                     });
    QObject::connect(&mainMenu, &MainMenuWindow::logoutRequested, &login, [&] {
        login.resetForm();
        switchScreenKeepingSize(mainMenu, login);
    });

    login.show();
    return QApplication::exec();
}
