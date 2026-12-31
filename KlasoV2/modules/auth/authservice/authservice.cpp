#include "authservice.h"

#include "userrole.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QObject>
#include <QPasswordDigestor>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSet>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>

namespace {

constexpr int kSaltBytes = 16;

// ID único de cada cuenta: prefijo + número de fila (que nunca se repite), p. ej. "KLA-000042".
// La migración de bases antiguas usa el mismo formato en SQL (printf('KLA-%06d', id)).
QString makeAccountId(qint64 rowId)
{
    return QStringLiteral("KLA-%1").arg(rowId, 6, 10, QLatin1Char('0'));
}
constexpr int kHashBytes = 32;
// PBKDF2-HMAC-SHA256. La implementación de Qt tarda ~0,5 s con este valor y se ejecuta en el
// hilo de la interfaz; OWASP recomienda hoy 600 000 si el equipo lo tolera (el valor se guarda
// con cada hash, así que se puede subir sin invalidar cuentas existentes).
constexpr int kPbkdf2Iterations = 310'000;

QByteArray randomBytes(int count)
{
    QByteArray out;
    out.reserve(count);
    while (out.size() < count) {
        const quint32 v = QRandomGenerator::system()->generate();
        out.append(reinterpret_cast<const char *>(&v), sizeof(v));
    }
    out.truncate(count);
    return out;
}

QByteArray deriveKey(const QString &password, const QByteArray &salt, int iterations)
{
    // NFC: el mismo texto escrito con teclados/sistemas distintos da el mismo hash.
    const QByteArray bytes = password.normalized(QString::NormalizationForm_C).toUtf8();
    return QPasswordDigestor::deriveKeyPbkdf2(QCryptographicHash::Sha256, bytes, salt,
                                              iterations, kHashBytes);
}

bool constantTimeEquals(const QByteArray &a, const QByteArray &b)
{
    if (a.size() != b.size())
        return false;
    quint8 diff = 0;
    for (qsizetype i = 0; i < a.size(); ++i)
        diff |= static_cast<quint8>(a.at(i)) ^ static_cast<quint8>(b.at(i));
    return diff == 0;
}

} // namespace

QString AuthService::defaultDatabasePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
           + QStringLiteral("/klaso.db");
}

QString AuthService::normalizeEmail(const QString &email)
{
    return email.trimmed().toLower();
}

bool AuthService::isValidEmail(const QString &email)
{
    static const QRegularExpression re(
        QStringLiteral(R"(^[A-Za-z0-9._%+\-]+@[A-Za-z0-9\-]+(\.[A-Za-z0-9\-]+)*\.[A-Za-z]{2,}$)"));
    const QString e = email.trimmed();
    return e.size() <= 254 && re.match(e).hasMatch();
}

bool AuthService::isValidPhone(const QString &phone)
{
    static const QRegularExpression re(QStringLiteral(R"(^\+?[0-9 ()\-]{7,20}$)"));
    const QString p = phone.trimmed();
    if (!re.match(p).hasMatch())
        return false;
    int digits = 0;
    for (const QChar c : p)
        digits += c.isDigit() ? 1 : 0;
    return digits >= 7 && digits <= 15;
}

QString AuthService::otherCurricularArea()
{
    return QStringLiteral("Otra");
}

QStringList AuthService::curricularAreas()
{
    return {
        QStringLiteral("Matemática"),
        QStringLiteral("Lengua Española"),
        QStringLiteral("Ciencias Sociales"),
        QStringLiteral("Ciencias de la Naturaleza"),
        QStringLiteral("Lenguas Extranjeras"),
        QStringLiteral("Educación Física"),
        QStringLiteral("Educación Artística"),
        QStringLiteral("Formación Integral Humana y Religiosa"),
        otherCurricularArea()
    };
}

QString AuthService::normalizeEmployeeCode(const QString &code)
{
    return code.trimmed().toUpper();
}

bool AuthService::isValidEmployeeCode(const QString &codeInput)
{
    const QString code = normalizeEmployeeCode(codeInput);
    if (code.isEmpty() || code.size() > maxEmployeeCodeLength)
        return false;
    for (const QChar c : code) {
        if (c.isSpace())
            return false;
    }
    return true;
}

QString AuthService::passwordProblem(const QString &password)
{
    if (password.size() < minPasswordLength)
        return QObject::tr("La contraseña debe tener al menos %1 caracteres.")
            .arg(minPasswordLength);
    if (password.size() > maxPasswordLength)
        return QObject::tr("La contraseña no puede tener más de %1 caracteres.")
            .arg(maxPasswordLength);
    return {};
}

AuthService::AuthService(const QString &databasePath)
    : m_databasePath(databasePath)
    , m_connectionName(QStringLiteral("klaso-auth-%1").arg(reinterpret_cast<quintptr>(this)))
{
}

