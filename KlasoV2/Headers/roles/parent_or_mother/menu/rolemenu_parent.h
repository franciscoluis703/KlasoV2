#ifndef PARENTROLEMENU_H
#define PARENTROLEMENU_H

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui { class ParentMenu; }
QT_END_NAMESPACE

class ParentRoleMenu final : public QWidget
{
    Q_OBJECT

public:
    explicit ParentRoleMenu(QWidget *parent = nullptr);
    ~ParentRoleMenu() override;

private:
    Ui::ParentMenu *ui;
};

#endif // PARENTROLEMENU_H
