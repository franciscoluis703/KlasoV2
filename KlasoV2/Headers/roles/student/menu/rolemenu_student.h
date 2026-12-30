#ifndef STUDENTROLEMENU_H
#define STUDENTROLEMENU_H

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui { class StudentMenu; }
QT_END_NAMESPACE

class StudentRoleMenu final : public QWidget
{
    Q_OBJECT

public:
    explicit StudentRoleMenu(QWidget *parent = nullptr);
    ~StudentRoleMenu() override;

private:
    Ui::StudentMenu *ui;
};

#endif // STUDENTROLEMENU_H
