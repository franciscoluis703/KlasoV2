#ifndef USERROLE_H
#define USERROLE_H

#include <QList>
#include <QObject>
#include <QString>

#include <optional>

// Rol con el que alguien inicia sesión: una persona es Coordinador/a, Docente, Estudiante o
// Padre/madre. Cada rol carga su propio formulario de pantalla junto al shell común. «Institution» no es
// un rol: es una sección que aparece en los menús del Docente y del Coordinador.
//
// El rol se elige al crear la cuenta y queda guardado en ella; al iniciar sesión hay que
// elegir el mismo (AuthService::login lo comprueba). OJO: quien se registra elige su propio rol,
// nadie lo verifica: sirve para ordenar el menú, no para impedir que alguien se registre como
// "Coordinador/a". Cuando haya datos de verdad detrás de las pantallas, el rol tendrá que
// asignarlo o aprobarlo la institución.
enum class UserRole { Coordinator, Teacher, Student, Parent };

namespace UserRoles {

// Todos los roles, en el orden en que salen en los desplegables de registro e inicio de sesión
// (el mismo que tienen sus secciones en el menú).
inline const QList<UserRole> &all()
{
    static const QList<UserRole> roles{UserRole::Coordinator, UserRole::Teacher, UserRole::Student,
                                       UserRole::Parent};
    return roles;
}

// Identificador estable del rol que se guarda en la cuenta y usa AuthService.
inline QString id(UserRole role)
{
    switch (role) {
    case UserRole::Coordinator: return QStringLiteral("coordinator");
    case UserRole::Teacher:     return QStringLiteral("teacher");
    case UserRole::Student:     return QStringLiteral("student");
    case UserRole::Parent:      return QStringLiteral("parent");
    }
    return QString();
}

inline std::optional<UserRole> fromId(const QString &roleId)
{
    for (UserRole role : all())
        if (id(role) == roleId)
            return role;
    return std::nullopt;
}

// Texto del rol en el desplegable de inicio de sesión.
inline QString label(UserRole role)
{
    switch (role) {
    case UserRole::Coordinator: return QObject::tr("Coordinador/a");
    case UserRole::Teacher:     return QObject::tr("Docente");
    case UserRole::Student:     return QObject::tr("Estudiante");
    case UserRole::Parent:      return QObject::tr("Padre o madre");
    }
    return QString();
}

} // namespace UserRoles

#endif // USERROLE_H
