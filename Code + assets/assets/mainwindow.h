#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QGraphicsPixmapItem>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QTimer>

static constexpr int TARGET_SIZE = 100;

struct Person {
    QString fullName;
    QString surname;
    QGraphicsPixmapItem* item;
    QMediaPlayer* winMusic;
    QAudioOutput* winAudioOut;
    Person* next;
};

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void on_startButton_clicked();
    void nextWord();

private:
    Ui::MainWindow *ui;
    QGraphicsScene *scene;
    Person* head;
    int countParticipants;

    QVector<QString> rhymes;
    QStringList words;
    int wordIndex;
    Person* current;
    Person* previous;

    QTimer* timer;
    QMediaPlayer* grustPlayer;
    QAudioOutput* grustAudioOut;

    QString basePath;

    void loadRhymes(const QString& path);
    void loadParticipants(const QString& path);
    void arrangeCircle();
    void highlightParticipant(Person* p);
    void removeCurrent();
    Person* randomParticipant();
    void finishGame();
};

#endif // MAINWINDOW_H
