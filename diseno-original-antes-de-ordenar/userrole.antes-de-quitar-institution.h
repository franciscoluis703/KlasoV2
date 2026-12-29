#ifndef USERROLE_H
#define USERROLE_H

#include <QList>
#include <QObject>
#include <QString>

#include <optional>

// Rol con el que alguien inicia sesión. Hay uno por cada sección del menú principal: cada
// rol ve solo su sección (más Dashboard, Settings y Sign out).
//
// OJO: el rol lo elige quien inicia sesión; no está guardado en su cuenta ni se comprueba
// contra nada. Sirve para ordenar el menú, no para impedir que alguien entre en una sección
// que no es la suya. Cuando haya datos de verdad detrás de las pantallas, el rol tendrá que
// guardarse en la cuenta (al registrarse) y comprobarse al iniciar sesión.
enum class UserRole { Institution, Coordinator, Teacher, Student, Parent };

namespace UserRoles {

// Todos los roles, en el orden en que salen en el desplegable de inicio de sesión (el mismo
// que tienen las secciones del menú).
inline const QList<UserRole> &all()
{
    static const QList<UserRole> roles{UserRole::Institution, UserRole::Coordinator, UserRole::Teacher,
                                       UserRole::Student, UserRole::Parent};
    return roles;
}

// Identificador estable de cada rol. Es el valor de la propiedad "userRole" que lleva cada
// sección en mainmenuwindow.ui (Designer: propiedades dinámicas del QFrame de la sección).
inline QString id(UserRole role)
{
    switch (role) {
    case UserRole::Institution: return QStringLiteral("institution");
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
    case UserRole::Institution: return QObject::tr("Institución");
    case UserRole::Coordinator: return QObject::tr("Coordinador/a");
    case UserRole::Teacher:     return QObject::tr("Docente");
    case UserRole::Student:     return QObject::tr("Estudiante");
    case UserRole::Parent:      return QObject::tr("Padre o madre");
    }
    return QString();
}

} // namespace UserRoles

#endif // USERROLE_H
