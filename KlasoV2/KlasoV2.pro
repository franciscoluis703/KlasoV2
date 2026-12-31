QT += widgets sql network

CONFIG += c++17

# Headers/ mirrors the module tree; each nested directory is on the include path.
INCLUDEPATH += \
    $$PWD/Headers/auth/authservice \
    $$PWD/Headers/auth/loginwindow \
    $$PWD/Headers/auth/registerwindow \
    $$PWD/Headers/dashboard \
    $$PWD/Headers/school_calendar \
    $$PWD/Headers/roles/coordinator/academic_monitoring \
    $$PWD/Headers/roles/coordinator/classrooms \
    $$PWD/Headers/roles/coordinator/menu \
    $$PWD/Headers/roles/coordinator/notifications \
    $$PWD/Headers/roles/coordinator/profile \
    $$PWD/Headers/roles/coordinator/reports \
    $$PWD/Headers/roles/coordinator/students \
    $$PWD/Headers/roles/coordinator/teachers \
    $$PWD/Headers/roles/parent_or_mother/attendance \
    $$PWD/Headers/roles/parent_or_mother/children \
    $$PWD/Headers/roles/parent_or_mother/grades \
    $$PWD/Headers/roles/parent_or_mother/menu \
    $$PWD/Headers/roles/parent_or_mother/notifications \
    $$PWD/Headers/roles/parent_or_mother/profile \
    $$PWD/Headers/roles/student/assignments \
    $$PWD/Headers/roles/student/attendance \
    $$PWD/Headers/roles/student/grades \
    $$PWD/Headers/roles/student/menu \
    $$PWD/Headers/roles/student/profile \
    $$PWD/Headers/roles/student/subjects \
    $$PWD/Headers/roles/teacher/attendance \
    $$PWD/Headers/roles/teacher/classrooms \
    $$PWD/Headers/roles/teacher/evaluations \
    $$PWD/Headers/roles/teacher/grades \
    $$PWD/Headers/roles/teacher/menu \
    $$PWD/Headers/roles/teacher/planning \
    $$PWD/Headers/roles/teacher/profile \
    $$PWD/Headers/roles/teacher/reports \
    $$PWD/Headers/roles/teacher/students \
    $$PWD/Headers/school_year \
    $$PWD/Headers/settings \
    $$PWD/Headers/shared \
    $$PWD/Headers/shared/include \
    $$PWD/Headers/shared/menupagefactory

SOURCES += \
    app/main.cpp \
    modules/auth/authservice/authservice.cpp \
    modules/auth/loginwindow/loginwindow.cpp \
    modules/auth/registerwindow/registerwindow.cpp \
    modules/dashboard/mainmenuwindow.cpp \
    modules/school_calendar/school_calendar_repository.cpp \
    modules/school_calendar/school_calendar_widget.cpp \
    modules/roles/coordinator/academic_monitoring/coordinator_academic_monitoring.cpp \
    modules/roles/coordinator/classrooms/coordinator_classrooms.cpp \
    modules/roles/coordinator/menu/rolemenu_coordinator.cpp \
    modules/roles/coordinator/notifications/coordinator_notifications.cpp \
    modules/roles/coordinator/profile/coordinator_profile.cpp \
    modules/roles/coordinator/reports/coordinator_reports.cpp \
    modules/roles/coordinator/students/coordinator_students.cpp \
    modules/roles/coordinator/teachers/coordinator_teachers.cpp \
    modules/roles/parent_or_mother/attendance/parent_or_mother_attendance.cpp \
    modules/roles/parent_or_mother/children/parent_or_mother_children.cpp \
    modules/roles/parent_or_mother/grades/parent_or_mother_grades.cpp \
    modules/roles/parent_or_mother/menu/rolemenu_parent.cpp \
    modules/roles/parent_or_mother/notifications/parent_or_mother_notifications.cpp \
    modules/roles/parent_or_mother/profile/parent_or_mother_profile.cpp \
    modules/roles/student/assignments/student_assignments.cpp \
    modules/roles/student/attendance/student_attendance.cpp \
    modules/roles/student/grades/student_grades.cpp \
    modules/roles/student/menu/rolemenu_student.cpp \
    modules/roles/student/profile/student_profile.cpp \
    modules/roles/student/subjects/student_subjects.cpp \
    modules/roles/teacher/attendance/teacher_attendance.cpp \
    modules/roles/teacher/classrooms/classrooms_controller.cpp \
    modules/roles/teacher/classrooms/course_roster_repository.cpp \
    modules/roles/teacher/classrooms/teacher_classrooms.cpp \
    modules/roles/teacher/evaluations/teacher_evaluations.cpp \
    modules/roles/teacher/grades/teacher_grades.cpp \
    modules/roles/teacher/menu/rolemenu_teacher.cpp \
    modules/roles/teacher/planning/teacher_planning.cpp \
    modules/roles/teacher/profile/teacher_profile.cpp \
    modules/roles/teacher/reports/teacher_reports.cpp \
    modules/roles/teacher/students/teacher_students.cpp \
    modules/school_year/school_year.cpp \
    modules/school_year/school_year_repository.cpp \
    modules/school_year/school_year_selector_controller.cpp \
    modules/settings/settings.cpp \
    modules/shared/menupagefactory/course_catalog_repository.cpp \
    modules/shared/menupagefactory/menupagefactory.cpp \
    modules/shared/shared.cpp
