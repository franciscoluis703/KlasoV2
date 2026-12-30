QT += widgets sql network

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# To do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

INCLUDEPATH += \
    $$PWD/modules/auth/include \
    $$PWD/modules/course_organization/include \
    $$PWD/modules/menu/include \
    $$PWD/modules/school_year/include \
    $$PWD/modules/shared/include

SOURCES += \
    app/main.cpp \
    modules/auth/src/authservice.cpp \
    modules/auth/src/loginwindow.cpp \
    modules/auth/src/registerwindow.cpp \
    modules/course_organization/src/course_organization_controller.cpp \
    modules/course_organization/src/course_roster_repository.cpp \
    modules/menu/src/mainmenuwindow.cpp \
    modules/menu/src/menupagefactory.cpp \
    modules/school_year/src/school_year_repository.cpp \
    modules/school_year/src/school_year_selector_controller.cpp

HEADERS += \
    modules/auth/include/authservice.h \
    modules/auth/include/loginwindow.h \
    modules/auth/include/registerwindow.h \
    modules/course_organization/include/course_organization_controller.h \
    modules/course_organization/include/course_roster_repository.h \
    modules/menu/include/mainmenuwindow.h \
    modules/menu/include/menupagefactory.h \
    modules/school_year/include/school_year_repository.h \
    modules/school_year/include/school_year_selector_controller.h \
    modules/shared/include/screenplacement.h \
    modules/shared/include/userrole.h

FORMS += \
    modules/auth/ui/loginwindow.ui \
    modules/auth/ui/registerwindow.ui \
    modules/menu/ui/mainmenuwindow.ui \
    modules/menu/ui/rolemenu_coordinator.ui \
    modules/menu/ui/rolemenu_teacher.ui \
    modules/menu/ui/rolemenu_student.ui \
    modules/menu/ui/rolemenu_parent.ui

RESOURCES += \
    resources.qrc

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
