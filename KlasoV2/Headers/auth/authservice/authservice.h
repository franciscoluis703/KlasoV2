#ifndef AUTHSERVICE_H
#define AUTHSERVICE_H

#include <QString>
#include <QStringList>

// Usuarios y autenticación sobre una base de datos SQLite local.
//
// - Las contraseñas nunca se guardan: solo PBKDF2-HMAC-SHA256 con sal aleatoria
//   por usuario (el número de iteraciones se guarda con cada hash, así se puede
//   subir en el futuro sin invalidar cuentas existentes).
// - Tras `maxFailedAttempts` intentos fallidos seguidos con el mismo correo, ese
//   correo queda bloqueado `lockSeconds` segundos. El contador se lleva por
//   correo (exista o no la cuenta) y en la base de datos, de modo que reiniciar
//   la aplicación no lo reinicia y la respuesta no revela qué correos existen.
//
// Para cambiar a un servidor remoto más adelante basta con reimplementar esta
// clase; la interfaz gráfica solo habla con estos métodos.
class AuthService
{
public:
    struct User {
        qint64 id = 0;
        QString accountId;     // ID único generado al registrarse, p. ej. "KLA-000001"
        QString name;
        QString email;
        QString country;      // código ISO de dos letras elegido al registrarse
        QString curricularArea;
        QString role;          // id del rol elegido al registrarse (UserRoles::id); vacío solo en
                               // cuentas anteriores a que existiera el rol, hasta su primer inicio de sesión
    };

    // WrongRole: la contraseña es correcta pero la cuenta pertenece a otro rol. No cuenta como
    // intento fallido (la contraseña era la buena) y no inicia sesión; `user.role` dice cuál es el suyo.
    enum class LoginStatus { Ok, InvalidCredentials, Locked, WrongRole, Error };

    struct LoginResult {
        LoginStatus status = LoginStatus::Error;
        User user;                // con Ok y con WrongRole
        int attemptsLeft = 0;     // solo con InvalidCredentials
        int lockedSeconds = 0;    // solo con Locked
    };

    // Datos del formulario de registro. Todos son obligatorios.
    struct Registration {
        QString firstName;     // nombres
        QString lastName;      // apellidos
        QString email;
        QString password;
        QString phone;
        QString country;       // código ISO de dos letras del país elegido
        QString role;          // id de un rol (UserRoles::id): institution, coordinator, teacher, student, parent
        QString employeeCode;  // opcional (puede ir vacío); si se da, es único en toda la base
        QString curricularArea;       // asignatura elegida; "Otra" si no es ninguna de la lista
        QString curricularAreaOther;  // obligatoria solo si curricularArea es "Otra": el área que escribió
    };

    enum class RegisterStatus { Ok, InvalidInput, EmailTaken, EmployeeCodeTaken, Error };

    static constexpr int maxFailedAttempts = 5;
    static constexpr int lockSeconds = 300;
    static constexpr int minPasswordLength = 8;
    static constexpr int maxPasswordLength = 128;
    static constexpr int maxNameLength = 100;          // nombres y apellidos, cada uno
    static constexpr int maxEmployeeCodeLength = 30;
    static constexpr int maxCurricularAreaLength = 80; // el área, y también el texto escrito con "Otra"

    // Sin argumentos usa <AppDataLocation>/klaso.db.
    explicit AuthService(const QString &databasePath = defaultDatabasePath());
    ~AuthService();

    AuthService(const AuthService &) = delete;
    AuthService &operator=(const AuthService &) = delete;

    static QString defaultDatabasePath();

    // Abre (y crea si hace falta) la base de datos. Idempotente.
    bool open(QString *error = nullptr);

    // `role` es el id del rol con el que se quiere entrar (UserRoles::id). Debe coincidir con el
    // que se eligió al registrarse. Las cuentas anteriores a que existiera el rol no tienen ninguno:
    // el primero con el que inicien sesión (con la contraseña correcta) queda guardado en la cuenta.
    LoginResult login(const QString &email, const QString &password, const QString &role);
    // Crea la cuenta y le asigna un ID único (formato "KLA-000001"), que se devuelve en
    // `accountId` si no es nulo. Cada cuenta recibe uno distinto, tenga o no código de empleado.
    RegisterStatus registerUser(const Registration &registration, QString *accountId = nullptr);

    // Validadores compartidos con la interfaz. passwordProblem() devuelve un
    // mensaje para el usuario, o una cadena vacía si la contraseña es válida.
    static bool isValidEmail(const QString &email);
    static QString passwordProblem(const QString &password);
    static QString normalizeEmail(const QString &email);
    // Teléfono: opcionalmente con +, y entre 7 y 15 dígitos (admite espacios, guiones y paréntesis).
    static bool isValidPhone(const QString &phone);
    // Código de empleado (opcional: quien lo deja vacío ni siquiera lo valida): no vacío,
    // hasta maxEmployeeCodeLength y sin espacios.
    // Se compara sin distinguir mayúsculas (se guarda en mayúsculas).
    static bool isValidEmployeeCode(const QString &code);
    static QString normalizeEmployeeCode(const QString &code);
    // Valor de Registration::curricularArea para la opción "Otra" (sin distinguir mayúsculas).
    static QString otherCurricularArea();
    static QStringList curricularAreas();

private:
    bool createSchema(QString *error);

    QString m_databasePath;
    QString m_connectionName;
};

#endif // AUTHSERVICE_H
