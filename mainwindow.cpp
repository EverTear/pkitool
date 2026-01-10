#include "mainwindow.h"
#include "zoomabletextedit.h"
#include "errnum.h"
#include "com_enum.h"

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
    this->tool = std::make_unique<Tool>();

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

    auto charPage = new QWidget();
    initCharPage(charPage);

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

        element->widget->setStyleSheet(QString("background-color: #ffffff"));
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

void MainWindow::initCharPage(QWidget* charPage){
    auto charSet = getIConvEncodingList();

    // ====== 上方提示和选项区域 ======
    auto layout = new QVBoxLayout(charPage);
    layout->setContentsMargins(20, 5, 20, 5);
    layout->setSpacing(0);

    auto upOptionWidget = new QWidget();
    upOptionWidget->setContentsMargins(0, 0, 0, 0);
    auto upOptionLayout = new QHBoxLayout(upOptionWidget);
    upOptionLayout->setContentsMargins(0, 0, 0, 0);
    upOptionLayout->setAlignment(Qt::AlignLeft);

    auto upPromptText = new QLabel("当前数据格式：");

    auto upComboBox = new QComboBox();
    // upComboBox->setFixedWidth(200);
    upComboBox->setStyleSheet("background-color: auto;");
    upComboBox->setEditable(false);
    upComboBox->addItem("Str-字符串", QVariant::fromValue(EncodingSystem::STRING));
    upComboBox->addItem("C风格数组", QVariant::fromValue(EncodingSystem::CFormatArray));
    upComboBox->addItem("Hex-十六进制", QVariant::fromValue(EncodingSystem::HEXADECIMAL));
    upComboBox->addItem("Dec-十进制", QVariant::fromValue(EncodingSystem::DECIMAL));
    upComboBox->addItem("Oct-八进制", QVariant::fromValue(EncodingSystem::OCTAL));
    upComboBox->addItem("Bin-二进制", QVariant::fromValue(EncodingSystem::BINARY));
    upComboBox->addItem("Base64-可见字符", QVariant::fromValue(EncodingSystem::BASE64));

    auto upCharSetComboBox = new QComboBox();
    upCharSetComboBox->setStyleSheet("background-color: auto;");
    for(auto set:charSet){
        upCharSetComboBox->addItem(set);
    }

    auto ignoreSpace = new QCheckBox("忽略不可见字符");
    ignoreSpace->setChecked(true);

    auto openFileBtn = new QPushButton("打开文件");
    openFileBtn->setStyleSheet("background-color: auto;");

    auto rndDataBtn = new QPushButton("随机数据");
    rndDataBtn->setStyleSheet("background-color: auto;");
    rndDataBtn->hide();

    auto rndDataLenLineEdit = new QLineEdit();
    rndDataLenLineEdit->setStyleSheet("background-color: auto;");
    rndDataLenLineEdit->setText("16");
    // rndDataLenLineEdit->setMinimumWidth(50);
    rndDataLenLineEdit->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    rndDataLenLineEdit->hide();

    auto rndDataLenUnitLabel = new QLabel("字节");
    rndDataLenUnitLabel->setStyleSheet("background-color: auto;");
    rndDataLenUnitLabel->hide();

    upOptionLayout->addWidget(upPromptText);
    upOptionLayout->addWidget(upComboBox);
    upOptionLayout->addWidget(upCharSetComboBox);
    upOptionLayout->addWidget(ignoreSpace);
    upOptionLayout->addWidget(openFileBtn);
    upOptionLayout->addWidget(rndDataBtn);
    upOptionLayout->addWidget(rndDataLenLineEdit);
    upOptionLayout->addWidget(rndDataLenUnitLabel);

    ignoreSpaceStatus = ignoreSpace->isChecked();
    connect(upComboBox, &QComboBox::currentIndexChanged, [=](){
        EncodingSystem currentData = upComboBox->currentData().value<EncodingSystem>();
        if(currentData == EncodingSystem::STRING){
            upCharSetComboBox->show();
        }else{
            upCharSetComboBox->hide();
        }
        if(
            currentData == EncodingSystem::CFormatArray ||
            currentData == EncodingSystem::HEXADECIMAL ||
            currentData == EncodingSystem::DECIMAL ||
            currentData == EncodingSystem::OCTAL ||
            currentData == EncodingSystem::BINARY ||
            currentData == EncodingSystem::BASE64
        ){
            ignoreSpaceStatus = ignoreSpace->isChecked();
            ignoreSpace->setChecked(false);
            ignoreSpace->hide();
        }else{
            ignoreSpace->setChecked(ignoreSpaceStatus);
            ignoreSpace->show();
        }
        if(
            currentData == EncodingSystem::CFormatArray ||
            currentData == EncodingSystem::HEXADECIMAL ||
            currentData == EncodingSystem::DECIMAL ||
            currentData == EncodingSystem::OCTAL ||
            currentData == EncodingSystem::BINARY
        ){
            rndDataBtn->show();
            rndDataLenLineEdit->show();
            rndDataLenUnitLabel->show();
        }else{
            rndDataBtn->hide();
            rndDataLenLineEdit->hide();
            rndDataLenUnitLabel->hide();
        }

    });

    // ===== 上方文本编辑区域 ======

    auto upTextEdit = new ZoomableTextEdit();
    upTextEdit->setStyleSheet("background-color: auto;");
    auto opt = upTextEdit->document()->defaultTextOption();
    opt.setWrapMode(QTextOption::WrapAnywhere);
    upTextEdit->document()->setDefaultTextOption(opt);

    auto upFooterWidget = new QWidget();
    upFooterWidget->setContentsMargins(0, 0, 0, 0);
    auto upFooterLayout = new QHBoxLayout(upFooterWidget);
    upFooterLayout->setContentsMargins(0, 0, 0, 0);
    upFooterLayout->setSpacing(0);

    auto upFooterLine = new QFrame();
    upFooterLine->setFrameShape(QFrame::HLine);
    upFooterLine->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    upFooterLine->setStyleSheet("color:#d0d0d0;");
    upFooterLine->setContentsMargins(0, 0, 10, 0);

    auto upChoseByteLabel = new QLabel("0");
    upChoseByteLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    upChoseByteLabel->setContentsMargins(0, 0, 3, 0);

    auto upChoseTotalByteSplitLabel = new QLabel("|");
    upChoseTotalByteSplitLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    upChoseTotalByteSplitLabel->setContentsMargins(0, 0, 3, 0);

    auto upTotalByteLabel = new QLabel("0");
    upTotalByteLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    upTotalByteLabel->setContentsMargins(0, 0, 3, 0);

    auto upByteUnitLabel = new QLabel("字节");
    upByteUnitLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    upByteUnitLabel->setContentsMargins(0, 0, 10, 0);

    auto upChoseCharLabel = new QLabel("0");
    upChoseCharLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    upChoseCharLabel->setContentsMargins(0, 0, 3, 0);

    auto upChoseTotalCharSplitLabel = new QLabel("|");
    upChoseTotalCharSplitLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    upChoseTotalCharSplitLabel->setContentsMargins(0, 0, 3, 0);

    auto upTotalCharLabel = new QLabel("0");
    upTotalCharLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    upTotalCharLabel->setContentsMargins(0, 0, 3, 0);

    auto upCharUnitLabel = new QLabel("字符");
    upCharUnitLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);

    upFooterLayout->addWidget(upFooterLine);
    upFooterLayout->addWidget(upChoseByteLabel);
    upFooterLayout->addWidget(upChoseTotalByteSplitLabel);
    upFooterLayout->addWidget(upTotalByteLabel);
    upFooterLayout->addWidget(upByteUnitLabel);
    upFooterLayout->addWidget(upChoseCharLabel);
    upFooterLayout->addWidget(upChoseTotalCharSplitLabel);
    upFooterLayout->addWidget(upTotalCharLabel);
    upFooterLayout->addWidget(upCharUnitLabel);

    // ===== 下方选项区域 ======
    auto downOptionWidget = new QWidget();
    downOptionWidget->setContentsMargins(0, 0, 0, 0);
    auto downOptionLayout = new QHBoxLayout(downOptionWidget);
    downOptionLayout->setContentsMargins(0, 0, 0, 0);
    downOptionLayout->setAlignment(Qt::AlignLeft);

    auto downPromptText = new QLabel("目标数据格式：");

    auto downComboBox = new QComboBox();
    // downComboBox->setFixedWidth(200);
    downComboBox->setStyleSheet("background-color: auto;");
    downComboBox->setEditable(false);
    downComboBox->addItem("Str-字符串", QVariant::fromValue(EncodingSystem::STRING));
    downComboBox->addItem("C风格数组", QVariant::fromValue(EncodingSystem::CFormatArray));
    downComboBox->addItem("Hex-十六进制", QVariant::fromValue(EncodingSystem::HEXADECIMAL));
    downComboBox->addItem("Dec-十进制", QVariant::fromValue(EncodingSystem::DECIMAL));
    downComboBox->addItem("Oct-八进制", QVariant::fromValue(EncodingSystem::OCTAL));
    downComboBox->addItem("Bin-二进制", QVariant::fromValue(EncodingSystem::BINARY));
    downComboBox->addItem("Base64-可见字符", QVariant::fromValue(EncodingSystem::BASE64));

    auto downCharSetComboBox = new QComboBox();
    downCharSetComboBox->setStyleSheet("background-color: auto;");
    for(auto set:charSet){
        downCharSetComboBox->addItem(set);
    }

    auto CFormatComboBox = new QComboBox();
    CFormatComboBox->setStyleSheet("background-color: auto;");
    CFormatComboBox->addItem("十六进制", QVariant::fromValue(CArrayFormatStyle::Hex));
    CFormatComboBox->addItem("十进制", QVariant::fromValue(CArrayFormatStyle::Dec));
    CFormatComboBox->addItem("二进制", QVariant::fromValue(CArrayFormatStyle::Bin));
    CFormatComboBox->hide();
    auto addSpaceCheckBox = new QCheckBox("添加空格");
    addSpaceCheckBox->setChecked(true);
    addSpaceCheckBox->hide();
    auto with0xPrefixCheckBox = new QCheckBox("0x前缀");
    with0xPrefixCheckBox->setChecked(true);
    with0xPrefixCheckBox->hide();
    auto withIndentCheckBox = new QCheckBox("添加缩进");
    withIndentCheckBox->setChecked(true);
    withIndentCheckBox->hide();
    auto base64TypeComboBox = new QComboBox();
    base64TypeComboBox->setStyleSheet("background-color: auto;");
    base64TypeComboBox->addItem("标准Base64编码", QVariant::fromValue(static_cast<int>(QByteArray::Base64Encoding)));
    base64TypeComboBox->addItem("URL安全Base64编码", QVariant::fromValue(static_cast<int>(QByteArray::Base64UrlEncoding)));
    base64TypeComboBox->hide();
    auto base64IgnoreEqualCheckBox = new QCheckBox("省略结尾等号");
    base64IgnoreEqualCheckBox->setChecked(false);
    base64IgnoreEqualCheckBox->hide();
    
    auto addLineBreakCheckBox = new QCheckBox("自动换行");
    addLineBreakCheckBox->setChecked(true);
    auto lineBreakLengthLineEdit = new QLineEdit();
    lineBreakLengthLineEdit->setMinimumWidth(25);
    lineBreakLengthLineEdit->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    lineBreakLengthLineEdit->setStyleSheet("background-color: auto");
    lineBreakLengthLineEdit->setText("32");

    auto convertBtn = new QPushButton("转换");
    convertBtn->setStyleSheet("background-color: auto");

    downOptionLayout->addWidget(downPromptText);
    downOptionLayout->addWidget(downComboBox);
    downOptionLayout->addWidget(downCharSetComboBox);
    downOptionLayout->addWidget(CFormatComboBox);
    downOptionLayout->addWidget(addSpaceCheckBox);
    downOptionLayout->addWidget(with0xPrefixCheckBox);
    downOptionLayout->addWidget(withIndentCheckBox);
    downOptionLayout->addWidget(base64TypeComboBox);
    downOptionLayout->addWidget(base64IgnoreEqualCheckBox);
    downOptionLayout->addWidget(addLineBreakCheckBox);
    downOptionLayout->addWidget(lineBreakLengthLineEdit);
    downOptionLayout->addWidget(convertBtn);

    connect(addLineBreakCheckBox, &QCheckBox::toggled, [=](bool checked){
        if(checked){
            lineBreakLengthLineEdit->show();
        }else{
            lineBreakLengthLineEdit->hide();
        }
    });

    connect(downComboBox, &QComboBox::currentIndexChanged, [=](){
        auto currentData = downComboBox->currentData().value<EncodingSystem>();

        // Hide everything first, then enable/show what's needed per branch
        downCharSetComboBox->hide();
        addSpaceCheckBox->hide();
        CFormatComboBox->hide();
        with0xPrefixCheckBox->hide();
        withIndentCheckBox->hide();
        base64TypeComboBox->hide();
        base64IgnoreEqualCheckBox->hide();

        if(currentData == EncodingSystem::STRING){
            // For string output only charset selection is needed
            downCharSetComboBox->show();
        }else if(currentData == EncodingSystem::CFormatArray){
            // C array: show format style, spacing and indentation options
            addSpaceCheckBox->show();
            withIndentCheckBox->show();
            CFormatComboBox->show();
        }else if(currentData == EncodingSystem::HEXADECIMAL){
            // Hex: show spacing and 0x prefix option
            addSpaceCheckBox->setChecked(false);
            addSpaceCheckBox->show();
            with0xPrefixCheckBox->setChecked(false);
            with0xPrefixCheckBox->show();
        }else if(currentData == EncodingSystem::DECIMAL){
            addSpaceCheckBox->setChecked(true);
            addSpaceCheckBox->show();
        }else if(currentData == EncodingSystem::OCTAL){
            addSpaceCheckBox->setChecked(true);
            addSpaceCheckBox->show();
        }else if(currentData == EncodingSystem::BINARY){
            addSpaceCheckBox->setChecked(true);
            addSpaceCheckBox->show();
        }else if(currentData == EncodingSystem::BASE64){
            // Base64: show type selector and omit-equals option
            base64TypeComboBox->show();
            base64IgnoreEqualCheckBox->show();
        }
    });

    auto downTextEdit = new ZoomableTextEdit();
    downTextEdit->setStyleSheet("background-color: auto;");
    downTextEdit->setWordWrapMode(QTextOption::NoWrap);
    downTextEdit->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    auto downFooterWidget = new QWidget();
    downFooterWidget->setContentsMargins(0, 0, 0, 0);
    auto downFooterLayout = new QHBoxLayout(downFooterWidget);
    downFooterLayout->setContentsMargins(0, 0, 0, 0);
    // downFooterLayout->setAlignment(Qt::AlignRight);
    downFooterLayout->setSpacing(0);

    auto downFooterLine = new QFrame();
    downFooterLine->setFrameShape(QFrame::HLine);
    downFooterLine->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    downFooterLine->setStyleSheet("color:#d0d0d0;");
    downFooterLine->setContentsMargins(0, 0, 10, 0);

    auto downChoseByteLabel = new QLabel("0");
    downChoseByteLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    downChoseByteLabel->setContentsMargins(0, 0, 3, 0);

    auto downChoseTotalByteSplitLabel = new QLabel("|");
    downChoseTotalByteSplitLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    downChoseTotalByteSplitLabel->setContentsMargins(0, 0, 3, 0);

    auto downTotalByteLabel = new QLabel("0");
    downTotalByteLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    downTotalByteLabel->setContentsMargins(0, 0, 3, 0);

    auto downByteUnitLabel = new QLabel("字节");
    downByteUnitLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    downByteUnitLabel->setContentsMargins(0, 0, 10, 0);

    auto downChoseCharLabel = new QLabel("0");
    downChoseCharLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    downChoseCharLabel->setContentsMargins(0, 0, 3, 0);

    auto downChoseTotalCharSplitLabel = new QLabel("|");
    downChoseTotalCharSplitLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    downChoseTotalCharSplitLabel->setContentsMargins(0, 0, 3, 0);

    auto downTotalCharLabel = new QLabel("0");
    downTotalCharLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    downTotalCharLabel->setContentsMargins(0, 0, 3, 0);

    auto downCharUnitLabel = new QLabel("字符");
    downCharUnitLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);

    downFooterLayout->addWidget(downFooterLine);
    downFooterLayout->addWidget(downChoseByteLabel);
    downFooterLayout->addWidget(downChoseTotalByteSplitLabel);
    downFooterLayout->addWidget(downTotalByteLabel);
    downFooterLayout->addWidget(downByteUnitLabel);
    downFooterLayout->addWidget(downChoseCharLabel);
    downFooterLayout->addWidget(downChoseTotalCharSplitLabel);
    downFooterLayout->addWidget(downTotalCharLabel);
    downFooterLayout->addWidget(downCharUnitLabel);

    layout->addWidget(upOptionWidget);
    layout->addWidget(upTextEdit);
    layout->addWidget(upFooterWidget);
    layout->addWidget(downOptionWidget);
    layout->addWidget(downTextEdit);
    layout->addWidget(downFooterWidget);

    connect(rndDataLenLineEdit, &QLineEdit::textChanged, [=](const QString& text){
        bool ok;
        int len = text.toInt(&ok);
        if(!ok || len <= 0){
            rndDataLenLineEdit->setText("16");
            return;
        }
        if(len > 1000000){
            QMessageBox::warning(this, "警告", "生成的随机数据长度过大，可能导致性能问题。");
            rndDataLenLineEdit->setText("1000000");
        }
    });

    auto displatOnUpperTextEdit = [=](const QByteArray& data){
        QString displayContent;
        switch(upComboBox->currentData().value<EncodingSystem>()){
            case EncodingSystem::STRING:{
                tool->bytesToQString(data, upCharSetComboBox->currentText(), displayContent);
                break;
            }
            case EncodingSystem::CFormatArray:{
                tool->bytesToCFormatArray(data, false, false, CArrayFormatStyle::Hex, -1, displayContent);
                break;
            }
            case EncodingSystem::HEXADECIMAL:{
                tool->bytesToHexQString(data, false, false, -1, displayContent);
                break;
            }
            case EncodingSystem::DECIMAL:{
                tool->bytesToDecQString(data, false, -1, displayContent);
                break;
            }
            case EncodingSystem::OCTAL:{
                tool->bytesToOctQString(data, false, -1, displayContent);
                break;
            }
            case EncodingSystem::BINARY:{
                tool->bytesToBinQString(data, false, -1, displayContent);
                break;
            }
            case EncodingSystem::BASE64:{
                tool->bytesToBase64QString(data, QByteArray::Base64Encoding, -1, displayContent);
                break;
            }
            default:{
                break;
            }
        }
        upTextEdit->setText(displayContent);
    };

    connect(rndDataBtn, &QPushButton::clicked, [=](){
        bool ok;
        int len = rndDataLenLineEdit->text().toInt(&ok);
        if(!ok || len <= 0){
            QMessageBox::warning(this, "警告", "请输入有效的随机数据长度。");
            return;
        }
        if(len > 1000000){
            QMessageBox::warning(this, "警告", "生成的随机数据长度过大，可能导致性能问题。");
            return;
        }
        QByteArray data;
        data.resize(len);

        for (int i = 0; i < len; ++i) {
            data[i] = static_cast<char>(
                QRandomGenerator::global()->bounded(256)
            );
        }
        displatOnUpperTextEdit(data);
    });

    connect(openFileBtn, &QPushButton::clicked, [=](){
        QString fileName = QFileDialog::getOpenFileName(this, "打开文件", "", "All Files (*);;Text Files (*.txt)");
        if(fileName.isEmpty()){
            return;
        }
        QByteArray fileContent;
        QString displayContent;
        if(tool->fileToBytes(fileName, upCharSetComboBox->currentText(), fileContent)){
            QMessageBox::warning(this, "打开文件失败", "无法打开文件，请检查文件路径和权限。");
            return;
        }
        displatOnUpperTextEdit(fileContent);
    });

    auto countTotal = [=](){
        unsigned long long int totalChar = MainWindow::countChar(upTextEdit->toPlainText(), EncodingSystem::CHARACTER, upCharSetComboBox->currentText(), ignoreSpace->isChecked());
        unsigned long long int totalBytes =  MainWindow::countChar(upTextEdit->toPlainText(), static_cast<EncodingSystem>(upComboBox->currentData().toInt()), upCharSetComboBox->currentText(), ignoreSpace->isChecked());
        upTotalByteLabel->setText(QString("%1").arg(totalBytes));
        upTotalCharLabel->setText(QString("%1").arg(totalChar));
    };

    auto countSelected = [=](){
        QString selected = upTextEdit->textCursor().selectedText();
        selected.replace(QChar(0x2029), QChar('\n'));
        unsigned long long int selectedChar = MainWindow::countChar(selected, EncodingSystem::CHARACTER, upCharSetComboBox->currentText(), ignoreSpace->isChecked());
        unsigned long long int selectedBytes = MainWindow::countChar(selected, static_cast<EncodingSystem>(upComboBox->currentData().toInt()), upCharSetComboBox->currentText(), ignoreSpace->isChecked());
        upChoseByteLabel->setText(QString("%1").arg(selectedBytes));
        upChoseCharLabel->setText(QString("%1").arg(selectedChar));
    };

    connect(upTextEdit, &QTextEdit::textChanged, countTotal);
    connect(ignoreSpace, &QCheckBox::toggled, countTotal);
    connect(upComboBox, &QComboBox::currentIndexChanged, countTotal);
    connect(upCharSetComboBox, &QComboBox::currentIndexChanged, countTotal);

    connect(upTextEdit, &QTextEdit::selectionChanged, countSelected);
    connect(ignoreSpace, &QCheckBox::toggled, countSelected);

    connect(convertBtn, &QPushButton::clicked, [=](){
        QByteArray bytes;
        int lineLen = -1;
        QString str;

        switch(upComboBox->currentData().value<EncodingSystem>()){
            case EncodingSystem::STRING:{
                this->tool->QStringToBytes(upTextEdit->toPlainText(), upCharSetComboBox->currentText(), bytes);
                break;
            }
            case EncodingSystem::CFormatArray:{
                this->tool->CFormatArrayToBytes(upTextEdit->toPlainText(), bytes);
                break;
            }
            default:{
                break;
            }
        }

        if(addLineBreakCheckBox->isChecked()){
            bool ok;
            lineLen = lineBreakLengthLineEdit->text().toInt(&ok);
            if(!ok || lineLen <= 0){
                QMessageBox::warning(this, "警告", "请输入有效的换行长度。");
                return;
            }
        } else {
            // When auto line-break is disabled, pass -1 to Tool methods
            lineLen = -1;
        }

        switch(downComboBox->currentData().value<EncodingSystem>()){
            case EncodingSystem::STRING:{
                int r = this->tool->bytesToQString(bytes, downCharSetComboBox->currentText(), str);
                if(r == CONVERT_FAILED){
                    // 弹窗提醒
                    QMessageBox::warning(this, "转换失败", "无法转换为目标编码，请检查目标编码格式。");
                    return;
                }
                if(addLineBreakCheckBox->isChecked()){
                    QStringList lines = str.split('\n');
                    QStringList result;
                    for(const QString& line : lines) {
                        QString processedLine;
                        for(int i = 0; i < line.length(); i += lineLen) {
                            if(i + lineLen < line.length()) {
                                processedLine += line.mid(i, lineLen) + "\n";
                            } else {
                                processedLine += line.mid(i);
                            }
                        }
                        result.append(processedLine);
                    }
                    str = result.join('\n');
                }
                downTextEdit->setText(str);
                break;
            }
            case EncodingSystem::CFormatArray:{
                auto style = CFormatComboBox->currentData().value<CArrayFormatStyle>();
                int r = this->tool->bytesToCFormatArray(bytes, addSpaceCheckBox->isChecked(), withIndentCheckBox->isChecked(), style, lineLen, str);
                if(r){
                    QMessageBox::warning(this, "转换失败", "转换失败");
                    return;
                }
                downTextEdit->setText(str);
                break;
            }
            case EncodingSystem::HEXADECIMAL:{
                int r = this->tool->bytesToHexQString(bytes, addSpaceCheckBox->isChecked(), with0xPrefixCheckBox->isChecked(), lineLen, str);
                if(r){
                    QMessageBox::warning(this, "转换失败", "转换失败");
                    return;
                }
                downTextEdit->setText(str);
                break;
            }
            case EncodingSystem::DECIMAL:{
                int r = this->tool->bytesToDecQString(bytes, addSpaceCheckBox->isChecked(), lineLen, str);
                if(r){
                    QMessageBox::warning(this, "转换失败", "转换失败");
                    return;
                }
                downTextEdit->setText(str);
                break;
            }
            case EncodingSystem::OCTAL:{
                int r = this->tool->bytesToOctQString(bytes, addSpaceCheckBox->isChecked(), lineLen, str);
                if(r){
                    QMessageBox::warning(this, "转换失败", "转换失败");
                    return;
                }
                downTextEdit->setText(str);
                break;
            }
            case EncodingSystem::BINARY:{
                int r = this->tool->bytesToBinQString(bytes, addSpaceCheckBox->isChecked(), lineLen, str);
                if(r){
                    QMessageBox::warning(this, "转换失败", "转换失败");
                    return;
                }
                downTextEdit->setText(str);
                break;
            }
            case EncodingSystem::BASE64:{
                int optInt = base64TypeComboBox->currentData().toInt();
                QByteArray::Base64Options options = static_cast<QByteArray::Base64Options>(optInt);
                if (base64IgnoreEqualCheckBox->isChecked()) {
                    options |= QByteArray::OmitTrailingEquals;
                }
                int r = this->tool->bytesToBase64QString(bytes, options, lineLen, str);
                if(r){
                    QMessageBox::warning(this, "转换失败", "转换失败");
                    return;
                }
                downTextEdit->setText(str);
                break;
            }
            default:{
                break;
            }
        }

        
        return;
    });
}

