/*
   Copyright (C) 2019 Arto Hyvättinen

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program. If not, see <http://www.gnu.org/licenses/>.
*/
#include "sqliteroute.h"
#include <QJsonDocument>
#include <QSqlRecord>
#include <QDebug>
#include <QSqlError>
#include <QSet>
#include <QMap>
#include <QVector>
#include <QStringList>

#include "model/euro.h"

QString SQLiteRoute::kysymysmerkkiLista(qsizetype maara)
{
    if (maara < 1)
        return QString();
    QStringList paikat;
    paikat.reserve(maara);
    for (auto i = maara - maara; i < maara; ++i)
        paikat << QStringLiteral("?");
    return paikat.join(QLatin1Char(','));
}

void SQLiteRoute::sidoArvot(QSqlQuery& kysely, const QList<int>& arvot)
{
    for (int arvo : arvot)
        kysely.addBindValue(arvo);
}

void SQLiteRoute::sidoArvot(QSqlQuery& kysely, const QSet<int>& arvot)
{
    sidoArvot(kysely, idLista(arvot));
}

QList<int> SQLiteRoute::idLista(const QSet<int>& arvot)
{
    return QList<int>(arvot.constBegin(), arvot.constEnd());
}

SQLiteRoute::SQLiteRoute(SqlModel* model, const QString& polku)
    : model_(model)
    , polku_(polku)
{
}

SQLiteRoute::~SQLiteRoute()
{
}

QVariant SQLiteRoute::route(SQLiteKysely* kysely, const QVariant& data)
{
    QString loppu = kysely->polku().mid(polku().length());

    if (loppu.startsWith(QChar('/')))
        loppu = loppu.mid(1);

    QVariant paluu;
    urlKysely_ = kysely->urlKysely();

    switch (kysely->metodi()) {
    case KpKysely::GET:
        return get(loppu, kysely->urlKysely());
    case KpKysely::POST:
        return post(loppu, data);
    case KpKysely::PUT:
        return put(loppu, data);
    case KpKysely::PATCH:
        return patch(loppu, data);
    case KpKysely::DELETE:
        return doDelete(loppu);
    }
    throw SQLiteVirhe("Tuntematon metodi", 405);
}

QPair<const QVariant, int> SQLiteRoute::byteArray(SQLiteKysely* /*reititettavaKysely*/, const QByteArray& /*ba*/, const QMap<QString, QString>& /*meta*/)
{
    return qMakePair<const QVariant, int>(QVariant(), 0);
}

QVariant SQLiteRoute::get(const QString& polku, const QUrlQuery& /*urlquery*/)
{
    qWarning() << "* Ei reititetty: GET " << polku;
    return QVariant();
}

QVariant SQLiteRoute::put(const QString& /*polku*/, const QVariant& /*data*/)
{
    return QVariant();
}

QVariant SQLiteRoute::post(const QString& /*polku*/, const QVariant& /*data*/)
{
    return QVariant();
}

QVariant SQLiteRoute::patch(const QString& /*polku*/, const QVariant& /*data*/)
{
    return QVariant();
}

QVariant SQLiteRoute::doDelete(const QString& /*polku*/)
{
    return QVariant();
}

bool SQLiteRoute::onTyhja(const QVariant& arvo)
{
    // Sama tulos kuin arvo.toString().isEmpty() || arvo.toString() == "0",
    // mutta lukuja ei muuteta merkkijonoiksi
    if (arvo.isNull())
        return true;
    switch (arvo.typeId()) {
    case QMetaType::Int:
    case QMetaType::LongLong:
    case QMetaType::UInt:
    case QMetaType::ULongLong:
        return arvo.toLongLong() == 0;
    case QMetaType::Double:
        return arvo.toDouble() == 0.0;
    case QMetaType::QString: {
        const QString teksti = arvo.toString();
        return teksti.isEmpty() || teksti == QLatin1String("0");
    }
    default: {
        const QString teksti = arvo.toString();
        return teksti.isEmpty() || teksti == QLatin1String("0");
    }
    }
}

