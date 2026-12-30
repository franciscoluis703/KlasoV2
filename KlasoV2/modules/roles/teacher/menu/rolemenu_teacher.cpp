#include "rolemenu_teacher.h"
#include "ui_teacher.h"

TeacherRoleMenu::TeacherRoleMenu(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::TeacherMenu)
{
    ui->setupUi(this);
}

TeacherRoleMenu::~TeacherRoleMenu()
{
    delete ui;
}
