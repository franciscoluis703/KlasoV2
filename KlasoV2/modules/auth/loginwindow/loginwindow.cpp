#include "loginwindow.h"
#include "ui_loginwindow.h"

#include <QComboBox>
#include <QGuiApplication>
#include <QMessageBox>
#include <QStyle>

namespace {

QString formatDuration(int seconds)
{
    const int minutes = seconds / 60;
    const int rest = seconds % 60;
    if (minutes == 0)
        return QObject::tr("%1 s").arg(rest);
    if (rest == 0)
        return QObject::tr("%1 min").arg(minutes);
    return QObject::tr("%1 min %2 s").arg(minutes).arg(rest);
}

} // namespace

LoginWindow::LoginWindow(AuthService &auth, QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::LoginWindow)
    , m_auth(auth)
{
    ui->setupUi(this);

    // Intro en cualquiera de los dos campos equivale a pulsar "Iniciar sesión".
    connect(ui->emailEdit, &QLineEdit::returnPressed, this, &LoginWindow::attemptLogin);
    connect(ui->passwordEdit, &QLineEdit::returnPressed, this, &LoginWindow::attemptLogin);
    connect(ui->loginButton, &QPushButton::clicked, this, &LoginWindow::attemptLogin);
    connect(ui->registerButton, &QPushButton::clicked, this, &LoginWindow::registerRequested);
    connect(ui->forgotPasswordButton, &QPushButton::clicked,
            this, &LoginWindow::showForgotPasswordInfo);

    // Rol: la lista sale de UserRoles (el texto se ve, el identificador viaja como dato) y
    // empieza sin elegir. Los textos no están en el .ui para que haya una sola lista de roles.
    for (UserRole role : UserRoles::all())
        ui->roleCombo->addItem(UserRoles::label(role), UserRoles::id(role));
    ui->roleCombo->setCurrentIndex(-1); // addItem deja marcado el primero
    updateRoleStyle();
    connect(ui->roleCombo, &QComboBox::currentIndexChanged, this, [this] {
        updateRoleStyle();
        clearFeedback();
    });

    connect(ui->showPasswordCheck, &QCheckBox::toggled, this, [this](bool visible) {
        ui->passwordEdit->setEchoMode(visible ? QLineEdit::Normal : QLineEdit::Password);
    });

    // Al volver a escribir desaparece el mensaje anterior.
    connect(ui->emailEdit, &QLineEdit::textEdited, this, &LoginWindow::clearFeedback);
    connect(ui->passwordEdit, &QLineEdit::textEdited, this, &LoginWindow::clearFeedback);

    QString error;
    if (!m_auth.open(&error)) {
        qWarning("No se pudo abrir la base de datos de usuarios: %s", qPrintable(error));
        showError(tr("No se pudo abrir la base de datos de usuarios."));
        setFormEnabled(false);
    } else {
        ui->emailEdit->setFocus();
    }
}

LoginWindow::~LoginWindow()
{
    delete ui;
}

