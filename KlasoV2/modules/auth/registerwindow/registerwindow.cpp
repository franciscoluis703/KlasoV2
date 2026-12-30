#include "registerwindow.h"
#include "ui_registerwindow.h"

#include "authservice.h"
#include "userrole.h"

#include <QCheckBox>
#include <QComboBox>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMap>
#include <QMessageBox>
#include <QPushButton>
#include <QStyle>

#include <algorithm>

namespace {

// Busca un widget por su objectName. Si no está (o no es del tipo esperado) y se
// pasa `missing`, lo apunta para avisar de lo que falta en el .ui.
template <class T>
T *findWidget(QWidget *root, const char *objectName, QStringList *missing = nullptr)
{
    T *w = root->findChild<T *>(QString::fromLatin1(objectName));
    if (!w && missing)
        missing->append(QStringLiteral("%1 (%2)")
                            .arg(QString::fromLatin1(objectName),
                                 QString::fromLatin1(T::staticMetaObject.className())));
    return w;
}

// Mientras un desplegable no tiene nada elegido su texto se ve gris, como los demás
// marcadores (la hoja de estilos de registerwindow.ui usa la propiedad "empty").
void refreshEmptyStyle(QComboBox *combo)
{
    combo->setProperty("empty", combo->currentIndex() < 0);
    combo->style()->unpolish(combo);
    combo->style()->polish(combo);
}

void populateCountries(QComboBox *combo)
{
    QMap<QString, QString> countries;
    for (const QLocale &locale : QLocale::matchingLocales(
             QLocale::AnyLanguage, QLocale::AnyScript, QLocale::AnyTerritory)) {
        const QLocale::Territory territory = locale.territory();
        const QString code = QLocale::territoryToCode(territory);
        if (code.size() != 2 || countries.contains(code))
            continue;

        QString name = QLocale::territoryToString(territory).trimmed();
        if (name.isEmpty())
            continue;
        countries.insert(code, name);
    }

    for (const QLocale &locale : QLocale::matchingLocales(
             QLocale::Spanish, QLocale::AnyScript, QLocale::AnyTerritory)) {
        const QString code = QLocale::territoryToCode(locale.territory());
        const QString name = locale.nativeTerritoryName().trimmed();
        if (countries.contains(code) && !name.isEmpty())
            countries[code] = name;
    }

    QStringList codes = countries.keys();
    std::sort(codes.begin(), codes.end(), [&countries](const QString &left, const QString &right) {
        const int order = QString::localeAwareCompare(countries.value(left), countries.value(right));
        return order == 0 ? left < right : order < 0;
    });
    for (const QString &code : codes)
        combo->addItem(countries.value(code), code);

    combo->setCurrentIndex(-1);
    refreshEmptyStyle(combo);
}

} // namespace

