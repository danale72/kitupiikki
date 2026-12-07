#include "aloitusinfot.h"
#include <utility>

AloitusInfot::AloitusInfot()
{
}

QString AloitusInfot::toHtml() const
{
    QString txt;
    for (const auto& info : std::as_const(infot_)) {
        txt.append(info.toHtml());
    }
    return txt;
}

void AloitusInfot::info(const QString& luokka, const QString& otsikko, const QString& teksti, const QString& linkki, const QString kuva, const QString ohjelinkki, const QString& id)
{
    infot_.append(AloitusInfo(luokka, otsikko, teksti, linkki, kuva, ohjelinkki, id));
}

void AloitusInfot::clear()
{
    infot_.clear();
}

void AloitusInfot::poistaNotify(const QString& notifyId)
{
    for (int i = 0; i < infot_.count(); i++) {
        if (infot_.at(i).notifyId() == notifyId) {
            infot_.removeAt(i);
            return;
        }
    }
}

void AloitusInfot::asetaInfot(const QVariantList& data)
{
    infot_.clear();
    for (const auto& item : data) {
        infot_.append(AloitusInfo(item.toMap()));
    }
}
