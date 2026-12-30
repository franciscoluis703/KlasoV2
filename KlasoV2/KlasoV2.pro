QT += widgets sql network

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# To do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

INCLUDEPATH += \
    $$PWD/modules/auth/authservice \
    $$PWD/modules/auth/loginwindow \
    $$PWD/modules/auth/registerwindow \
    $$PWD/modules/course_organization/controller \
    $$PWD/modules/course_organization/repository \
    $$PWD/modules/menu/mainmenuwindow \
    $$PWD/modules/menu/menupagefactory \
    $$PWD/modules/school_year/repository \
    $$PWD/modules/school_year/selector \
    $$PWD/modules/shared/include

SOURCES += \
    app/main.cpp \
    modules/auth/authservice/authservice.cpp \
    modules/auth/loginwindow/loginwindow.cpp \
    modules/auth/registerwindow/registerwindow.cpp \
    modules/course_organization/controller/course_organization_controller.cpp \
    modules/course_organization/repository/course_roster_repository.cpp \
    modules/menu/mainmenuwindow/mainmenuwindow.cpp \
    modules/menu/menupagefactory/menupagefactory.cpp \
    modules/school_year/repository/school_year_repository.cpp \
    modules/school_year/selector/school_year_selector_controller.cpp

HEADERS += \
    modules/auth/authservice/authservice.h \
    modules/auth/loginwindow/loginwindow.h \
    modules/auth/registerwindow/registerwindow.h \
    modules/course_organization/controller/course_organization_controller.h \
    modules/course_organization/repository/course_roster_repository.h \
    modules/menu/mainmenuwindow/mainmenuwindow.h \
    modules/menu/menupagefactory/menupagefactory.h \
    modules/school_year/repository/school_year_repository.h \
    modules/school_year/selector/school_year_selector_controller.h \
    modules/shared/include/screenplacement.h \
    modules/shared/include/userrole.h

FORMS += \
    modules/auth/loginwindow/loginwindow.ui \
    modules/auth/registerwindow/registerwindow.ui \
    modules/menu/mainmenuwindow/mainmenuwindow.ui \
    modules/menu/roles/rolemenu_coordinator.ui \
    modules/menu/roles/rolemenu_teacher.ui \
    modules/menu/roles/rolemenu_student.ui \
    modules/menu/roles/rolemenu_parent.ui

RESOURCES += \
    resources.qrc

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
