#include "tool.h"
#include "errnum.h"
#include <iconv.h>
#include <QFile>
#include <QDebug>

Tool::Tool() {}

inline static int hexCharToValue(QChar c) {
    ushort uc = c.unicode();
    if (uc >= '0' && uc <= '9') return uc - '0';
    if (uc >= 'A' && uc <= 'F') return uc - 'A' + 10;
    if (uc >= 'a' && uc <= 'f') return uc - 'a' + 10;
    return -1;
}

int Tool::hexQStringToBytes(const QString& text, QByteArray& outBytes){
    unsigned int i = 0;
    QChar c;
    QChar nc;

    while(i < text.length()){
        c = text[i];
        nc = (i + 1 < text.length()) ? text[i + 1] : QChar();
        int cVal = hexCharToValue(c);
        int ncVal = hexCharToValue(nc);
        if(cVal != -1){
            if(ncVal != -1){
                i += 2;  // 两个字符构成一个字节
                outBytes.append(static_cast<char>(cVal * 16 + ncVal));
            }else if(c == '0' && (nc == 'x' || nc == 'X')){
                i += 2;  // 跳过 "0x" 或 "0X"
                if(i < text.length()){
                    c = text[i];
                    nc = (i + 1 < text.length()) ? text[i + 1] : QChar();
                    cVal = hexCharToValue(c);
                    ncVal = hexCharToValue(nc);
                    if(cVal != -1){
                        if(nc == '0'){
                            if(i + 2 < text.length() && (text[i + 2] == 'x' || text[i + 2] == 'X')){
                                i++;
                                outBytes.append(static_cast<char>(cVal));
                            }
                        }else if(ncVal != -1){
                            i += 2;  // 两个字符构成一个字节
                            outBytes.append(static_cast<char>(cVal * 16 + ncVal));
                        }else{
                            outBytes.append(static_cast<char>(cVal));
                            i++;
                        }
                    }
                }
            }else{
                i++;
                outBytes.append(static_cast<char>(cVal));
            }
        }else{
            i++;
        }
    }
    return 0;
}

int Tool::DecQStringToBytes(const QString& text, QByteArray& outBytes) {
    unsigned int i = 0;
    while (i < text.size()) {
        // Skip any non-digit characters (spaces, commas, newlines, braces, etc.)
        if (!text[i].isDigit()) {
            i++;
            continue;
        }

        // Collect consecutive digits
        unsigned int j = i;
        QString decStr;
        while (j < text.size() && text[j].isDigit()) {
            decStr.append(text[j]);
            j++;
        }

        bool ok = false;
        int value = decStr.toInt(&ok, 10);
        if (!ok || value < 0 || value > 255) {
            return 1; // invalid numeric value
        }
        outBytes.append(static_cast<char>(value));
        i = j;
    }
    return 0;
}

int Tool::OctQStringToBytes(const QString& text, QByteArray& outBytes) {
    unsigned int i = 0;
    while (i < text.size()) {
        // Skip any characters that are not valid octal digits (0-7)
        QChar ch = text[i];
        if (ch < '0' || ch > '7') {
            i++;
            continue;
        }

        // Collect consecutive octal digits
        unsigned int j = i;
        QString octStr;
        while (j < text.size()) {
            QChar c = text[j];
            if (c >= '0' && c <= '7') {
                octStr.append(c);
                j++;
            } else {
                break;
            }
        }

        bool ok = false;
        int value = octStr.toInt(&ok, 8);
        if (!ok || value < 0 || value > 255) {
            return 1; // invalid numeric value
        }
        outBytes.append(static_cast<char>(value));
        i = j;
    }
    return 0;
}

int Tool::BinQStringToBytes(const QString& text, QByteArray& outBytes) {
    unsigned int i = 0;
    while (i < text.size()) {
        // Skip any characters that are not binary digits (0 or 1)
        QChar ch = text[i];
        if (ch != '0' && ch != '1') {
            i++;
            continue;
        }

        // Collect consecutive binary digits
        unsigned int j = i;
        QString binStr;
        while (j < text.size()) {
            QChar c = text[j];
            if (c == '0' || c == '1') {
                binStr.append(c);
                j++;
            } else {
                break;
            }
        }

        bool ok = false;
        int value = binStr.toInt(&ok, 2);
        if (!ok || value < 0 || value > 255) {
            return 1; // invalid numeric value
        }
        outBytes.append(static_cast<char>(value));
        i = j;
    }
    return 0;
}