void LoginWindow::attemptLogin()
{
    const QString email = ui->emailEdit->text().trimmed();
    const QString password = ui->passwordEdit->text();

    if (email.isEmpty())
        return showError(tr("Introduce tu correo electrónico."), ui->emailEdit);
    if (!AuthService::isValidEmail(email))
        return showError(tr("El correo electrónico no es válido."), ui->emailEdit);
    // Sin rol no se llega a comprobar la contraseña, así que no cuenta como intento fallido.
    const std::optional<UserRole> role = UserRoles::fromId(ui->roleCombo->currentData().toString());
    if (!role)
        return showError(tr("Selecciona tu rol."), ui->roleCombo);
    if (password.isEmpty())
        return showError(tr("Introduce tu contraseña."), ui->passwordEdit);

    QGuiApplication::setOverrideCursor(Qt::WaitCursor);
    const AuthService::LoginResult result = m_auth.login(email, password, UserRoles::id(*role));
    QGuiApplication::restoreOverrideCursor();

    switch (result.status) {
    case AuthService::LoginStatus::Ok:
        ui->passwordEdit->clear();
        ui->showPasswordCheck->setChecked(false);
        showSuccess(tr("¡Bienvenido/a, %1!").arg(result.user.name));
        emit loginSucceeded(result.user.name, result.user.email, result.user.accountId,
                            result.user.curricularArea, *role);
        return;

    case AuthService::LoginStatus::InvalidCredentials:
        ui->passwordEdit->clear();
        showError(result.attemptsLeft == 1
                      ? tr("Correo o contraseña incorrectos. Te queda 1 intento.")
                      : tr("Correo o contraseña incorrectos. Te quedan %1 intentos.")
                            .arg(result.attemptsLeft),
                  ui->passwordEdit);
        return;

    case AuthService::LoginStatus::WrongRole: {
        // La contraseña era la buena: se conserva, solo hay que cambiar el rol.
        const std::optional<UserRole> own = UserRoles::fromId(result.user.role);
        showError(own ? tr("Tu cuenta está registrada como %1. Elige ese rol para entrar.")
                            .arg(UserRoles::label(*own))
                      : tr("Tu cuenta no está registrada con ese rol."),
                  ui->roleCombo);
        return;
    }

    case AuthService::LoginStatus::Locked:
        ui->passwordEdit->clear();
        showError(tr("Demasiados intentos fallidos. Inténtalo de nuevo en %1.")
                      .arg(formatDuration(result.lockedSeconds)));
        return;

    case AuthService::LoginStatus::Error:
        showError(tr("No se pudo iniciar sesión. Inténtalo de nuevo."));
        return;
    }
}

void LoginWindow::resetForm()
{
    ui->emailEdit->clear();
    ui->roleCombo->setCurrentIndex(-1);
    ui->passwordEdit->clear();
    ui->showPasswordCheck->setChecked(false);
    clearFeedback();
    ui->emailEdit->setFocus();
}

void LoginWindow::showAccountCreated(const QString &email, const QString &accountId)
{
    ui->emailEdit->setText(email);
    ui->passwordEdit->clear();
    ui->passwordEdit->setFocus();
    showSuccess(accountId.isEmpty()
                    ? tr("Cuenta creada. Ya puedes iniciar sesión.")
                    : tr("Cuenta creada. Tu ID es %1. Ya puedes iniciar sesión.").arg(accountId));
}

void LoginWindow::showForgotPasswordInfo()
{
    // Sin servidor de correo no hay forma segura de verificar la identidad de
    // quien dice haber olvidado la contraseña, así que no se restablece aquí.
    QMessageBox::information(
        this, tr("Restablecer contraseña"),
        tr("Para restablecer tu contraseña, ponte en contacto con el administrador del centro."));
}

void LoginWindow::setFeedback(const QString &message, const char *state)
{
    // El color lo decide la hoja de estilos de loginwindow.ui según la propiedad "state".
    QLabel *label = ui->feedbackLabel;
    label->setProperty("state", QString::fromLatin1(state));
    label->style()->unpolish(label);
    label->style()->polish(label);
    label->setText(message);
}

void LoginWindow::showError(const QString &message, QWidget *focusTarget)
{
    setFeedback(message, "error");
    if (focusTarget)
        focusTarget->setFocus();
}

void LoginWindow::showSuccess(const QString &message)
{
    setFeedback(message, "success");
}

void LoginWindow::clearFeedback()
{
    ui->feedbackLabel->clear();
}

void LoginWindow::updateRoleStyle()
{
    // La hoja de estilos de loginwindow.ui pone el texto en gris mientras la propiedad "empty" es true.
    QComboBox *combo = ui->roleCombo;
    combo->setProperty("empty", combo->currentIndex() < 0);
    combo->style()->unpolish(combo);
    combo->style()->polish(combo);
}

void LoginWindow::setFormEnabled(bool enabled)
{
    const QList<QWidget *> widgets = {ui->emailEdit, ui->roleCombo, ui->passwordEdit, ui->showPasswordCheck,
                                      ui->loginButton, ui->registerButton};
    for (QWidget *w : widgets)
        w->setEnabled(enabled);
}
