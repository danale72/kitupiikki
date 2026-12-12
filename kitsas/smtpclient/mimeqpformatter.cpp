#include "mimeqpformatter.h"

#include <span>

MimeQPFormatter::MimeQPFormatter(QIODevice* outDevice)
    : MimeContentFormatter(outDevice)
{
}

qint64 MimeQPFormatter::writeData(const char* data, qint64 maxLength)
{
    const std::span<const char> buf(data, static_cast<size_t>(maxLength));
    int chars = 0;
    size_t start = 0;
    for (size_t i = 0; i < buf.size(); ++i) {
        chars++;
        if (buf[i] == '\n') {
            const auto chunk = buf.subspan(start, static_cast<size_t>(chars));
            output->write(chunk.data(), static_cast<qint64>(chunk.size()));
            start = i + 1;
            chars = 0;
        } else if ((chars > lineLength - 3) && (buf[i] == '=')) {
            const auto chunk = buf.subspan(start, static_cast<size_t>(chars - 1));
            output->write(chunk.data(), static_cast<qint64>(chunk.size()));
            output->write("=\r\n=");
            start = i + 1;
            chars = 0;
        } else if (chars == lineLength - 1) {
            const auto chunk = buf.subspan(start, static_cast<size_t>(chars));
            output->write(chunk.data(), static_cast<qint64>(chunk.size()));
            output->write("=\r\n");
            start = i + 1;
            chars = 0;
        }
    }
    const auto tail = buf.subspan(start, static_cast<size_t>(chars));
    output->write(tail.data(), static_cast<qint64>(tail.size()));
    return maxLength;
}
