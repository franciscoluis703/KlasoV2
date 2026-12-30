#ifndef TEACHERROLEMENU_H
#define TEACHERROLEMENU_H

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui { class TeacherMenu; }
QT_END_NAMESPACE

class TeacherRoleMenu final : public QWidget
{
    Q_OBJECT

public:
    explicit TeacherRoleMenu(QWidget *parent = nullptr);
    ~TeacherRoleMenu() override;

private:
    Ui::TeacherMenu *ui;
};

#endif // TEACHERROLEMENU_H
