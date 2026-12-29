QT += widgets sql network

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    authservice.cpp \
    course_organization_controller.cpp \
    course_roster_repository.cpp \
    main.cpp \
    loginwindow.cpp \
    mainmenuwindow.cpp \
    menupagefactory.cpp \
    registerwindow.cpp \
    school_year_repository.cpp \
    school_year_selector_controller.cpp

HEADERS += \
    authservice.h \
    course_organization_controller.h \
    course_roster_repository.h \
    loginwindow.h \
    mainmenuwindow.h \
    menupagefactory.h \
    registerwindow.h \
    school_year_repository.h \
    school_year_selector_controller.h \
    screenplacement.h \
    userrole.h

FORMS += \
    loginwindow.ui \
    mainmenuwindow.ui \
    rolemenu_coordinator.ui \
    rolemenu_teacher.ui \
    rolemenu_student.ui \
    rolemenu_parent.ui \
    registerwindow.ui

RESOURCES += \
    resources.qrc

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
