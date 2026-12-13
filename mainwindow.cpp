#include "mainwindow.h"
#include "zoomabletextedit.h"
#include "errnum.h"
#include "com_enum.h"
#include "charpage.h"

#include <QStackedWidget>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QVariantAnimation>
#include <QButtonGroup>
#include <QEvent>
#include <QVector>
#include <QComboBox>
#include <QCheckBox>
#include <iconv.h>
#include <QLineEdit>
#include <QByteArray>
#include <QRegularExpression>
#include <QFileDialog>
#include <QFile>
#include <QMessageBox>
#include <QRandomGenerator>

HoverButton::HoverButton(const QString &text, QWidget *parent)
    : QPushButton(text, parent)
{
    setAttribute(Qt::WA_Hover);  // 保守起见加上
}

void HoverButton::enterEvent(QEnterEvent *event) {
    emit hoverEnter();
    QPushButton::enterEvent(event);
}

void HoverButton::leaveEvent(QEvent *event) {
    emit hoverLeave();
    QPushButton::leaveEvent(event);
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    resize(800, 600);
    setMinimumSize(800, 600);

    // ===== 创建 central widget 和主布局 =====
    auto central = new QWidget(this);
    auto mainLayout = new QVBoxLayout(central);
    setCentralWidget(central);
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    // ===== 顶部按钮区域 =====

    const QString initColorStr = "#ebebeb";

    auto navWidget = new QWidget();
    navWidget->setFixedHeight(60);
    navWidget->setStyleSheet(QString("background-color: " + initColorStr));

    auto navLayout = new QHBoxLayout(navWidget);
    // 设置布局不留空隙
    navLayout->setSpacing(0);
    navLayout->setContentsMargins(0, 0, 0, 0);
    navLayout->setAlignment(Qt::AlignLeft);  // 左对齐按钮

    struct PageElement{
        HoverButton* btn;
        QWidget* widget;
        int widgetIndex;

        PageElement(HoverButton* btn, QWidget* widget)
            : btn(btn), widget(widget){}
    };
    QVector<PageElement*> pageVector;

    auto charBtn = new HoverButton("字符处理");
    auto calBtn = new HoverButton("运算工具");
    auto certBtn = new HoverButton("证书工具");
    auto netBtn = new HoverButton("网络工具");

    auto charPage = new CharPage();

    auto pageCal = new QWidget();
    auto layout2 = new QVBoxLayout(pageCal);
    layout2->addWidget(new QLabel("这是页面 2"));

    auto pageCert = new QWidget();
    auto layout3 = new QVBoxLayout(pageCert);
    layout3->addWidget(new QLabel("这是页面 3"));

    auto pageNet = new QWidget();
    auto layout4 = new QVBoxLayout(pageNet);
    layout4->addWidget(new QLabel("这是页面 4"));

    pageVector.append(new PageElement(charBtn, charPage));
    pageVector.append(new PageElement(calBtn, pageCal));
    pageVector.append(new PageElement(certBtn, pageCert));
    pageVector.append(new PageElement(netBtn, pageNet));

    const QString baseStyle = R"(
        padding: 0px;
        margin: 0px;
        border: none;
    )";
    QColor initColor(initColorStr);
    const QString initStyle = baseStyle + "background-color: " + initColorStr;
    QColor hoverColor("#f2f2f2");
    const QString checkedColorStr = "#ffffff";
    QColor checkedColor(checkedColorStr);
    const QString checkedStyle = baseStyle + "background-color: " + checkedColorStr;

    auto btnGroup = new QButtonGroup(this);
    btnGroup->setExclusive(true);

    // ===== 页面切换区域 =====

    auto stackWidget = new QWidget();
    auto stackLayout = new QVBoxLayout(stackWidget);
    stackLayout->setContentsMargins(0, 0, 0, 0);
    auto stack = new QStackedWidget();

    for(PageElement* element : pageVector){
        element->btn->setCheckable(true);
        element->btn->setStyleSheet(initStyle);
        element->btn->curColor = initColor;
        btnGroup->addButton(element->btn);
        connect(element->btn, &HoverButton::hoverEnter, [=](){
            if(!element->btn->isChecked()){
                animateButtonBg(element->btn, baseStyle, hoverColor);
            }
        });
        connect(element->btn, &HoverButton::hoverLeave, [=](){
            if(!element->btn->isChecked()){
                animateButtonBg(element->btn, baseStyle, initColor);
            }
        });
        connect(element->btn, &QPushButton::toggled, [=](bool checked){
            if(checked){
                animateButtonBg(element->btn, baseStyle, checkedColor);
            }else{
                animateButtonBg(element->btn, baseStyle, initColor);
            }
        });

        // 设置固定宽度
        element->btn->setFixedWidth(100);
        // 设置按钮“顶天立地”
        element->btn->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
        navLayout->addWidget(element->btn);

        // element->widget->setStyleSheet(QString("background-color: #ffffff"));
        element->widgetIndex = stack->addWidget(element->widget);
        connect(element->btn, &QPushButton::clicked, [stack, element]() {
            stack->setCurrentIndex(element->widgetIndex);
        });
    }
    charBtn->setChecked(true);
    charBtn->setStyleSheet(checkedStyle);
    charBtn->curColor = checkedColor;

    stack->setCurrentIndex(0);
    stackLayout->addWidget(stack);

    // ===== 添加到主布局 =====
    mainLayout->addWidget(navWidget);
    mainLayout->addWidget(stackWidget);
}

void MainWindow::animateButtonBg(HoverButton *btn, const QString& baseStyle, const QColor &endColor)
{
    if(btn->animate){
        btn->animate->stop();
        delete btn->animate;
    }
    btn->animate = new QVariantAnimation(btn);  // 以按钮为父对象，自动销毁
    btn->animate->setDuration(100);
    btn->animate->setStartValue(btn->curColor);
    btn->animate->setEndValue(endColor);
    btn->animate->setEasingCurve(QEasingCurve::InOutQuad);

    connect(btn->animate, &QVariantAnimation::valueChanged, [btn, baseStyle](const QVariant &value) {
        QColor c = value.value<QColor>();
        QString style = baseStyle + QString("background-color: %1;").arg(c.name());
        btn->setStyleSheet(style);
        btn->curColor = c;
    });

    btn->animate->start();
}

MainWindow::~MainWindow() {}
