#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "gamewindow.h"
#include "victorywindow.h"

#include <QApplication>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setFixedSize(300, 300);
    connect(ui->btnStart, &QPushButton::clicked, this, &MainWindow::onStartClicked);
    connect(ui->btnExit,  &QPushButton::clicked, this, &MainWindow::onExitClicked);
}

MainWindow::~MainWindow()
{
    delete ui;
    delete gameWindow;
    delete victoryWindow;
}

void MainWindow::onStartClicked()
{
    currentDifficulty = ui->comboDifficulty->currentIndex();
    this->hide();
    delete gameWindow;
    gameWindow = new GameWindow(currentDifficulty);
    connect(gameWindow, &GameWindow::gameOver, this, &MainWindow::onGameOver);

    gameWindow->show();
}

void MainWindow::onExitClicked()
{
    QApplication::quit();
}

void MainWindow::onGameOver()
{
    if (gameWindow) {
        gameWindow->hide();
    }
    delete victoryWindow;
    victoryWindow = new VictoryWindow;
    connect(victoryWindow, &VictoryWindow::restartClicked, this, &MainWindow::onRestartGame);
    connect(victoryWindow, &VictoryWindow::menuClicked,    this, &MainWindow::onBackToMenu);

    victoryWindow->show();
}

void MainWindow::onRestartGame()
{
    if (victoryWindow) {
        victoryWindow->hide();
    }
    delete gameWindow;
    gameWindow = new GameWindow(currentDifficulty);
    connect(gameWindow, &GameWindow::gameOver, this, &MainWindow::onGameOver);
    gameWindow->show();
}

void MainWindow::onBackToMenu()
{
    if (victoryWindow) {
        victoryWindow->hide();
    }
    delete gameWindow;
    gameWindow = nullptr;
    this->show();
}
