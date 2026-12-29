#ifndef MENUPAGEFACTORY_H
#define MENUPAGEFACTORY_H

#include "userrole.h"

#include <QString>

class QWidget;

namespace MenuPageFactory {

QWidget *createPage(const QString &pageId, UserRole role, QWidget *parent = nullptr);
void setupPage(QWidget *page, const QString &pageId);

} // namespace MenuPageFactory

#endif // MENUPAGEFACTORY_H
