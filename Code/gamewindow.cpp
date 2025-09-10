#include "gamewindow.h"
#include "ui_gamewindow.h"

#include <QMouseEvent>
#include <QRandomGenerator>
#include <QtMath>
#include <QUrl>

GameWindow::GameWindow(int diff, QWidget *parent)
    : QMainWindow(parent),
    ui(new Ui::GameWindow),
    difficulty(diff),
    moveTimer(new QTimer(this)),
    bgPlayer(nullptr),
    bgAudioOutput(nullptr),
    catafalkAnimation(nullptr)
{
    ui->setupUi(this);
    setFixedSize(800, 800);
    this->setStyleSheet("background-color: white;");
    switch (difficulty) {
    case 0: maxLives = 5; targetSize = 75;  break;
    case 1: maxLives = 7; targetSize = 50;  break;
    case 2: maxLives = 10; targetSize = 25;  break;
    default: maxLives = 5; targetSize = 75; break;
    }
    currentLives = maxLives;
    livesLabel = ui->livesLabel;
    livesLabel->setText(QString("Жизни: %1").arg(currentLives));
    livesLabel->adjustSize();
    livesLabel->move(width() - livesLabel->width() - 10, 10);
    livesLabel->show();
    loadTargetPixmaps();
    targetLabel = ui->targetLabel;
    targetLabel->setFixedSize(targetSize, targetSize);
    updateTargetImage();
    qreal startX = (width()  - targetLabel->width())  / 2.0;
    qreal startY = (height() - targetLabel->height()) / 2.0;
    targetLabel->move(int(startX), int(startY));
    targetLabel->show();
    const qreal dt = 16.0 / 1000.0;
    switch (difficulty) {
    case 0: baseSpeed = 120;  break;
    case 1: baseSpeed = 195; break;
    case 2: baseSpeed = 270; break;
    default: baseSpeed = 120; break;
    }
    {
        qreal angle = QRandomGenerator::global()->generateDouble() * (2.0 * M_PI);
        velocity.setX(baseSpeed * qCos(angle) * dt);
        velocity.setY(baseSpeed * qSin(angle) * dt);
    }
    connect(moveTimer, &QTimer::timeout, this, &GameWindow::moveTarget);
    moveTimer->start(16);
    setupMusic();
}

GameWindow::~GameWindow()
{
    delete moveTimer;
    delete bgPlayer;
    delete bgAudioOutput;
    delete catafalkAnimation;
    delete ui;
}

void GameWindow::loadTargetPixmaps()
{
    targetStates.clear();
    targetStates.append(QPixmap(":/Target/healthy.png"));
    targetStates.append(QPixmap(":/Target/slightly_injured.png"));
    targetStates.append(QPixmap(":/Target/injured.png"));
    targetStates.append(QPixmap(":/Target/heavily_injured.png"));
    targetStates.append(QPixmap(":/Target/dead.png"));
}

void GameWindow::setupMusic()
{
    bgPlayer = new QMediaPlayer(this);
    bgAudioOutput = new QAudioOutput(this);
    bgPlayer->setAudioOutput(bgAudioOutput);
    bgPlayer->setSource(QUrl("qrc:/Music/background.mp3"));
    bgPlayer->setLoops(QMediaPlayer::Infinite);
    bgAudioOutput->setVolume(30);
    bgPlayer->play();
}