RegisterWindow::RegisterWindow(AuthService &auth, QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::RegisterWindow)
    , m_auth(auth)
{
    ui->setupUi(this);

    QStringList missing;
    m_firstNameEdit = findWidget<QLineEdit>(this, "firstNameEdit", &missing);
    m_lastNameEdit = findWidget<QLineEdit>(this, "lastNameEdit", &missing);
    m_emailEdit = findWidget<QLineEdit>(this, "emailEdit", &missing);
    m_confirmEmailEdit = findWidget<QLineEdit>(this, "confirmEmailEdit", &missing);
    m_passwordEdit = findWidget<QLineEdit>(this, "passwordEdit", &missing);
    m_confirmPasswordEdit = findWidget<QLineEdit>(this, "confirmPasswordEdit", &missing);
    m_phoneEdit = findWidget<QLineEdit>(this, "phoneEdit", &missing);
    m_employeeCodeEdit = findWidget<QLineEdit>(this, "employeeCodeEdit", &missing);
    m_roleCombo = findWidget<QComboBox>(this, "roleCombo", &missing);
    m_countryCombo = findWidget<QComboBox>(this, "countryCombo", &missing);
    m_curricularAreaCombo = findWidget<QComboBox>(this, "curricularAreaCombo", &missing);
    m_otherAreaEdit = findWidget<QLineEdit>(this, "otherAreaEdit", &missing);
    m_createButton = findWidget<QPushButton>(this, "createButton", &missing);

    m_errorLabel = findWidget<QLabel>(this, "errorLabel");
    m_showPasswordCheck = findWidget<QCheckBox>(this, "showPasswordCheck");
    m_backToLoginButton = findWidget<QPushButton>(this, "backToLoginButton");
    m_otherAreaLabel = findWidget<QLabel>(this, "otherAreaLabel");

    // El botón "volver" funciona aunque falte el resto del formulario.
    if (m_backToLoginButton)
        connect(m_backToLoginButton, &QPushButton::clicked,
                this, &RegisterWindow::backToLoginRequested);

    if (!missing.isEmpty()) {
        qWarning("RegisterWindow: faltan widgets en registerwindow.ui (objectName): %s",
                 qPrintable(missing.join(QStringLiteral(", "))));
        return;
    }
    m_ready = true;

    m_firstNameEdit->setMaxLength(AuthService::maxNameLength);
    m_lastNameEdit->setMaxLength(AuthService::maxNameLength);
    m_employeeCodeEdit->setMaxLength(AuthService::maxEmployeeCodeLength);
    m_otherAreaEdit->setMaxLength(AuthService::maxCurricularAreaLength);

    populateCountries(m_countryCombo);
    connect(m_countryCombo, &QComboBox::currentIndexChanged, this, [this] {
        refreshEmptyStyle(m_countryCombo);
        if (m_errorLabel)
            m_errorLabel->clear();
    });

    // Rol: sus opciones salen de UserRoles (cada una guarda su id como dato) y empieza sin elegir.
    m_roleCombo->clear();
    for (UserRole role : UserRoles::all())
        m_roleCombo->addItem(UserRoles::label(role), UserRoles::id(role));
    m_roleCombo->setCurrentIndex(-1);
    connect(m_roleCombo, &QComboBox::currentIndexChanged, this, &RegisterWindow::onRoleChanged);
    onRoleChanged();

    // Asignatura: empieza sin elegir y el campo "¿Cuál?" solo aparece con "Otra".
    m_curricularAreaCombo->clear();
    m_curricularAreaCombo->addItems(AuthService::curricularAreas());
    m_curricularAreaCombo->setCurrentIndex(-1);
    connect(m_curricularAreaCombo, &QComboBox::currentIndexChanged,
            this, &RegisterWindow::onAreaChanged);
    onAreaChanged();
    for (QLineEdit *edit : passwordEdits()) {
        edit->setEchoMode(QLineEdit::Password);
        edit->setMaxLength(AuthService::maxPasswordLength);
    }

    // Intro en cualquier campo equivale a pulsar "Crear cuenta".
    connect(m_createButton, &QPushButton::clicked, this, &RegisterWindow::submit);
    for (QLineEdit *edit : allEdits())
        connect(edit, &QLineEdit::returnPressed, this, &RegisterWindow::submit);

    if (m_showPasswordCheck) {
        connect(m_showPasswordCheck, &QCheckBox::toggled, this, [this](bool visible) {
            for (QLineEdit *edit : passwordEdits())
                edit->setEchoMode(visible ? QLineEdit::Normal : QLineEdit::Password);
        });
    }

    // Al volver a escribir desaparece el error anterior.
    if (m_errorLabel) {
        for (QLineEdit *edit : allEdits())
            connect(edit, &QLineEdit::textEdited, m_errorLabel, &QLabel::clear);
    }

    m_firstNameEdit->setFocus();
}

RegisterWindow::~RegisterWindow()
{
    delete ui;
}

QList<QLineEdit *> RegisterWindow::allEdits() const
{
    return {m_firstNameEdit, m_lastNameEdit, m_emailEdit, m_confirmEmailEdit,
            m_passwordEdit, m_confirmPasswordEdit, m_phoneEdit, m_employeeCodeEdit,
            m_otherAreaEdit};
}

QList<QLineEdit *> RegisterWindow::passwordEdits() const
{
    return {m_passwordEdit, m_confirmPasswordEdit};
}

void RegisterWindow::keyPressEvent(QKeyEvent *event)
{
    // Esc siempre permite salir de esta pantalla, aunque el diseño aún no tenga botón de volver.
    if (event->key() == Qt::Key_Escape) {
        emit backToLoginRequested();
        return;
    }
    QMainWindow::keyPressEvent(event);
}

void RegisterWindow::showError(const QString &message, QWidget *focusTarget)
{
    if (m_errorLabel)
        m_errorLabel->setText(message);
    else
        QMessageBox::warning(this, windowTitle(), message);
    focusTarget->setFocus();
}

bool RegisterWindow::isOtherAreaSelected() const
{
    return m_curricularAreaCombo->currentIndex() >= 0
           && m_curricularAreaCombo->currentText().startsWith(QLatin1String("Otra"),
                                                              Qt::CaseInsensitive);
}

void RegisterWindow::onAreaChanged()
{
    refreshEmptyStyle(m_curricularAreaCombo);

    const bool other = isOtherAreaSelected();
    m_otherAreaEdit->setVisible(other);
    if (m_otherAreaLabel)
        m_otherAreaLabel->setVisible(other);
    if (m_errorLabel)
        m_errorLabel->clear();
    if (other)
        m_otherAreaEdit->setFocus();
    else
        m_otherAreaEdit->clear();
}

void RegisterWindow::onRoleChanged()
{
    refreshEmptyStyle(m_roleCombo);
    if (m_errorLabel)
        m_errorLabel->clear();
}

