#include "rolemenu_coordinator.h"
#include "ui_coordinator.h"

CoordinatorRoleMenu::CoordinatorRoleMenu(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::CoordinatorMenu)
{
    ui->setupUi(this);
}

CoordinatorRoleMenu::~CoordinatorRoleMenu()
{
    delete ui;
}
