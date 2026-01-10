#ifndef ZOOMABLETEXTEDIT_H
#define ZOOMABLETEXTEDIT_H

#include <QTextEdit>

class ZoomableTextEdit : public QTextEdit
{
public:
    explicit ZoomableTextEdit(QWidget* parent = nullptr);

protected:
    void wheelEvent(QWheelEvent *event) override;
};

#endif // ZOOMABLETEXTEDIT_H
