#include "mimebytearrayattachment.h"

MimeByteArrayAttachment::MimeByteArrayAttachment(const QString& name, const QByteArray& attachmentContent)
    : MimePart()
{
    this->cType = "application/octet-stream";
    this->cEncoding = Base64;
    this->cName = name;
    this->content = attachmentContent;
}

MimeByteArrayAttachment::~MimeByteArrayAttachment() { }