int Tool::bytesToHexQString(const QByteArray& bytes, bool addBraces, bool with0xPrefix, int lineLen, QString& outText){
    QString result;
    for(int i = 0; i < bytes.size(); ++i){
        unsigned char byte = static_cast<unsigned char>(bytes[i]);
        if(with0xPrefix){
            result.append("0x");
        }
        result.append(QString("%1").arg(byte, 2, 16, QChar('0')).toUpper());
        if(addBraces){
            result.append(" ");
        }
        if(lineLen > 0 && ((i + 1) % lineLen == 0)){
            result.append("\n");
        }
    }
    outText = result;
    return 0;
}

int Tool::bytesToDecQString(const QByteArray& bytes, bool addBraces, int lineLen, QString& outText){
    QString result;
    for(int i = 0; i < bytes.size(); ++i){
        unsigned char byte = static_cast<unsigned char>(bytes[i]);
        result.append(QString::number(byte));
        if(addBraces){
            result.append(" ");
        }
        if(lineLen > 0 && ((i + 1) % lineLen == 0)){
            result.append("\n");
        }
    }
    outText = result;
    return 0;
}

int Tool::bytesToOctQString(const QByteArray& bytes, bool addBraces, int lineLen, QString& outText){
    QString result;
    for(int i = 0; i < bytes.size(); ++i){
        unsigned char byte = static_cast<unsigned char>(bytes[i]);
        result.append(QString("%1").arg(byte, 3, 8, QChar('0')));
        if(addBraces){
            result.append(" ");
        }
        if(lineLen > 0 && ((i + 1) % lineLen == 0)){
            result.append("\n");
        }
    }
    outText = result;
    return 0;
}

int Tool::bytesToBinQString(const QByteArray& bytes, bool addBraces, int lineLen, QString& outText){
    QString result;
    for(int i = 0; i < bytes.size(); ++i){
        unsigned char byte = static_cast<unsigned char>(bytes[i]);
        result.append(QString("%1").arg(byte, 8, 2, QChar('0')));
        if(addBraces){
            result.append(" ");
        }
        if(lineLen > 0 && ((i + 1) % lineLen == 0)){
            result.append("\n");
        }
    }
    outText = result;
    return 0;
}

int Tool::bytesToBase64QString(const QByteArray& bytes, QByteArray::Base64Options options, int lineLen, QString& outText){
    // Use Qt's toBase64 to get the encoded bytes with given options
    QByteArray encoded = bytes.toBase64(options);
    QString result = QString::fromUtf8(encoded);

    // If lineLen > 0, insert line breaks every lineLen characters
    if(lineLen > 0){
        QStringList parts;
        for(int i = 0; i < result.length(); i += lineLen){
            parts.append(result.mid(i, lineLen));
        }
        result = parts.join('\n');
    }

    outText = result;
    return 0;
}

int Tool::Base64QStringToBytes(const QString& text, QByteArray::Base64Options options, QByteArray& outBytes){
    // Remove whitespace characters from the input so that line breaks/spaces are ignored
    QByteArray input = text.toUtf8();
    QByteArray filtered;
    filtered.reserve(input.size());
    for (char c : input) {
        unsigned char uc = static_cast<unsigned char>(c);
        if (uc == '\r' || uc == '\n' || uc == '\t' || uc == ' ') {
            continue;
        }
        filtered.append(c);
    }

    QByteArray decoded = QByteArray::fromBase64(filtered, options);

    // If decoding failed, Qt returns an empty QByteArray; treat non-empty input -> failure
    if (decoded.isEmpty() && !filtered.isEmpty()) {
        return CONVERT_FAILED;
    }

    outBytes = decoded;
    return 0;
}

int Tool::QStringToBytes(const QString& text, const QString& charSet, QByteArray& outBytes) {
    // 获取 UTF-16LE 字节数据
    const ushort* utf16 = text.utf16();
    int utf16Length = text.size() * sizeof(ushort); // 每个 QChar 是 ushort，占 2 字节

    QByteArray inData(reinterpret_cast<const char*>(utf16), utf16Length);
    const char* inBuf = inData.constData();
    size_t inBytesLeft = inData.size();

    // 创建 iconv 转换器：从 UTF-16LE 到目标编码
    // qDebug() << "Converting text to encoding:" << charSet;
    // printf("convert to %s\n", charSet.toUtf8().constData());
    // fflush(stdout);
    iconv_t cd = iconv_open(charSet.toUtf8().constData(), "UTF-16LE");
    if (cd == (iconv_t)-1) {
        return 1;
    }

    // 输出缓冲区
    size_t outBytesLeft = inBytesLeft * 4;
    QByteArray outBuffer(outBytesLeft, 0);
    char* outBuf = outBuffer.data();

    // 转换
    const char* inPtr = inBuf;
    size_t result = iconv(cd, const_cast<char**>(&inPtr), &inBytesLeft, &outBuf, &outBytesLeft);

    // 打印转换后的字节
    // for(size_t i = 0; i < outBuffer.size() - outBytesLeft; ++i) {
    //     qDebug() << QString("Byte %1: 0x%2").arg(i).arg(static_cast<unsigned char>(outBuffer[i]), 2, 16, QChar('0'));
    // }
    // qDebug() << "Total bytes after conversion:" << (outBuffer.size() - outBytesLeft);

    iconv_close(cd);

    if (result == (size_t)-1) {
        return CONVERT_FAILED;
    }

    outBytes = outBuffer.left(outBuffer.size() - outBytesLeft);
    return 0;
}

