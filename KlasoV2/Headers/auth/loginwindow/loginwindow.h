#ifndef LOGINWINDOW_H
#define LOGINWINDOW_H

#include "authservice.h"
#include "userrole.h"

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui {
class LoginWindow;
}
QT_END_NAMESPACE

class LoginWindow : public QMainWindow
{
    Q_OBJECT

public:
    // La AuthService la crea main.cpp y se comparte con las demás pantallas.
    explicit LoginWindow(AuthService &auth, QWidget *parent = nullptr);
    ~LoginWindow() override;

public slots:
    // Llamar al cerrar sesión: deja el formulario como recién abierto (sin correo,
    // sin rol, sin contraseña y sin mensajes).
    void resetForm();

    // Llamar al volver de la pantalla de registro: deja el correo recién
    // registrado escrito y el cursor en la contraseña, y muestra el ID de la cuenta.
    void showAccountCreated(const QString &email, const QString &accountId = QString());

signals:
    // El usuario pulsó "Regístrate". Quien muestra las pantallas (main.cpp)
    // se encarga de cambiar a la de registro.
    void registerRequested();

    // Se emite cuando las credenciales son correctas y el rol elegido en el campo «Rol» es el de
    // la cuenta (el que se eligió al registrarse: ver userrole.h). Aquí se engancha la pantalla
    // siguiente de la aplicación.
    void loginSucceeded(const QString &name, const QString &email, const QString &accountId,
                        const QString &curricularArea, UserRole role);

private slots:
    void attemptLogin();
    void showForgotPasswordInfo();

private:
    void setFeedback(const QString &message, const char *state);
    void showError(const QString &message, QWidget *focusTarget = nullptr);
    void showSuccess(const QString &message);
    void clearFeedback();
    void updateRoleStyle();   // gris mientras no hay rol elegido (propiedad "empty" del QSS)
    void setFormEnabled(bool enabled);

    Ui::LoginWindow *ui;
    AuthService &m_auth;
};
#endif // LOGINWINDOW_H
