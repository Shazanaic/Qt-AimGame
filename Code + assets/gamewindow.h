#pragma once

#include <QMainWindow>
#include <QLabel>
#include <QTimer>
#include <QPointF>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QPropertyAnimation>
#include <QVector>
#include <QPixmap>

QT_BEGIN_NAMESPACE
namespace Ui { class GameWindow; }
QT_END_NAMESPACE

class GameWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit GameWindow(int difficulty, QWidget *parent = nullptr);
    ~GameWindow() override;

signals:
    void gameOver();

protected:
    void mousePressEvent(QMouseEvent *event) override;

private slots:
    void moveTarget();
    void onCatafalkAnimFinished();

private:
    QLabel *statusLabel;
    void loadTargetPixmaps();
    void setupMusic();
    void updateTargetImage();
    void startCatafalkAnimation();

    Ui::GameWindow   *ui;

    int               difficulty;
    int               maxLives;
    int               currentLives;

    int               targetSize;
    QLabel           *targetLabel;
    QLabel           *livesLabel;

    QTimer           *moveTimer;
    QPointF           velocity;
    qreal             baseSpeed;

    QVector<QPixmap>  targetStates;

    QMediaPlayer     *bgPlayer;
    QAudioOutput     *bgAudioOutput;

    QLabel           *catafalkLabel;
    QPropertyAnimation *catafalkAnimation;
};
