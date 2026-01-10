#include "zoomabletextedit.h"

#include <QWheelEvent>

ZoomableTextEdit::ZoomableTextEdit(QWidget* parent) : QTextEdit(parent) {
    // 下放到具体对象中设置，有的对象需要自动换行
    // setLineWrapMode(QTextEdit::NoWrap);  // 禁用自动换行，使用水平滚动条
    // setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);  // 需要时显示水平滚动条
}

void ZoomableTextEdit::wheelEvent(QWheelEvent *event){
    if (event->modifiers() & Qt::ControlModifier) {
        QFont f = font();
        qreal size = f.pointSizeF();
        qreal delta = 0.2; // 每次调整 0.2 号
        if (event->angleDelta().y() > 0)
            size += delta;
        else
            size = qMax(1.0, size - delta);
        f.setPointSizeF(size);
        setFont(f);

        // 重新设置 tab 宽度
        QFontMetricsF fm(f);
        QTextOption opt = document()->defaultTextOption();
        opt.setTabStopDistance(fm.horizontalAdvance('a') * 4);
        document()->setDefaultTextOption(opt);

        event->accept();
    } else {
        QTextEdit::wheelEvent(event);
    }
}