int Tool::bytesToQString(const QByteArray& bytes, const QString& charSet, QString& outText){
    // 创建 iconv 转换器：从目标编码到 UTF-16LE
    iconv_t cd = iconv_open("UTF-16LE", charSet.toUtf8().constData());
    if (cd == (iconv_t)-1) {
        return 1;
    }
    size_t inBytesLeft = bytes.size();
    const char *inBuf = bytes.constData();
    char *inPtr = const_cast<char*>(inBuf);

    // 输出缓冲区
    size_t outBytesLeft = inBytesLeft * 2;
    QByteArray outBuffer(outBytesLeft, 0);
    char* outBuf = outBuffer.data();
    char* outPtr = outBuf;

    // 转换
    size_t result = iconv(cd, &inPtr, &inBytesLeft, &outPtr, &outBytesLeft);

    iconv_close(cd);

    if (result == (size_t)-1) {
        return CONVERT_FAILED;
    }

    outText = QString::fromUtf16(reinterpret_cast<const char16_t*>(outBuffer.constData()), (outBuffer.size() - outBytesLeft) / 2);
    return 0;
}

int Tool::CFormatArrayToBytes(const QString& text, QByteArray& outBytes) {
    // 解析 C 风格数组字符串
    unsigned int i = 0;
    QChar c;
    while(i < text.size()){
        c = text[i];
        if(c == '0'){
            if(i + 1 < text.size() && (text[i + 1] == 'x' || text[i + 1] == 'X')){
                // 十六进制
                unsigned int j = i + 2;
                QString hexStr;
                while(j < text.size() && ((text[j] >= '0' && text[j] <= '9') || (text[j] >= 'a' && text[j] <= 'f') || (text[j] >= 'A' && text[j] <= 'F'))){
                    hexStr.append(text[j]);
                    j++;
                }
                bool ok;
                int value = hexStr.toInt(&ok, 16);
                if(ok && value >= 0 && value <= 255){
                    outBytes.append(static_cast<char>(value));
                    i = j;
                    continue;
                } else {
                    return 1; // 无效值
                }
            }
            else if(i + 1 < text.size() && (text[i + 1] == 'b' || text[i + 1] == 'B')){
                // 二进制
                unsigned int j = i + 2;
                QString binStr;
                while(j < text.size() && (text[j] == '0' || text[j] == '1')){
                    binStr.append(text[j]);
                    j++;
                }
                bool ok;
                int value = binStr.toInt(&ok, 2);
                if(ok && value >= 0 && value <= 255){
                    outBytes.append(static_cast<char>(value));
                    i = j;
                    continue;
                } else {
                    return 1; // 无效值
                }
            } else {
                // 八进制
                int j = i + 1;
                QString octStr;
                while(j < text.size() && (text[j] >= '0' && text[j] <= '7')){
                    octStr.append(text[j]);
                    j++;
                }
                bool ok;
                int value = octStr.toInt(&ok, 8);
                if(ok && value >= 0 && value <= 255){
                    outBytes.append(static_cast<char>(value));
                    i = j;
                    continue;
                } else {
                    return 1; // 无效值
                }
            }
        } else if(c >= '1' && c <= '9'){
            // 十进制
            int j = i;
            QString decStr;
            while(j < text.size() && (text[j] >= '0' && text[j] <= '9')){
                decStr.append(text[j]);
                j++;
            }
            bool ok;
            int value = decStr.toInt(&ok, 10);
            if(ok && value >= 0 && value <= 255){
                outBytes.append(static_cast<char>(value));
                i = j;
                continue;
            } else {
                return 1; // 无效值
            }
        }
        else{
            i += 1;
        }
    }
    

    return 0;
}

