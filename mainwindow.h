#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "tool.h"

#include <QMainWindow>
#include <QPushButton>
#include <QVariantAnimation>
#include <QTextEdit>
#include <memory>

class HoverButton : public QPushButton {
    Q_OBJECT

public:
    explicit HoverButton(const QString &text = "", QWidget *parent = nullptr);

    QColor curColor;
    QVariantAnimation* animate = NULL;

signals:
    void hoverEnter();
    void hoverLeave();

protected:
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    void animateButtonBg(HoverButton *btn, const QString& baseStyle, const QColor &endColor);
};
#endif // MAINWINDOW_H
