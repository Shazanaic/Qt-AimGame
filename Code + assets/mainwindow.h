#pragma once

#include <QMainWindow>
#include <QPushButton>
#include <QComboBox>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class GameWindow;
class VictoryWindow;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void onStartClicked();
    void onExitClicked();
    void onGameOver();
    void onRestartGame();
    void onBackToMenu();

private:
    Ui::MainWindow *ui;
    GameWindow    *gameWindow    = nullptr;
    VictoryWindow *victoryWindow = nullptr;
    int             currentDifficulty = 0;
};
