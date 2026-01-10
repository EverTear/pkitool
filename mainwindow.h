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
    bool ignoreSpaceStatus;
    enum class EncodingSystem{
        STRING,
        CFormatArray,
        HEXADECIMAL,
        DECIMAL,
        OCTAL,
        BINARY,
        BASE64,
        CHARACTER,
    };
    std::unique_ptr<Tool> tool;

    void animateButtonBg(HoverButton *btn, const QString& baseStyle, const QColor &endColor);
    void initCharPage(QWidget* charPage);
    unsigned int countChar(const QString& text, EncodingSystem ns, const QString& charSet, bool ignoreInvisible);
    QStringList getIConvEncodingList();
    void rawBytesFormat(QByteArray& rawData, EncodingSystem ns, const QString& charSet, QString& outStr);
};
#endif // MAINWINDOW_H