unsigned int MainWindow::countChar(const QString& text, EncodingSystem ns, const QString& charSet, bool ignoreInvisible){
    int res;
    unsigned int count = 0;

    switch(ns){
    case EncodingSystem::STRING:{
        this->tool->countCharInString(text, charSet, ignoreInvisible, &count);
        break;
    }
    case EncodingSystem::CFormatArray:{
        this->tool->countCharInCFormatArray(text, &count);
        break;
    }
    case EncodingSystem::CHARACTER:{
        this->tool->countCharInCharacter(text, ignoreInvisible, &count);
        break;
    }
    case EncodingSystem::HEXADECIMAL:{
        this->tool->countCharInHexadecimal(text, &count);
        break;
    }
    default:{
        return 0;
    }
    }
    return count;
}

QStringList MainWindow::getIConvEncodingList(){
    QStringList res;
    QStringList knownEncodings = {
        "UTF-8", "UTF-16", "UTF-16LE", "UTF-16BE", "GBK", "GB2312", "BIG5", "Shift_JIS",
        "ISO-8859-1", "ISO-8859-15", "KOI8-R", "Windows-1252", "Windows-936"
    };
    for(auto e:knownEncodings){
        iconv_t cd = iconv_open("UTF-8", e.toUtf8().constData());
        if(cd != (iconv_t)-1){
            res.append(e);
            iconv_close(cd);
        }
    }
    return res;
}