QVariantList SQLiteRoute::resultList(QSqlQuery& kysely)
{
    if (kysely.lastError().type() != QSqlError::NoError) {
        qWarning() << " *SQLVIRHE* "
                   << kysely.lastError().text()
                   << kysely.lastQuery();
    }

    // Sarakkeiden käsittely päätellään kerran kyselyä kohden eikä joka rivillä
    enum Laji { Tavallinen,
        Ryhma,
        Sentit,
        AlvProsentti,
        Json };
    struct Sarake {
        // MSVC: function-local enumerators are not visible in default member initializers.
        Laji laji = Laji::Tavallinen;
        QString nimi; // Ryhma: ryhmän nimi, Sentit: kenttä ilman snt-päätettä
        QString alakentta;
    };

    const QSqlRecord tietue = kysely.record();
    QVector<Sarake> sarakkeet(tietue.count());
    int jsonSarake = -1;
    for (int i = 0; i < tietue.count(); i++) {
        const QString kenttanimi = tietue.fieldName(i);
        Sarake& sarake = sarakkeet[i];
        // Jos kenttänimi esim. era_id, tulee era.id
        const auto viivanpaikka = kenttanimi.indexOf(QChar('_'));
        if (viivanpaikka >= 0) {
            sarake.laji = Ryhma;
            sarake.nimi = kenttanimi.left(viivanpaikka);
            sarake.alakentta = kenttanimi.mid(viivanpaikka + 1);
        } else if (kenttanimi.endsWith("snt")) {
            sarake.laji = Sentit;
            sarake.nimi = kenttanimi.left(kenttanimi.length() - 3);
        } else if (kenttanimi == "alvprosentti") {
            sarake.laji = AlvProsentti;
        } else if (kenttanimi == "json") {
            sarake.laji = Json;
            jsonSarake = i;
        } else {
            sarake.nimi = kenttanimi;
        }
    }

    QVariantList lista;
    while (kysely.next()) {
        // Sijoitetaan ensin json-kenttä
        QVariantMap map;
        if (jsonSarake >= 0) {
            const QVariant json = kysely.value(jsonSarake);
            if (!json.isNull())
                map = QJsonDocument::fromJson(json.toString().toUtf8()).toVariant().toMap();
        }

        for (int i = 0; i < sarakkeet.count(); i++) {
            const Sarake& sarake = sarakkeet.at(i);
            if (sarake.laji == Json)
                continue;
            const QVariant arvo = kysely.value(i);
            if (onTyhja(arvo))
                continue; // Ei tyhjiä kenttiä

            switch (sarake.laji) {
            case Ryhma: {
                QVariantMap rmap = map.value(sarake.nimi, QVariantMap()).toMap();
                rmap.insert(sarake.alakentta, arvo);
                map.insert(sarake.nimi, rmap);
                break;
            }
            case Sentit:
                map.insert(sarake.nimi, Euro(arvo.toLongLong()).toString());
                break;
            case AlvProsentti:
                map.insert("alvprosentti", QString::number(arvo.toDouble(), 'f', 2));
                break;
            case Tavallinen:
                map.insert(sarake.nimi, arvo);
                break;
            case Json:
                break;
            }
        }
        lista.append(map);
    }
    return lista;
}

QVariantMap SQLiteRoute::resultMap(QSqlQuery& kysely)
{
    // Kyselyssä voi olla vain yksi rivi
    QVariantList lista = resultList(kysely);
    if (lista.isEmpty())
        return QVariantMap();
    else
        return lista.first().toMap();
}

QString SQLiteRoute::mapToJson(const QVariantMap& map)
{
    // Must return QString, not QByteArray: Qt's QPSQL driver binds QByteArray
    // parameters as Postgres bytea (hex-escaped), which corrupts/rejects json(b) columns.
    return QString::fromUtf8(QJsonDocument::fromVariant(map).toJson(QJsonDocument::Compact));
}

void SQLiteRoute::kirjoitaTapahtumana(const std::function<bool()>& kirjoitukset)
{
    QSqlDatabase tietokanta = db();
    if (!tietokanta.transaction()) {
        kirjoitukset();
        return;
    }
    if (kirjoitukset() && tietokanta.commit())
        return;
    tietokanta.rollback();
    kirjoitukset();
}

QSqlDatabase SQLiteRoute::db()
{
    return model_->tietokanta();
}