void GameWindow::updateTargetImage()
{
    if (currentLives <= 0) {
        targetLabel->setPixmap(
            targetStates[4]
                .scaled(targetSize, targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        qreal fraction = qreal(currentLives) / qreal(maxLives);
        if (fraction < 0.1) {
            targetLabel->setPixmap(
                targetStates[3]
                    .scaled(targetSize, targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }
        else if (fraction < 0.5) {
            targetLabel->setPixmap(
                targetStates[2]
                    .scaled(targetSize, targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }
        else if (fraction < 0.8) {
            targetLabel->setPixmap(
                targetStates[1]
                    .scaled(targetSize, targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }
        else {
            targetLabel->setPixmap(
                targetStates[0]
                    .scaled(targetSize, targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }
    }
}

void GameWindow::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QMainWindow::mousePressEvent(event);
        return;
    }
    if (targetLabel->geometry().contains(event->pos()) && currentLives > 0) {
        currentLives--;
        livesLabel->setText(QString("Жизни: %1").arg(currentLives));
        livesLabel->adjustSize();
        livesLabel->move(width() - livesLabel->width() - 10, 10);

        updateTargetImage();

        if (currentLives <= 0) {
            if (moveTimer->isActive())
                moveTimer->stop();
            targetLabel->setEnabled(false);
            if (bgPlayer && bgPlayer->playbackState() == QMediaPlayer::PlayingState)
                bgPlayer->stop();
            QMediaPlayer *sadPlayer = new QMediaPlayer(this);
            QAudioOutput *sadOutput = new QAudioOutput(this);
            sadPlayer->setAudioOutput(sadOutput);
            sadPlayer->setSource(QUrl("qrc:/Music/grust.mp3"));
            sadOutput->setVolume(70);
            sadPlayer->play();
            startCatafalkAnimation();
        }
    }
}

void GameWindow::moveTarget()
{
    const qreal jitter = 0.3; // пикс/тик
    qreal dvx = (QRandomGenerator::global()->generateDouble() * 2.0 - 1.0) * jitter;
    qreal dvy = (QRandomGenerator::global()->generateDouble() * 2.0 - 1.0) * jitter;
    velocity.setX(velocity.x() + dvx);
    velocity.setY(velocity.y() + dvy);
    const qreal dt = 16.0 / 1000.0; // 60 фепесав
    qreal vx = velocity.x();
    qreal vy = velocity.y();
    qreal length = std::hypot(vx, vy);
    if (length > 0.0) {
        qreal scale = (baseSpeed * dt) / length;
        velocity.setX(vx * scale);
        velocity.setY(vy * scale);
    } else {
        qreal angle = QRandomGenerator::global()->generateDouble() * (2.0 * M_PI);
        velocity.setX(baseSpeed * qCos(angle) * dt);
        velocity.setY(baseSpeed * qSin(angle) * dt);
    }
    qreal newX = targetLabel->x() + velocity.x();
    qreal newY = targetLabel->y() + velocity.y();

    qreal left   = 0;
    qreal right  = width()  - targetLabel->width();
    qreal top    = 0;
    qreal bottom = height() - targetLabel->height();

    if (newX < left) {
        newX = left;
        velocity.setX(-velocity.x());
    } else if (newX > right) {
        newX = right;
        velocity.setX(-velocity.x());
    }

    if (newY < top) {
        newY = top;
        velocity.setY(-velocity.y());
    } else if (newY > bottom) {
        newY = bottom;
        velocity.setY(-velocity.y());
    }

    targetLabel->move(int(newX), int(newY));
}

void GameWindow::startCatafalkAnimation()
{
    catafalkLabel = new QLabel(this);
    catafalkLabel->setPixmap(
        QPixmap(":/catafalk.png")
            .scaled(75, 75, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    catafalkLabel->setFixedSize(75, 75);

    QRect tgtGeo = targetLabel->geometry();
    int tgtX = tgtGeo.x();
    int tgtY = tgtGeo.y();

    catafalkLabel->move(-50, tgtY);
    catafalkLabel->show();

    catafalkAnimation = new QPropertyAnimation(catafalkLabel, "pos", this);
    catafalkAnimation->setDuration(1500);
    catafalkAnimation->setStartValue(QPoint(-50, tgtY));
    catafalkAnimation->setEndValue(QPoint(tgtX, tgtY));
    catafalkAnimation->setEasingCurve(QEasingCurve::InOutQuad);

    connect(catafalkAnimation, &QPropertyAnimation::finished,
            this, &GameWindow::onCatafalkAnimFinished);

    catafalkAnimation->start();
}

void GameWindow::onCatafalkAnimFinished()
{
    emit gameOver();
}
