#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QCoreApplication>
#include <QRandomGenerator>
#include <QVariantAnimation>
#include <QRegularExpression>
#include <QtMath>
#include <QDebug>

static constexpr int STATIC_RADIUS = 200;  // для окна 1200×800

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    ui(new Ui::MainWindow),
    scene(new QGraphicsScene(this)),
    head(nullptr),
    countParticipants(0),
    wordIndex(0),
    current(nullptr),
    previous(nullptr),
    timer(new QTimer(this)),
    grustPlayer(new QMediaPlayer(this)),
    grustAudioOut(new QAudioOutput(this))
{
    ui->setupUi(this);
    ui->graphicsView->setScene(scene);
    ui->graphicsView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ui->graphicsView->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);


    // три уровня вверх, чтобы попасть в корень проекта
    QDir d(QCoreApplication::applicationDirPath());
    d.cdUp(); d.cdUp(); d.cdUp();
    basePath = d.absolutePath();

    // грустная музыка
    grustPlayer->setAudioOutput(grustAudioOut);
    grustPlayer->setSource(QUrl::fromLocalFile(basePath + "/grust.mp3"));

    loadRhymes(basePath + "/schitalki.txt");
    loadParticipants(basePath + "/People.txt");
    arrangeCircle();  // первый вывод по кругу

    connect(timer, &QTimer::timeout, this, &MainWindow::nextWord);
}

MainWindow::~MainWindow() {
    // освободим список
    if (head) {
        Person* p = head->next;
        while (p != head) {
            Person* nx = p->next;
            delete p->item;
            delete p->winMusic;
            delete p->winAudioOut;
            delete p;
            p = nx;
        }
        delete head->item;
        delete head->winMusic;
        delete head->winAudioOut;
        delete head;
    }
    delete ui;
}

void MainWindow::loadRhymes(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return;
    QByteArray d = f.readAll();
    QString text = QString::fromLocal8Bit(d);
    auto blocks = text.split(QRegularExpression("\\r?\\n\\s*\\r?\\n"), Qt::SkipEmptyParts);
    for (auto &b : blocks)
        rhymes.append(b.trimmed().replace(QRegularExpression("\\r?\\n"), " "));
    qDebug() << "Loaded rhymes:" << rhymes.size();
}

void MainWindow::loadParticipants(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly|QIODevice::Text)) return;
    QTextStream in(&f);
    Person* tail = nullptr;
    while (!in.atEnd()) {
        QString full = in.readLine().trimmed();
        if (full.isEmpty()) continue;
        QString surname = full.section(' ',0,0);

        // картинка
        QPixmap pix(basePath + "/photo/" + surname + ".jpg");
        if (pix.isNull()) {
            qWarning() << "No image for" << surname;
            pix = QPixmap(TARGET_SIZE,TARGET_SIZE);
            pix.fill(Qt::gray);
        }
        auto scaled = pix.scaled(TARGET_SIZE, TARGET_SIZE, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        auto *item = scene->addPixmap(scaled);
        item->setOffset(-scaled.width()/2, -scaled.height()/2);

        // музыка победы
        auto *m = new QMediaPlayer(this);
        auto *ao = new QAudioOutput(this);
        m->setAudioOutput(ao);
        m->setSource(QUrl::fromLocalFile(basePath + "/music/" + surname + ".mp3"));

        // узел
        Person* p = new Person{full,surname,item,m,ao,nullptr};
        if (!head) {
            head = tail = p;
            p->next = head;
        } else {
            tail->next = p;
            p->next = head;
            tail = p;
        }
        ++countParticipants;
    }
    qDebug() << "Loaded participants:" << countParticipants;
}

void MainWindow::arrangeCircle() {
    if (!head || countParticipants == 0) return;

    QSizeF vsz = ui->graphicsView->viewport()->size();
    scene->setSceneRect(0, 0, vsz.width(), vsz.height());

    QPointF center(vsz.width()/2, vsz.height()/2);
    qreal R = STATIC_RADIUS;
    qreal step = 2*M_PI / countParticipants;
    Person* p = head;
    for (int i = 0; i < countParticipants; ++i) {
        qreal a = i * step;
        QPointF pos = center + QPointF(qCos(a), qSin(a)) * R;
        p->item->setPos(pos);
        p = p->next;
    }

    ui->graphicsView->centerOn(center);
}


void MainWindow::highlightParticipant(Person* p){
    Person* it=head;
    do{
        it->item->setOpacity(it==p?1.0:0.5);
        it=it->next;
    }while(it!=head);
}

Person* MainWindow::randomParticipant(){
    int idx=QRandomGenerator::global()->bounded(countParticipants);
    Person* p=head;
    while(idx--) p=p->next;
    return p;
}

void MainWindow::on_startButton_clicked(){
    if(rhymes.isEmpty()||countParticipants<2) return;
    int rid=QRandomGenerator::global()->bounded(rhymes.size());
    words=rhymes[rid].split(QRegularExpression("\\s+"),Qt::SkipEmptyParts);
    wordIndex=0;
    current=randomParticipant();
    previous=nullptr;
    highlightParticipant(current);
    timer->start(500);
}

void MainWindow::nextWord(){
    if(wordIndex<words.size()){
        ui->labelWord->setText(words[wordIndex++]);
        // подсвечиваем текущего шага
        highlightParticipant(current);
        previous=current;
        current=current->next;
    }
    if(wordIndex>=words.size()){
        timer->stop();
        grustPlayer->play();
        // анимация удаления previous
        auto *anim=new QVariantAnimation(this);
        anim->setStartValue(previous->item->pos());
        anim->setEndValue(QPointF(width(),0));
        anim->setDuration(800);
        connect(anim,&QVariantAnimation::valueChanged,this,[it=previous->item](auto v){
            it->setPos(v.toPointF());
        });
        anim->start(QAbstractAnimation::DeleteWhenStopped);
        connect(anim,&QVariantAnimation::finished,this,[this](){
            // удаляем previous
            if(!previous) return;
            Person* toDel=previous;
            // найдем предшественника
            Person* pred=head;
            while(pred->next!=toDel) pred=pred->next;
            if(toDel==head) head=head->next;
            pred->next=toDel->next;
            delete toDel->item;
            delete toDel->winMusic;
            delete toDel->winAudioOut;
            if(toDel==current) current=current->next;
            delete toDel;
            --countParticipants;
            if(countParticipants>1){
                arrangeCircle();
                wordIndex=0;
                highlightParticipant(current);
                timer->start(500);
            } else {
                finishGame();
            }
        });
    }
}

void MainWindow::removeCurrent(){ /* теперь не нужен */ }

void MainWindow::finishGame(){
    ui->labelWord->setText("Winner: "+head->fullName);
    QPixmap vk(basePath+"/venok.png");
    auto scaled=vk.scaled(TARGET_SIZE,TARGET_SIZE,Qt::KeepAspectRatio,Qt::SmoothTransformation);
    auto*crown=scene->addPixmap(scaled);
    crown->setOffset(-scaled.width()/2,-scaled.height()/2);
    crown->setPos(head->item->pos());
    head->winMusic->play();
}