void SQLiteRoute::taydennaEratJaMerkkaukset(QVariantList& vientilista)
{
    // Kerätään ensin tarvittavat viennin ja erän id:t, jotta erä- ja merkkaustiedot
    // voidaan hakea yhdellä kyselyllä riviä kohti sen sijaan, että jokaiselle
    // viennille tehtäisiin omat kyselynsä (kallista etäkäytössä olevalla tietokannalla).
    QSet<int> vientiIdt;
    QSet<int> eraIdt;
    for (const QVariant& v : vientilista) {
        QVariantMap map = v.toMap();
        int id = map.value("id").toInt();
        if (id)
            vientiIdt.insert(id);
        if (map.contains("era")) {
            int eraid = map.value("era").toMap().value("id").toInt();
            if (eraid)
                eraIdt.insert(eraid);
        }
    }

    QSqlQuery kysely(db());

    QMap<int, QVariantMap> eratiedot;
    QMap<int, qlonglong> eraDebetit;
    QMap<int, qlonglong> eraKreditit;

    if (!eraIdt.isEmpty()) {
        const QList<int> eraLista = idLista(eraIdt);
        const QString idehto = kysymysmerkkiLista(eraLista.count());

        kysely.prepare(QStringLiteral("SELECT Vienti.id as id, Tosite.tunniste as tunniste, Tosite.sarja as sarja, Tosite.pvm as pvm, Tosite.tyyppi as tositetyyppi "
                                      "FROM Vienti JOIN Tosite ON Vienti.tosite=Tosite.id "
                                      "WHERE Vienti.id IN (%1)")
                           .arg(idehto));
        sidoArvot(kysely, eraLista);
        kysely.exec();
        for (const QVariant& v : resultList(kysely)) {
            QVariantMap m = v.toMap();
            eratiedot.insert(m.value("id").toInt(), m);
        }

        kysely.prepare(QStringLiteral("SELECT eraid, SUM(debetsnt) as debetit, SUM(kreditsnt) as kreditit "
                                      "FROM Vienti JOIN Tosite ON Vienti.tosite=Tosite.id "
                                      "WHERE eraid IN (%1) AND Tosite.tila >= 100 "
                                      "GROUP BY eraid")
                           .arg(idehto));
        sidoArvot(kysely, eraLista);
        kysely.exec();
        while (kysely.next()) {
            int eraid = kysely.value(0).toInt();
            eraDebetit.insert(eraid, kysely.value(1).toLongLong());
            eraKreditit.insert(eraid, kysely.value(2).toLongLong());
        }
    }

    QMap<int, QVariantList> merkkaukset;
    if (!vientiIdt.isEmpty()) {
        const QList<int> vientiLista = idLista(vientiIdt);
        kysely.prepare(QStringLiteral("SELECT vienti, kohdennus FROM Merkkaus WHERE vienti IN (%1)")
                           .arg(kysymysmerkkiLista(vientiLista.count())));
        sidoArvot(kysely, vientiLista);
        kysely.exec();
        while (kysely.next())
            merkkaukset[kysely.value(0).toInt()].append(kysely.value(1).toInt());
    }

    for (int i = 0; i < vientilista.count(); i++) {
        QVariantMap map = vientilista.at(i).toMap();

        if (map.contains("era")) {
            int eraid = map.value("era").toMap().value("id").toInt();
            if (eraid) {
                if (!eratiedot.contains(eraid)) {
                    map.remove("era");
                } else {
                    QVariantMap eramap = eratiedot.value(eraid);
                    // Saldo lisätään vain, jos SUM-kysely todella löysi rivin (eli erällä on
                    // vähintään yksi kirjanpidossa oleva vienti) - muuten esim. vasta avatun
                    // luonnoserän puuttuva saldo näkyisi virheellisesti nollasaldona (maksettuna).
                    if (eraDebetit.contains(eraid))
                        eramap.insert("saldo", static_cast<double>(eraDebetit.value(eraid, 0) - eraKreditit.value(eraid, 0)) / 100.0);
                    map.insert("era", eramap);
                }
            }
        }

        const QVariantList& rivinMerkkaukset = merkkaukset.value(map.value("id").toInt());
        if (rivinMerkkaukset.count())
            map.insert("merkkaukset", rivinMerkkaukset);

        vientilista[i] = map;
    }
}
