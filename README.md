# KlasoV2

KlasoV2 is a desktop school-management application built with C++17 and Qt Widgets. It includes role-specific interfaces for coordinators, teachers, students, and parents, plus school-year selection and teacher course organization.

## Build

Open `KlasoV2/KlasoV2.pro` in Qt Creator with Qt 6 and build the project. The application uses the Qt Widgets, SQL, and Network modules.

## Project layout

- `KlasoV2/`: application source, Qt Designer forms, resources, and icons.
- `diseno-original-antes-de-ordenar/`: retained design snapshots and earlier UI versions.

The application stores account and school-year data in a local SQLite database managed by Qt's application data location.
