# KlasoV2

KlasoV2 is a desktop school-management application built with C++17 and Qt Widgets. It includes role-specific interfaces for coordinators, teachers, students, and parents, plus school-year selection and teacher course organization.

## Build

Open `KlasoV2/KlasoV2.pro` in Qt Creator with Qt 6 and build the project. The application uses the Qt Widgets, SQL, and Network modules.

## Project layout

- `KlasoV2/app/`: application entry point.
- `KlasoV2/modules/auth/`: authentication service and login/registration windows, organized into `include/`, `src/`, and `ui/`.
- `KlasoV2/modules/menu/`: main menu, menu-page factory, and role-specific Designer forms, organized into `include/`, `src/`, and `ui/`.
- `KlasoV2/modules/course_organization/`: course organization controller and roster repository, organized into `include/` and `src/`.
- `KlasoV2/modules/school_year/`: school-year repository and selector controller, organized into `include/` and `src/`.
- `KlasoV2/modules/shared/include/`: shared role and screen-placement headers.
- `KlasoV2/icons/` and `KlasoV2/resources.qrc`: image assets and Qt resources.
- `diseno-original-antes-de-ordenar/`: retained design snapshots and earlier UI versions.

The course-organization and school-year dialogs are built in C++, so those modules do not have `.ui` files. The application stores account and school-year data in a local SQLite database managed by Qt's application data location.