HEADERS += \
    Headers/auth/authservice/authservice.h \
    Headers/auth/loginwindow/loginwindow.h \
    Headers/auth/registerwindow/registerwindow.h \
    Headers/dashboard/mainmenuwindow.h \
    Headers/school_calendar/school_calendar_repository.h \
    Headers/school_calendar/school_calendar_widget.h \
    Headers/roles/coordinator/academic_monitoring/coordinator_academic_monitoring.h \
    Headers/roles/coordinator/classrooms/coordinator_classrooms.h \
    Headers/roles/coordinator/menu/rolemenu_coordinator.h \
    Headers/roles/coordinator/notifications/coordinator_notifications.h \
    Headers/roles/coordinator/profile/coordinator_profile.h \
    Headers/roles/coordinator/reports/coordinator_reports.h \
    Headers/roles/coordinator/students/coordinator_students.h \
    Headers/roles/coordinator/teachers/coordinator_teachers.h \
    Headers/roles/parent_or_mother/attendance/parent_or_mother_attendance.h \
    Headers/roles/parent_or_mother/children/parent_or_mother_children.h \
    Headers/roles/parent_or_mother/grades/parent_or_mother_grades.h \
    Headers/roles/parent_or_mother/menu/rolemenu_parent.h \
    Headers/roles/parent_or_mother/notifications/parent_or_mother_notifications.h \
    Headers/roles/parent_or_mother/profile/parent_or_mother_profile.h \
    Headers/roles/student/assignments/student_assignments.h \
    Headers/roles/student/attendance/student_attendance.h \
    Headers/roles/student/grades/student_grades.h \
    Headers/roles/student/menu/rolemenu_student.h \
    Headers/roles/student/profile/student_profile.h \
    Headers/roles/student/subjects/student_subjects.h \
    Headers/roles/teacher/attendance/teacher_attendance.h \
    Headers/roles/teacher/classrooms/classrooms_controller.h \
    Headers/roles/teacher/classrooms/course_roster_repository.h \
    Headers/roles/teacher/classrooms/teacher_classrooms.h \
    Headers/roles/teacher/evaluations/teacher_evaluations.h \
    Headers/roles/teacher/grades/teacher_grades.h \
    Headers/roles/teacher/menu/rolemenu_teacher.h \
    Headers/roles/teacher/planning/teacher_planning.h \
    Headers/roles/teacher/profile/teacher_profile.h \
    Headers/roles/teacher/reports/teacher_reports.h \
    Headers/roles/teacher/students/teacher_students.h \
    Headers/school_year/school_year.h \
    Headers/school_year/school_year_repository.h \
    Headers/school_year/school_year_selector_controller.h \
    Headers/settings/settings.h \
    Headers/shared/include/screenplacement.h \
    Headers/shared/include/userrole.h \
    Headers/shared/menupagefactory/course_catalog_repository.h \
    Headers/shared/menupagefactory/menupagefactory.h \
    Headers/shared/shared.h

FORMS += \
    Forms/auth/loginwindow/loginwindow.ui \
    Forms/auth/registerwindow/registerwindow.ui \
    Forms/roles/coordinator/coordinator.ui \
    Forms/roles/parent_or_mother/parent_or_mother.ui \
    Forms/roles/student/student.ui \
    Forms/roles/teacher/teacher.ui
RESOURCES += resources.qrc

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
