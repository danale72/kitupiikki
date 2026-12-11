#include "mimebase64formatter.h"

#include <span>

MimeBase64Formatter::MimeBase64Formatter(QIODevice* out)
    : MimeContentFormatter(out)
{
}

qint64 MimeBase64Formatter::writeData(const char* data, qint64 maxLength)
{
    const std::span<const char> buf(data, static_cast<size_t>(maxLength));
    const auto lineLen = static_cast<size_t>(lineLength);
    qint64 lines = (maxLength - 1) / lineLength + 1;
    size_t offset = 0;
    for (qint64 i = 1; i < lines; ++i) {
        const auto chunk = buf.subspan(offset, lineLen);
        output->write(chunk.data(), static_cast<qint64>(chunk.size()));
        output->write("\r\n");
        offset += lineLen;
    }
    const auto tail = buf.subspan(offset);
    output->write(tail.data(), static_cast<qint64>(tail.size()));
    output->write("\r\n");
    return maxLength;
}
