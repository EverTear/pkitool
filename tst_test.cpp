#include <gmock/gmock-matchers.h>
#include <gtest/gtest.h>
#include "tool.h"

using namespace testing;

TEST(convert, CFormatArrayToBytes)
{
    Tool tool;
    QByteArray outBytes;
    QString text = "{0x48, 255, \n"
    "0b01101011, 0B11001001, 015\n"
    "0X65, }";
    QByteArray expectedBytes = QByteArray::fromHex("48ff6bc90D65");

    int result = tool.CFormatArrayToBytes(text, outBytes);

    EXPECT_EQ(result, 0);
    ASSERT_THAT(outBytes.size(), Gt(0));
    EXPECT_EQ(outBytes, expectedBytes);
}

TEST(convert, QStringToBytes){
    Tool tool;
    QByteArray outBytes;
    QString text = "Hello, world!";
    QByteArray expectedBytes = QByteArray::fromHex("48656c6c6f2c20776f726c6421");

    int result = tool.QStringToBytes(text, "UTF-8", outBytes);

    EXPECT_EQ(result, 0);
    ASSERT_THAT(outBytes.size(), Gt(0));
    EXPECT_EQ(outBytes, expectedBytes);
}

TEST(convert, BytesToQString){
    Tool tool;
    QByteArray bytes = QByteArray::fromHex("62006f006e006a006f0075007200");
    QString expectString = "bonjour";
    QString outText;

    int result = tool.bytesToQString(bytes, "UTF-16LE", outText);

    EXPECT_EQ(result, 0);
    EXPECT_EQ(expectString, outText);
}

TEST(convert, BytesToCFormatString){
    Tool tool;
    QByteArray bytes = QByteArray::fromHex("48656c6c6f2c20776f726c6421");
    // QString expectedText = "{0x48, 0x65, 0x6C, 0x6C, 0x6F, 0x2C, 0x20, 0x77, 0x6F, 0x72, 0x6C, 0x64, 0x21}";
    QString outText;

    int result = tool.bytesToCFormatArray(bytes, true, true, CArrayFormatStyle::Bin, 8, outText);

    EXPECT_EQ(result, 0);
    std::cout << outText.toStdString() << std::endl;
    // EXPECT_EQ(outText, expectedText);
}

TEST(count, CountCharInString){
    Tool tool;
    QString text = "Hello, world!";
    int expectedCount = 13;
    unsigned int count = 0;
    int res;

    res = tool.countCharInString(text, "UTF-8", false, &count);

    EXPECT_EQ(res, 0);
    EXPECT_EQ(count, expectedCount);
}

TEST(count, CountCharInCharacter){
    Tool tool;
    QString text = "Hello, world!";
    unsigned int count = 0;
    int res;

    res = tool.countCharInCharacter(text, false, &count);

    EXPECT_EQ(res, 0);
    EXPECT_EQ(count, 13);
}