void RegisterWindow::clearForm()
{
    for (QLineEdit *edit : allEdits())
        edit->clear();
    m_countryCombo->setCurrentIndex(-1);
    refreshEmptyStyle(m_countryCombo);
    m_roleCombo->setCurrentIndex(-1);
    m_curricularAreaCombo->setCurrentIndex(-1); // oculta también el campo "¿Cuál?"
    if (m_showPasswordCheck)
        m_showPasswordCheck->setChecked(false);
    if (m_errorLabel)
        m_errorLabel->clear();
    m_firstNameEdit->setFocus();
}

void RegisterWindow::submit()
{
    if (!m_ready) {
        qWarning("RegisterWindow: no se puede crear la cuenta, el .ui no tiene todos los widgets "
                 "necesarios (ver registerwindow.h).");
        return;
    }

    AuthService::Registration data;
    data.firstName = m_firstNameEdit->text().trimmed();
    data.lastName = m_lastNameEdit->text().trimmed();
    data.email = m_emailEdit->text().trimmed();
    data.password = m_passwordEdit->text();
    data.phone = m_phoneEdit->text().trimmed();
    data.country = m_countryCombo->currentData().toString();
    data.employeeCode = m_employeeCodeEdit->text().trimmed();

    // Se valida en el mismo orden en que se ve el formulario.
    if (data.firstName.isEmpty())
        return showError(tr("Introduce tus nombres."), m_firstNameEdit);
    if (data.lastName.isEmpty())
        return showError(tr("Introduce tus apellidos."), m_lastNameEdit);
    if (data.email.isEmpty())
        return showError(tr("Introduce tu correo electrónico."), m_emailEdit);
    if (!AuthService::isValidEmail(data.email))
        return showError(tr("El correo electrónico no es válido."), m_emailEdit);
    if (AuthService::normalizeEmail(m_confirmEmailEdit->text()) != AuthService::normalizeEmail(data.email))
        return showError(tr("Los correos electrónicos no coinciden."), m_confirmEmailEdit);
    if (const QString problem = AuthService::passwordProblem(data.password); !problem.isEmpty())
        return showError(problem, m_passwordEdit);
    if (m_confirmPasswordEdit->text() != data.password)
        return showError(tr("Las contraseñas no coinciden."), m_confirmPasswordEdit);
    if (data.phone.isEmpty())
        return showError(tr("Introduce tu teléfono."), m_phoneEdit);
    if (!AuthService::isValidPhone(data.phone))
        return showError(tr("El teléfono no es válido."), m_phoneEdit);
    if (m_countryCombo->currentIndex() < 0)
        return showError(tr("Selecciona tu país."), m_countryCombo);
    // El código de empleado es opcional: solo se comprueba si se ha escrito.
    if (!data.employeeCode.isEmpty() && !AuthService::isValidEmployeeCode(data.employeeCode))
        return showError(tr("El código de empleado no es válido (sin espacios, máximo %1 caracteres).")
                             .arg(AuthService::maxEmployeeCodeLength),
                         m_employeeCodeEdit);
    if (m_roleCombo->currentIndex() < 0)
        return showError(tr("Selecciona tu rol."), m_roleCombo);
    data.role = m_roleCombo->currentData().toString();
    if (m_curricularAreaCombo->currentIndex() < 0)
        return showError(tr("Selecciona tu asignatura."), m_curricularAreaCombo);
    if (isOtherAreaSelected()) {
        data.curricularArea = AuthService::otherCurricularArea();
        data.curricularAreaOther = m_otherAreaEdit->text().trimmed();
        if (data.curricularAreaOther.isEmpty())
            return showError(tr("Indica cuál es tu asignatura."), m_otherAreaEdit);
    } else {
        data.curricularArea = m_curricularAreaCombo->currentText().trimmed();
    }

    QGuiApplication::setOverrideCursor(Qt::WaitCursor);
    QString accountId;
    const auto status = m_auth.registerUser(data, &accountId);
    QGuiApplication::restoreOverrideCursor();

    switch (status) {
    case AuthService::RegisterStatus::Ok: {
        const QString registered = AuthService::normalizeEmail(data.email);
        clearForm(); // la próxima vez que se abra esta pantalla estará vacía
        emit accountCreated(registered, accountId);
        return;
    }
    case AuthService::RegisterStatus::EmailTaken:
        return showError(tr("Ya existe una cuenta con ese correo electrónico."), m_emailEdit);
    case AuthService::RegisterStatus::EmployeeCodeTaken:
        return showError(tr("Ya existe una cuenta con ese código de empleado."), m_employeeCodeEdit);
    case AuthService::RegisterStatus::InvalidInput:
        return showError(tr("Revisa los datos introducidos."), m_firstNameEdit);
    case AuthService::RegisterStatus::Error:
        return showError(tr("No se pudo crear la cuenta. Inténtalo de nuevo."), m_firstNameEdit);
    }
}