AuthService::~AuthService()
{
    {
        QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
        if (db.isValid() && db.isOpen())
            db.close();
    }
    QSqlDatabase::removeDatabase(m_connectionName);
}

bool AuthService::open(QString *error)
{
    auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return false;
    };

    if (QSqlDatabase::contains(m_connectionName)
        && QSqlDatabase::database(m_connectionName, false).isOpen())
        return true;

    if (!QDir().mkpath(QFileInfo(m_databasePath).absolutePath()))
        return fail(QStringLiteral("No se pudo crear la carpeta de datos."));

    QSqlDatabase db = QSqlDatabase::contains(m_connectionName)
                          ? QSqlDatabase::database(m_connectionName, false)
                          : QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    db.setDatabaseName(m_databasePath);
    if (!db.open())
        return fail(db.lastError().text());

    // La base contiene hashes de contraseñas: solo legible por el propietario.
    QFile::setPermissions(m_databasePath, QFileDevice::ReadOwner | QFileDevice::WriteOwner);

    return createSchema(error);
}

bool AuthService::createSchema(QString *error)
{
    QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
    auto run = [&](const QString &sql) {
        QSqlQuery q(db);
        if (q.exec(sql))
            return true;
        if (error)
            *error = q.lastError().text();
        return false;
    };

    if (!run(QStringLiteral("CREATE TABLE IF NOT EXISTS users ("
                            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
                            " name TEXT NOT NULL,"          // nombre completo, para mostrar
                            " first_name TEXT NOT NULL DEFAULT '',"
                            " last_name TEXT NOT NULL DEFAULT '',"
                            " email TEXT NOT NULL UNIQUE,"
                            " phone TEXT NOT NULL DEFAULT '',"
                            " country TEXT NOT NULL DEFAULT '',"
                            " employee_code TEXT NOT NULL DEFAULT '',"
                            " account_id TEXT NOT NULL DEFAULT '',"
                            " role TEXT NOT NULL DEFAULT '',"
                            " curricular_area TEXT NOT NULL DEFAULT '',"
                            " curricular_area_other TEXT NOT NULL DEFAULT '',"
                            " password_hash BLOB NOT NULL,"
                            " salt BLOB NOT NULL,"
                            " iterations INTEGER NOT NULL,"
                            " created_at INTEGER NOT NULL)"))
        || !run(QStringLiteral("CREATE TABLE IF NOT EXISTS login_attempts ("
                               " email TEXT PRIMARY KEY,"
                               " failed INTEGER NOT NULL,"
                               " locked_until INTEGER NOT NULL)")))
        return false;

    // Bases creadas por una versión anterior no tienen las columnas nuevas.
    QSet<QString> columns;
    {
        QSqlQuery q(db);
        if (!q.exec(QStringLiteral("PRAGMA table_info(users)"))) {
            if (error)
                *error = q.lastError().text();
            return false;
        }
        while (q.next())
            columns.insert(q.value(1).toString());
    }
    for (const QString &column : {QStringLiteral("first_name"), QStringLiteral("last_name"),
                                  QStringLiteral("phone"), QStringLiteral("country"),
                                  QStringLiteral("employee_code"),
                                  QStringLiteral("curricular_area"),
                                  QStringLiteral("curricular_area_other"),
                                  QStringLiteral("account_id"), QStringLiteral("role")}) {
        if (columns.contains(column))
            continue;
        if (!run(QStringLiteral("ALTER TABLE users ADD COLUMN %1 TEXT NOT NULL DEFAULT ''")
                     .arg(column)))
            return false;
        // Las cuentas anteriores guardaban todo el nombre junto.
        if (column == QLatin1String("first_name")
            && !run(QStringLiteral("UPDATE users SET first_name = name")))
            return false;
    }

    // Toda cuenta (también las creadas antes de existir esta columna) debe tener su ID.
    if (!run(QStringLiteral("UPDATE users SET account_id = printf('KLA-%06d', id)"
                            " WHERE account_id = ''")))
        return false;

    // Los IDs no se repiten nunca. Dos cuentas tampoco pueden compartir código de empleado,
    // salvo las que no lo tienen (el código es opcional).
    return run(QStringLiteral("CREATE UNIQUE INDEX IF NOT EXISTS idx_users_account_id"
                              " ON users(account_id) WHERE account_id <> ''"))
           && run(QStringLiteral("CREATE UNIQUE INDEX IF NOT EXISTS idx_users_employee_code"
                                 " ON users(employee_code) WHERE employee_code <> ''"));
}