void MainWindow::rawBytesFormat(QByteArray& rawData, EncodingSystem ns, const QString& charSet, QString& outStr) {
    switch(ns){
    case EncodingSystem::STRING:{
        // 将rawData编码为目标字符
        // 初始化 iconv: 从 fromEncoding 转为 UTF-16LE（Qt 内部编码）
        iconv_t cd = iconv_open("UTF-16LE", charSet.toUtf8().constData());
        if (cd == (iconv_t)-1) {
            return;
        }

        // 准备输入缓冲区
        size_t inBytesLeft = rawData.size();
        const char *inBuf = rawData.constData();

        // 预分配输出缓冲区（UTF-16LE 至少 2 字节每字符，可能需要更多）
        size_t outBufSize = inBytesLeft * 4;
        QByteArray outData(outBufSize, 0);
        char *outBuf = outData.data();
        size_t outBytesLeft = outBufSize;

        char *inPtr = const_cast<char *>(inBuf);
        char *outPtr = outBuf;

        size_t result = iconv(cd, &inPtr, &inBytesLeft, &outPtr, &outBytesLeft);
        if (result == (size_t)-1) {
            iconv_close(cd);
            return;
        }

        iconv_close(cd);

        // 计算 UTF-16 字符数
        size_t utf16ByteCount = outBufSize - outBytesLeft;
        size_t utf16CharCount = utf16ByteCount / 2;

        // 构造 QString（UTF-16 小端 → QString）
        const char16_t *utf16 = reinterpret_cast<const char16_t *>(outData.constData());
        outStr = QString::fromUtf16(utf16, utf16CharCount);

        return;
    }
    case EncodingSystem::HEXADECIMAL:{
        return;
    }
    default:
        return;
    }
}

MainWindow::~MainWindow() {}
