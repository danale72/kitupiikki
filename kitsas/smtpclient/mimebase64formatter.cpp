#include "mimebase64formatter.h"

MimeBase64Formatter::MimeBase64Formatter(QIODevice* out)
    : MimeContentFormatter(out)
{
}

qint64 MimeBase64Formatter::writeData(const char* data, qint64 maxLength)
{
    qint64 lines = (maxLength - 1) / lineLength + 1;
    for (qint64 i = 1; i < lines; ++i) {
        output->write(data, lineLength);
        output->write("\r\n");
        data += lineLength;
    }
    output->write(data, maxLength - (lines - 1) * lineLength);
    output->write("\r\n");
    return maxLength;
}