AuthService::LoginResult AuthService::login(const QString &emailInput, const QString &password,
                                            const QString &role)
{
    LoginResult result;
    QString openError;
    if (!open(&openError))
        return result; // Error

    const QString email = normalizeEmail(emailInput);
    if (email.isEmpty() || password.isEmpty()) {
        result.status = LoginStatus::InvalidCredentials;
        result.attemptsLeft = maxFailedAttempts;
        return result;
    }

    QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
    const qint64 now = QDateTime::currentSecsSinceEpoch();

    // 1. ¿Está bloqueado este correo?
    int failed = 0;
    {
        QSqlQuery q(db);
        q.prepare(QStringLiteral("SELECT failed, locked_until FROM login_attempts WHERE email = ?"));
        q.addBindValue(email);
        if (!q.exec())
            return result;
        if (q.next()) {
            failed = q.value(0).toInt();
            const qint64 lockedUntil = q.value(1).toLongLong();
            if (lockedUntil > now) {
                result.status = LoginStatus::Locked;
                result.lockedSeconds = static_cast<int>(lockedUntil - now);
                return result;
            }
        }
    }

    // 2. Comprobar la contraseña. Si la cuenta no existe se calcula igualmente un
    //    hash con datos ficticios, para que el tiempo de respuesta no delate qué
    //    correos están registrados.
    User user;
    QByteArray storedHash;
    QByteArray salt;
    int iterations = kPbkdf2Iterations;
    bool found = false;
    {
        QSqlQuery q(db);
        q.prepare(QStringLiteral("SELECT id, name, first_name, last_name, password_hash, salt, iterations,"
                                 " account_id, role, country, curricular_area, curricular_area_other"
                                 " FROM users WHERE email = ?"));
        q.addBindValue(email);
        if (!q.exec())
            return result;
        if (q.next()) {
            found = true;
            user.id = q.value(0).toLongLong();
            user.name = q.value(1).toString().trimmed();
            if (user.name.isEmpty()) {
                user.name = (q.value(2).toString().trimmed() + QLatin1Char(' ')
                             + q.value(3).toString().trimmed())
                                .trimmed();
            }
            user.email = email;
            storedHash = q.value(4).toByteArray();
            salt = q.value(5).toByteArray();
            iterations = q.value(6).toInt();
            user.accountId = q.value(7).toString();
            user.role = q.value(8).toString();
            user.country = q.value(9).toString();
            user.curricularArea = q.value(10).toString().trimmed();
            if (user.curricularArea.compare(otherCurricularArea(), Qt::CaseInsensitive) == 0) {
                const QString otherArea = q.value(11).toString().trimmed();
                if (!otherArea.isEmpty())
                    user.curricularArea = otherArea;
            }
        }
    }
    if (!found) {
        salt = QByteArray(kSaltBytes, '\0');
        storedHash = QByteArray(kHashBytes, '\0');
    }
    const QByteArray candidate = deriveKey(password, salt, iterations);
    const bool ok = constantTimeEquals(candidate, storedHash) && found;

    // 3. Registrar el resultado.
    if (ok) {
        QSqlQuery q(db);
        q.prepare(QStringLiteral("DELETE FROM login_attempts WHERE email = ?"));
        q.addBindValue(email);
        q.exec();

        // 4. La contraseña es la buena; falta comprobar el rol. Un rol que no existe nunca vale.
        const bool roleExists = UserRoles::fromId(role).has_value();
        if (user.role.isEmpty() && roleExists) {
            // Cuenta anterior a que existiera el rol: el primero con el que entra queda guardado.
            QSqlQuery setRole(db);
            setRole.prepare(QStringLiteral("UPDATE users SET role = ? WHERE id = ? AND role = ''"));
            setRole.addBindValue(role);
            setRole.addBindValue(user.id);
            if (!setRole.exec())
                return result; // Error
            user.role = role;
        }
        result.user = user;
        result.status = (roleExists && user.role == role) ? LoginStatus::Ok : LoginStatus::WrongRole;
        return result;
    }

    ++failed;
    qint64 lockedUntil = 0;
    if (failed >= maxFailedAttempts) {
        lockedUntil = now + lockSeconds;
        failed = 0;
    }
    {
        QSqlQuery q(db);
        q.prepare(QStringLiteral("INSERT OR REPLACE INTO login_attempts (email, failed, locked_until)"
                                 " VALUES (?, ?, ?)"));
        q.addBindValue(email);
        q.addBindValue(failed);
        q.addBindValue(lockedUntil);
        if (!q.exec())
            return result;
    }

    if (lockedUntil > 0) {
        result.status = LoginStatus::Locked;
        result.lockedSeconds = lockSeconds;
    } else {
        result.status = LoginStatus::InvalidCredentials;
        result.attemptsLeft = maxFailedAttempts - failed;
    }
    return result;
}

