#ifndef REGISTERWINDOW_H
#define REGISTERWINDOW_H

#include <QMainWindow>

class AuthService;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;

QT_BEGIN_NAMESPACE
namespace Ui {
class RegisterWindow;
}
QT_END_NAMESPACE

// Pantalla "Crear cuenta". El diseño vive en registerwindow.ui (Qt Designer);
// esta clase solo le añade el comportamiento.
//
// Para que el registro funcione, los widgets del .ui deben tener estos nombres
// de objeto (propiedad objectName en Designer):
//
//   obligatorios   firstNameEdit (nombres), lastNameEdit (apellidos), emailEdit,
//                  confirmEmailEdit, passwordEdit, confirmPasswordEdit,
//                  phoneEdit, employeeCodeEdit, otherAreaEdit        (QLineEdit)
//                  countryCombo, curricularAreaCombo, roleCombo      (QComboBox)
//                  createButton                                      (QPushButton)
//   opcionales     errorLabel          (QLabel)      mensajes de error; si no existe
//                                                    se muestran en un aviso emergente
//                  showPasswordCheck   (QCheckBox)   mostrar/ocultar las contraseñas
//                  backToLoginButton   (QPushButton) vuelve al inicio de sesión
//                  otherAreaLabel      (QLabel)      se oculta junto con otherAreaEdit
//
// employeeCodeEdit debe existir en el .ui, pero rellenarlo es opcional.
//
// roleCombo (Rol) se rellena desde el código con los roles de userrole.h: lo que se ponga
// ahí en Designer se descarta. Elegir un rol es obligatorio y queda guardado en la cuenta;
// al iniciar sesión hay que elegir el mismo.
//
// Las opciones de curricularAreaCombo se editan en Designer. La que empiece por
// "Otra" es la de "Otra": al elegirla aparece otherAreaEdit (oculto el
// resto del tiempo) y pasa a ser obligatorio escribir el área.
//
// Si falta alguno obligatorio, el constructor lo indica con un qWarning (salida
// de la aplicación en Qt Creator) y la pantalla no crea cuentas hasta que exista.
//
// Esta clase no sabe nada de otras pantallas: solo emite señales. main.cpp es
// quien cambia de una pantalla a otra.
class RegisterWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit RegisterWindow(AuthService &auth, QWidget *parent = nullptr);
    ~RegisterWindow() override;

signals:
    // La cuenta se creó. `email` es el correo (normalizado) con el que se registró y
    // `accountId` el ID único que se le asignó (p. ej. "KLA-000001").
    void accountCreated(const QString &email, const QString &accountId);
    // El usuario quiere volver al inicio de sesión sin crear cuenta
    // (botón backToLoginButton o tecla Esc).
    void backToLoginRequested();

protected:
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void submit();
    void onAreaChanged();
    void onRoleChanged();

private:
    void showError(const QString &message, QWidget *focusTarget);
    void clearForm();
    bool isOtherAreaSelected() const;
    QList<QLineEdit *> allEdits() const;
    QList<QLineEdit *> passwordEdits() const;

    Ui::RegisterWindow *ui;
    AuthService &m_auth;
    bool m_ready = false;

    QLineEdit *m_firstNameEdit = nullptr;
    QLineEdit *m_lastNameEdit = nullptr;
    QLineEdit *m_emailEdit = nullptr;
    QLineEdit *m_confirmEmailEdit = nullptr;
    QLineEdit *m_passwordEdit = nullptr;
    QLineEdit *m_confirmPasswordEdit = nullptr;
    QLineEdit *m_phoneEdit = nullptr;
    QLineEdit *m_employeeCodeEdit = nullptr;
    QComboBox *m_roleCombo = nullptr;
    QComboBox *m_countryCombo = nullptr;
    QComboBox *m_curricularAreaCombo = nullptr;
    QLineEdit *m_otherAreaEdit = nullptr;
    QPushButton *m_createButton = nullptr;
    QLabel *m_errorLabel = nullptr;               // opcional
    QCheckBox *m_showPasswordCheck = nullptr;     // opcional
    QPushButton *m_backToLoginButton = nullptr;   // opcional
    QLabel *m_otherAreaLabel = nullptr;           // opcional
};

#endif // REGISTERWINDOW_H
