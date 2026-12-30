#include "rolemenu_parent.h"
#include "ui_parent_or_mother.h"

ParentRoleMenu::ParentRoleMenu(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::ParentMenu)
{
    ui->setupUi(this);
}

ParentRoleMenu::~ParentRoleMenu()
{
    delete ui;
}
