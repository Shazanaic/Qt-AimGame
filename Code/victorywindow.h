#pragma once

#include <QWidget>
#include <QPushButton>
#include <QLabel>

QT_BEGIN_NAMESPACE
namespace Ui { class VictoryWindow; }
QT_END_NAMESPACE

class VictoryWindow : public QWidget {
    Q_OBJECT

public:
    explicit VictoryWindow(QWidget *parent = nullptr);
    ~VictoryWindow() override;

signals:
    void restartClicked();
    void menuClicked();

private:
    Ui::VictoryWindow *ui;
};
