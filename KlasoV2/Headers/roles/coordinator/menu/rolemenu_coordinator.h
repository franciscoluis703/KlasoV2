#ifndef COORDINATORROLEMENU_H
#define COORDINATORROLEMENU_H

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui { class CoordinatorMenu; }
QT_END_NAMESPACE

class CoordinatorRoleMenu final : public QWidget
{
    Q_OBJECT

public:
    explicit CoordinatorRoleMenu(QWidget *parent = nullptr);
    ~CoordinatorRoleMenu() override;

private:
    Ui::CoordinatorMenu *ui;
};

#endif // COORDINATORROLEMENU_H
