#include "mainmenuwindow.h"
#include "ui_mainmenuwindow.h"

#include <QKeyEvent>
#include <QPushButton>

MainMenuWindow::MainMenuWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainMenuWindow)
{
    ui->setupUi(this);

    if (auto *logoutButton = findChild<QPushButton *>(QStringLiteral("logoutButton"))) {
        m_hasLogoutButton = true;
        connect(logoutButton, &QPushButton::clicked, this, &MainMenuWindow::logoutRequested);
    }
}

MainMenuWindow::~MainMenuWindow()
{
    delete ui;
}

void MainMenuWindow::keyPressEvent(QKeyEvent *event)
{
    // Salida de emergencia mientras el diseño no tenga botón de cerrar sesión.
    if (!m_hasLogoutButton && event->key() == Qt::Key_Escape) {
        emit logoutRequested();
        return;
    }
    QMainWindow::keyPressEvent(event);
}
