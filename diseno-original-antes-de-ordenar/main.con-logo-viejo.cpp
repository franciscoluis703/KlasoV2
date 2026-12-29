#include "authservice.h"
#include "loginwindow.h"
#include "mainmenuwindow.h"
#include "registerwindow.h"

#include <QApplication>
#include <QIcon>

namespace {

// Cambia de pantalla: `to` aparece justo donde estaba `from` y con su mismo
// tamaño, y `from` se oculta. Se muestra primero la nueva y después se oculta
// la anterior para que nunca falte una ventana visible (si no, Qt cerraría la
// aplicación al quedarse sin ventanas).
void switchScreen(QWidget &from, QWidget &to)
{
    to.setGeometry(from.geometry());
    to.show();
    to.raise();
    to.activateWindow();
    from.hide();
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("Klaso"));
    // Logo de Klaso como icono de todas las ventanas (y del Dock en macOS).
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/logo/logoklasov2-512.png")));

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

    // Inicio de sesión correcto -> menú principal; cerrar sesión -> de nuevo al login, vacío.
    QObject::connect(&login, &LoginWindow::loginSucceeded, &mainMenu,
                     [&](const QString &, const QString &) { switchScreen(login, mainMenu); });
    QObject::connect(&mainMenu, &MainMenuWindow::logoutRequested, &login, [&] {
        login.resetForm();
        switchScreen(mainMenu, login);
    });

    login.show();
    return QApplication::exec();
}
