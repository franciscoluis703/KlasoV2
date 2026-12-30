# KlasoV2

KlasoV2 is a desktop school-management application built with C++17 and Qt Widgets. It includes role-specific interfaces for coordinators, teachers, students, and parents, plus school-year selection and teacher course organization.

## Build

Open `KlasoV2/KlasoV2.pro` in Qt Creator with Qt 6 and build the project. The application uses the Qt Widgets, SQL, and Network modules.

## Project layout

- `KlasoV2/app/`: application entry point.
- `KlasoV2/modules/auth/authservice/`: authentication service `.h` and `.cpp`.
- `KlasoV2/modules/auth/loginwindow/` and `registerwindow/`: each window's `.ui`, `.h`, and `.cpp` together.
- `KlasoV2/modules/menu/mainmenuwindow/`: main menu `.ui`, `.h`, and `.cpp` together.
- `KlasoV2/modules/menu/menupagefactory/`: menu-page factory `.h` and `.cpp`.
- `KlasoV2/modules/menu/roles/`: the four role-specific `.ui` forms.
- `KlasoV2/modules/course_organization/controller/` and `repository/`: course controller and roster repository files.
- `KlasoV2/modules/school_year/selector/` and `repository/`: year selector and repository files.
- `KlasoV2/modules/shared/include/`: shared role and screen-placement headers.
- `KlasoV2/icons/` and `KlasoV2/resources.qrc`: image assets and Qt resources.
- `diseno-original-antes-de-ordenar/`: retained design snapshots and earlier UI versions.

Course-organization and school-year dialogs are built in C++, so those components do not have `.ui` files. The application stores account and school-year data in a local SQLite database managed by Qt's application data location.
