#ifndef CHARPAGE_H
#define CHARPAGE_H

#include <QWidget>

class CharPage : public QWidget{
    Q_OBJECT

public:
    explicit CharPage(QWidget* parent = nullptr, Qt::WindowFlags f = Qt::WindowFlags());
};

#endif // CHARPAGE_H