AuthService::RegisterStatus AuthService::registerUser(const Registration &r, QString *accountId)
{
    const QString firstName = r.firstName.trimmed();
    const QString lastName = r.lastName.trimmed();
    const QString email = normalizeEmail(r.email);
    const QString phone = r.phone.trimmed();
    const QString country = r.country.trimmed().toUpper();
    const QString code = normalizeEmployeeCode(r.employeeCode);
    const QString role = r.role.trimmed();
    QString area = r.curricularArea.trimmed();
    QString areaOther = r.curricularAreaOther.trimmed();
    const bool isOtherArea = area.compare(otherCurricularArea(), Qt::CaseInsensitive) == 0;
    if (isOtherArea)
        area = otherCurricularArea();
    else
        areaOther = QStringLiteral(""); // el texto escrito solo tiene sentido con "Otra" (vacía, no nula:
                                        // una QString nula se guardaría como NULL y la columna es NOT NULL)
    if (firstName.isEmpty() || firstName.size() > maxNameLength
        || lastName.isEmpty() || lastName.size() > maxNameLength
        || !isValidEmail(email) || !passwordProblem(r.password).isEmpty()
        || !isValidPhone(phone) || country.size() != 2
        || (!code.isEmpty() && !isValidEmployeeCode(code))
        || !UserRoles::fromId(role).has_value()
        || area.isEmpty() || area.size() > maxCurricularAreaLength
        || (isOtherArea && (areaOther.isEmpty() || areaOther.size() > maxCurricularAreaLength)))
        return RegisterStatus::InvalidInput;

    QString openError;
    if (!open(&openError)) {
        qWarning("AuthService: no se pudo abrir la base de datos: %s", qPrintable(openError));
        return RegisterStatus::Error;
    }

    QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);

    const QByteArray salt = randomBytes(kSaltBytes);
    const QByteArray hash = deriveKey(r.password, salt, kPbkdf2Iterations);

    // La cuenta y su ID se guardan juntas: o quedan las dos o ninguna.
    if (!db.transaction()) {
        qWarning("AuthService: no se pudo iniciar la transacción: %s",
                 qPrintable(db.lastError().text()));
        return RegisterStatus::Error;
    }

    QSqlQuery q(db);
    q.prepare(QStringLiteral("INSERT INTO users (name, first_name, last_name, email, phone, country, employee_code,"
                             " curricular_area, curricular_area_other, role,"
                             " password_hash, salt, iterations, created_at)"
                             " VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    q.addBindValue(firstName + QLatin1Char(' ') + lastName);
    q.addBindValue(firstName);
    q.addBindValue(lastName);
    q.addBindValue(email);
    q.addBindValue(phone);
    q.addBindValue(country);
    q.addBindValue(code.isNull() ? QStringLiteral("") : code); // sin código = vacío (no NULL)
    q.addBindValue(area);
    q.addBindValue(areaOther.isNull() ? QStringLiteral("") : areaOther);
    q.addBindValue(role);
    q.addBindValue(hash);
    q.addBindValue(salt);
    q.addBindValue(kPbkdf2Iterations);
    q.addBindValue(QDateTime::currentSecsSinceEpoch());

    if (q.exec()) {
        // El número de fila no se repite nunca, así que el ID derivado de él tampoco.
        const qint64 rowId = q.lastInsertId().toLongLong();
        const QString newId = makeAccountId(rowId);
        q.finish();
        QSqlQuery setId(db);
        setId.prepare(QStringLiteral("UPDATE users SET account_id = ? WHERE id = ?"));
        setId.addBindValue(newId);
        setId.addBindValue(rowId);
        if (setId.exec() && db.commit()) {
            // Los fallos previos a que existiera la cuenta no deben penalizarla.
            QSqlQuery clear(db);
            clear.prepare(QStringLiteral("DELETE FROM login_attempts WHERE email = ?"));
            clear.addBindValue(email);
            clear.exec();
            if (accountId)
                *accountId = newId;
            return RegisterStatus::Ok;
        }
        qWarning("AuthService: no se pudo asignar el ID a la cuenta: %s",
                 qPrintable(setId.lastError().text()));
        db.rollback();
        return RegisterStatus::Error;
    }

    const QString insertError = q.lastError().text();
    q.finish();
    db.rollback();

    // ¿Falló por una restricción UNIQUE (correo o código repetidos) o por otra causa?
    QSqlQuery check(db);
    check.prepare(QStringLiteral("SELECT 1 FROM users WHERE email = ?"));
    check.addBindValue(email);
    if (check.exec() && check.next())
        return RegisterStatus::EmailTaken;
    if (!code.isEmpty()) {
        check.prepare(QStringLiteral("SELECT 1 FROM users WHERE employee_code = ?"));
        check.addBindValue(code);
        if (check.exec() && check.next())
            return RegisterStatus::EmployeeCodeTaken;
    }
    qWarning("AuthService: no se pudo guardar la cuenta: %s", qPrintable(insertError));
    return RegisterStatus::Error;
}
