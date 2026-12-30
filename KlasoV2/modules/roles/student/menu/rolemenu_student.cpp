#include "rolemenu_student.h"
#include "ui_student.h"

StudentRoleMenu::StudentRoleMenu(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::StudentMenu)
{
    ui->setupUi(this);
}

StudentRoleMenu::~StudentRoleMenu()
{
    delete ui;
}
