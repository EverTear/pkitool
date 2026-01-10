#ifndef TOOL_H
#define TOOL_H

#include "com_enum.h"

#include <QString>
#include <QByteArray>

class Tool
{
public:
    Tool();

    int QStringToBytes(const QString& text, const QString& charSet, QByteArray& outBytes);
    int bytesToQString(const QByteArray& bytes, const QString& charSet, QString& outText);
    
    int CFormatArrayToBytes(const QString& text, QByteArray& outBytes);
    int bytesToCFormatArray(const QByteArray& bytes, bool addBraces, bool withIndent, CArrayFormatStyle style, int lineLen, QString& outText);

    int hexQStringToBytes(const QString& text, QByteArray& outBytes);
    int bytesToHexQString(const QByteArray& bytes, bool addBraces, bool with0xPrefix, int lineLen, QString& outText);

    int DecQStringToBytes(const QString& text, QByteArray& outBytes);
    int bytesToDecQString(const QByteArray& bytes, bool addBraces, int lineLen, QString& outText);

    int OctQStringToBytes(const QString& text, QByteArray& outBytes);
    int bytesToOctQString(const QByteArray& bytes, bool addBraces, int lineLen, QString& outText);

    int BinQStringToBytes(const QString& text, QByteArray& outBytes);
    int bytesToBinQString(const QByteArray& bytes, bool addBraces, int lineLen, QString& outText);

    int Base64QStringToBytes(const QString& text, QByteArray::Base64Options options, QByteArray& outBytes);
    int bytesToBase64QString(const QByteArray& bytes, QByteArray::Base64Options options, int lineLen, QString& outText);

    int fileToQString(const QString& filePath, const QString& fromEncoding, QString& outText);

    int fileToBytes(const QString& filePath, const QString& fromEncoding, QByteArray& outBytes);
    
    int QStringToFile(const QString& text, const QString& toEncoding, const QString& filePath);

    int countCharInString(const QString& text, const QString& charSet, bool ignoreInvisible, unsigned int* count = nullptr);
    int countCharInCFormatArray(const QString& text, unsigned int* count);
    int countCharInCharacter(const QString& text, bool ignoreInvisible, unsigned int* count);
    int countCharInHexadecimal(const QString& text, unsigned int* count);
    
};

#endif // TOOL_H