int Tool::bytesToCFormatArray(const QByteArray& bytes, bool addBraces, bool withIndent, CArrayFormatStyle style, int lineLen, QString& outText){
    QStringList parts;
    if (style == CArrayFormatStyle::Hex){
        // 风格1: 十六进制
        for(unsigned char byte : bytes){
            parts.append(QString("0x%1").arg(byte, 2, 16, QChar('0')));
        }
    }else if(style == CArrayFormatStyle::Dec){
        // 风格2: 十进制
        for(unsigned char byte : bytes){
            parts.append(QString::number(byte));
        }
    }else if(style == CArrayFormatStyle::Bin){
        // 风格3: 二进制
        for(unsigned char byte : bytes){
            parts.append(QString("0b%1").arg(byte, 8, 2, QChar('0')));
        }
    }

    QString splitChar;
    QString newLineChar;

    if(withIndent){
        outText = "{\n    ";
        newLineChar = "\n    ";
    }else{
        outText = "{";
        newLineChar = "\n";
    }

    if(addBraces){
        splitChar = ", ";
    }else{
        splitChar = ",";
    }

    for(int i = 0; i < parts.size(); ++i){
        outText += parts[i];
        if(i != parts.size() - 1){
            outText += splitChar;
        }
        if(lineLen > 0 && (i + 1) % lineLen == 0 && i != parts.size() - 1){
            outText += newLineChar;
        }
    }
    if(withIndent){
        outText += "\n";
    }
    outText += "}";
    return 0;
}

int Tool::fileToQString(const QString& filePath, const QString& fromEncoding, QString& outText){
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return 1;
    }
    QByteArray inputData = file.readAll();
    file.close();

    iconv_t cd = iconv_open("UTF-16LE", fromEncoding.toUtf8().constData());
    if (cd == (iconv_t)-1) {
        return 2;
    }

    size_t inBytesLeft = inputData.size();
    const char *inBuf = inputData.constData();

    size_t outBytesLeft = inBytesLeft * 4;
    QByteArray outData(outBytesLeft, 0);
    char *outBuf = outData.data();

    char *inPtr = const_cast<char *>(inBuf);
    char *outPtr = outBuf;

    size_t result = iconv(cd, &inPtr, &inBytesLeft, &outPtr, &outBytesLeft);
    iconv_close(cd);

    if (result == (size_t)-1) {
        return 2;
    }

    size_t utf16Size = outData.size() - outBytesLeft;
    outText = QString::fromUtf16(reinterpret_cast<const char16_t *>(outData.constData()), utf16Size / 2);

    return 0;
}

int Tool::fileToBytes(const QString& filePath, const QString& /*fromEncoding*/, QByteArray& outBytes) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return 1;
    }
    outBytes = file.readAll();
    file.close();
    return 0;
}

int Tool::QStringToFile(const QString& text, const QString& toEncoding, const QString& filePath) {
    QByteArray outBytes;
    int res = this->QStringToBytes(text, toEncoding, outBytes);
    if (res != 0) {
        return res;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        return 1;
    }

    qint64 written = file.write(outBytes);
    file.close();
    if (written != outBytes.size()) {
        return 1;
    }
    return 0;
}

int Tool::countCharInString(const QString& text, const QString& charSet, bool ignoreInvisible, unsigned int* count){
    int res;
    QString filtered;
    for(QChar ch : text){
        if(ignoreInvisible){
            if (!ch.isPrint()) continue; // 跳过不可打印
            if (ch.category() == QChar::Other_Format) continue; // 跳过格式控制
            if (ch.isSpace()) continue; // 跳过空白
        }
        filtered.append(ch);
    }
    
    QByteArray dummy;
    if((res = this->QStringToBytes(filtered, charSet, dummy)) != 0){
        return res;
    }

    if(count){
        *count = dummy.size();
    }

    return 0;
}

int Tool::countCharInCFormatArray(const QString& text, unsigned int* count){
    int res;

    QByteArray dummy;
    if((res = this->CFormatArrayToBytes(text, dummy)) != 0){
        return res;
    }

    if(count){
        *count = dummy.size();
    }

    return 0;
}

int Tool::countCharInCharacter(const QString& text, bool ignoreInvisible, unsigned int* count){
    unsigned int c = 0;
    
    for(QChar ch : text){
        if(ignoreInvisible){
            if (!ch.isPrint()) continue; // 跳过不可打印
            if (ch.category() == QChar::Other_Format) continue; // 跳过格式控制
            if (ch.isSpace()) continue; // 跳过空白
        }
        c++;
    }

    if(count){
        *count = c;
    }

    return 0;
}

int Tool::countCharInHexadecimal(const QString& text, unsigned int* count){
    int res;

    QByteArray dummy;
    if((res = this->hexQStringToBytes(text, dummy)) != 0){
        return res;
    }

    if(count){
        *count = dummy.size();
    }

    return 0;
}



// static int a[] = {
//     0x01,
//     0b1011,
//     255,
//     015,
//     0X32,
// };
