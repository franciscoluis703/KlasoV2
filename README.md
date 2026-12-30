# KlasoV2

KlasoV2 is a desktop school-management application built with C++17 and Qt Widgets. It includes role-specific interfaces for coordinators, teachers, students, and parents, plus school-year selection and teacher course organization.

## Build

Open `KlasoV2/KlasoV2.pro` in Qt Creator with Qt 6 and build the project. The application uses the Qt Widgets, SQL, and Network modules.

## Project layout

- `KlasoV2/app/`: application entry point.
- `KlasoV2/modules/dashboard/`: main dashboard implementation, whose host is created in C++; its header is under `KlasoV2/Headers/dashboard/`.
- `KlasoV2/modules/roles/teacher/`: teacher modules for profile, students, classrooms, attendance, grades, planning, evaluations, and reports.
- `KlasoV2/modules/roles/student/`: student modules for profile, subjects, attendance, grades, and assignments.
- `KlasoV2/modules/roles/parent_or_mother/`: family modules for profile, children, attendance, grades, and notifications.
- `KlasoV2/modules/roles/coordinator/`: coordinator modules for profile, teachers, classrooms, students, academic monitoring, reports, and notifications.
- Each role feature keeps its `.cpp` under `modules/` and `.h` under `Headers/`, mirroring the module folder structure. Feature pages do not have separate `.ui` files.
- Each role screen has one `.ui` under `Forms/roles/<role>/`, with its menu implementation under `modules/roles/<role>/menu/` and header under `Headers/roles/<role>/menu/`.
- `KlasoV2/modules/school_year/`: school-year view, selector controller, and repository.
- `KlasoV2/modules/school_calendar/`: school calendar and repository. "Mi agenda" lists all activities for the selected school year regardless of the calendar's displayed month, so entries remain visible after revisiting the screen. Suggestions list non-expired matches for the selected school year regardless of the displayed month; selecting one reveals "Ver la actividad", and double-clicking opens its details. For teachers/coordinators, new activities default to anonymous publication, filtered by country, subject, and selected school year; unchecking the option keeps the activity private. The creator's identity is not stored or displayed, and the creator sees their activity in their private agenda rather than in suggestions. Users can add private, editable copies of others' suggestions to their agenda. The "Vencidas" tab lists personal agenda activities whose scheduled dates have passed; activities and suggestions are automatically deleted 12 months after their scheduled date. Suggestions are shared only among accounts on the same local installation.
- Each role's header displays the signed-in user's name, account ID, and subject loaded from the existing account record.
- `KlasoV2/modules/settings/`: settings view.
- `KlasoV2/modules/shared/`: reusable views and page factory; common headers are under `KlasoV2/Headers/shared/`.
- `KlasoV2/Headers/`: all C++ headers, mirroring the module directories.
- `KlasoV2/modules/auth/`: login and registration implementations plus authentication service. Their forms are under `KlasoV2/Forms/auth/`.
- `KlasoV2/Forms/`: exactly six Qt Designer screens: login, registration, teacher, student, coordinator, and parent/mother.
- `KlasoV2/icons/` and `KlasoV2/resources.qrc`: image assets and Qt resources.
- `diseno-original-antes-de-ordenar/`: retained design snapshots and earlier UI versions.

The role screen forms include the existing navigation and content pages for each role. Account and school-year data are stored in a local SQLite database managed by Qt's application data location.
