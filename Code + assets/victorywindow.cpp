#include "victorywindow.h"
#include "ui_victorywindow.h"

VictoryWindow::VictoryWindow(QWidget *parent)
    : QWidget(parent),
    ui(new Ui::VictoryWindow)
{
    ui->setupUi(this);
    setFixedSize(300, 300);

    connect(ui->btnRestart, &QPushButton::clicked, this, &VictoryWindow::restartClicked);
    connect(ui->btnMenu,    &QPushButton::clicked, this, &VictoryWindow::menuClicked);
}

VictoryWindow::~VictoryWindow()
{
    delete ui;
}
