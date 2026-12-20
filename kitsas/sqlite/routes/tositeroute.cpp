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
#include "tositeroute.h"
#include "kumppanitroute.h"
#include "alvroute.h"

#include "kitsas.h"

#include "model/tosite.h"
#include "db/kirjanpito.h"
#include "db/tositetyyppimodel.h"

#include "laskutus/viitenumero.h"

#include <QJsonDocument>
#include <QDate>
#include <QSqlError>
#include <QDebug>
#include <QRegularExpression>
#include <QList>
#include <QPair>
#include <QMap>

TositeRoute::TositeRoute(SqlModel* model)
    : SQLiteRoute(model, "/tositteet")
{
}

QString TositeRoute::kysymys(const QUrlQuery& urlquery, QVariantList* arvot)
{
    QStringList ehdot;
    if (urlquery.hasQueryItem("luonnos"))
        ehdot.append(QString("( tosite.tila >= %1 and tosite.tila < %2 )").arg(Tosite::LUONNOS).arg(Tosite::KIRJANPIDOSSA));
    else if (urlquery.hasQueryItem("saapuneet"))
        ehdot.append(QString("( tosite.tila > %1 and tosite.tila < %2 )").arg(Tosite::MALLIPOHJA).arg(Tosite::LUONNOS));
    else if (urlquery.hasQueryItem("malli"))
        ehdot.append(QString("tosite.tila = %1").arg(Tosite::MALLIPOHJA));
    else if (urlquery.hasQueryItem("poistetut"))
        ehdot.append("tosite.tila = 0");
    else
        ehdot.append(QString("tosite.tila >= %1").arg(Tosite::KIRJANPIDOSSA));

    auto sido = [arvot](const QString& ehto, const QVariant& arvo) {
        if (arvot)
            arvot->append(arvo);
        return ehto;
    };
    auto sidoPvm = [&ehdot, arvot](const QString& ehto, const QString& arvo) {
        const QDate pvm = QDate::fromString(arvo, Qt::ISODate);
        if (pvm.isValid() && pvm.toString(Qt::ISODate) == arvo) {
            ehdot.append(ehto);
            if (arvot)
                arvot->append(pvm);
        } else {
            ehdot.append(QStringLiteral("1=0"));
        }
    };

    if (urlquery.hasQueryItem("alkupvm"))
        sidoPvm(QStringLiteral("tosite.pvm >= ?"), urlquery.queryItemValue("alkupvm"));
    if (urlquery.hasQueryItem("loppupvm"))
        sidoPvm(QStringLiteral("tosite.pvm <= ?"), urlquery.queryItemValue("loppupvm"));

    if (urlquery.hasQueryItem("pvm"))
        sidoPvm(QStringLiteral("tosite.pvm = ?"), urlquery.queryItemValue("pvm"));
    if (urlquery.hasQueryItem("kumppani"))
        ehdot.append(sido(QStringLiteral("kumppani = ?"), urlquery.queryItemValue("kumppani").toInt()));
    if (urlquery.hasQueryItem("tyyppi"))
        ehdot.append(sido(QStringLiteral("tosite.tyyppi = ?"), urlquery.queryItemValue("tyyppi").toInt()));
    if (urlquery.hasQueryItem("laskupvm"))
        sidoPvm(QStringLiteral("tosite.laskupvm = ?"), urlquery.queryItemValue("laskupvm"));
    if (urlquery.hasQueryItem("viite"))
        ehdot.append(sido(QStringLiteral("tosite.viite = ?"),
            urlquery.queryItemValue("viite").remove(QRegularExpression("\\W")).remove("^0+")));

    QString jarjestys = "pvm";
    if (urlquery.queryItemValue("jarjestys") == "tyyppi,tosite")
        jarjestys = "tyyppi,sarja,tunniste";
    else if (urlquery.queryItemValue("jarjestys") == "tosite")
        jarjestys = "sarja,tunniste";
    else if (urlquery.queryItemValue("jarjestys") == "tyyppi,pvm")
        jarjestys = "tyyppi,pvm";
    else if (urlquery.hasQueryItem("malli"))
        jarjestys = "otsikko";

    // Liitteiden määrä ja summa korreloivina alikyselyinä, jotta ne lasketaan vain
    // rajauksen tositteille eikä koko Liite- ja Vienti-taululle
    QString kysymys = "SELECT tosite.id AS id, tosite.pvm AS pvm, tyyppi, tila, tunniste, otsikko, kumppani.nimi as kumppani, "
                      "tosite.sarja as sarja, "
                      "(SELECT COUNT(*) FROM Liite WHERE Liite.tosite=tosite.id) AS liitteita, "
                      "(SELECT SUM(debetsnt) FROM Vienti WHERE Vienti.tosite=tosite.id) / 100.0 AS summa "
                      " FROM Tosite LEFT OUTER JOIN Kumppani on tosite.kumppani=kumppani.id  "
                      "WHERE ";
    kysymys.append(ehdot.join(" AND ") + QString(" ORDER BY ") + jarjestys);
    return kysymys;
}

QVariant TositeRoute::get(const QString& polku, const QUrlQuery& urlquery)
{
    if (polku.startsWith("loki/")) {
        // Yksittäisen lokirivin tilannekuva
        QSqlQuery kysely(db());
        kysely.prepare(QStringLiteral("SELECT data FROM Tositeloki WHERE id=?"));
        kysely.addBindValue(polku.mid(5).toInt());
        if (kysely.exec() && kysely.next())
            return QJsonDocument::fromJson(kysely.value(0).toString().toUtf8()).toVariant().toMap();
        return QVariantMap();
    }
    if (!polku.isEmpty())
        return hae(polku.toInt());
    else if (urlquery.hasQueryItem("vienti"))
        return hae(0 - urlquery.queryItemValue("vienti").toInt(), urlquery.hasQueryItem("vainviennit"));

    // Muuten tositteiden lista

    QVariantList arvot;
    QSqlQuery kysely(db());
    kysely.prepare(kysymys(urlquery, &arvot));
    for (const QVariant& arvo : arvot)
        kysely.addBindValue(arvo);
    kysely.exec();

    QVariantList tositteet = resultList(kysely);

    return tositteet;
}

QVariant TositeRoute::post(const QString& /*polku*/, const QVariant& data)
{
    const bool kokoTosite = urlKysely_.queryItemValue("palauta") == "tosite";
    return tallennusVastaus(lisaaTaiPaivita(data), kokoTosite);
}

QVariant TositeRoute::put(const QString& polku, const QVariant& data)
{
    const bool kokoTosite = urlKysely_.queryItemValue("palauta") == "tosite";
    return tallennusVastaus(lisaaTaiPaivita(data, polku.toInt()), kokoTosite);
}

QVariant TositeRoute::tallennusVastaus(int tositeId, bool kokoTosite)
{
    if (kokoTosite)
        return hae(tositeId);

    // Tallentaja tarvitsee yleensä vain tunnisteet; koko tositteen haku
    // (viennit, erät, liitteet, loki) jätetään pois
    QSqlQuery kysely(db());
    kysely.prepare(QStringLiteral("SELECT id, tunniste, sarja FROM Tosite WHERE id=?"));
    kysely.addBindValue(tositeId);
    kysely.exec();
    return resultMap(kysely);
}

QVariant TositeRoute::patch(const QString& polku, const QVariant& data)
{
    QVariantMap map = data.toMap();
    int tositeid = polku.toInt();
    int tila = map.value("tila").toInt();

    // Haetaan tunniste
    db().transaction();
    QSqlQuery kysely(db());
    int tunniste = 0;

    kysely.prepare(QStringLiteral("SELECT tunniste, pvm, sarja FROM Tosite WHERE id=?"));
    kysely.addBindValue(tositeid);
    kysely.exec();
    if (kysely.next()) {
        if (kysely.value(0).toInt())
            tunniste = kysely.value(0).toInt();
        else if (tila >= Tosite::KIRJANPIDOSSA) {
            QDate pvm = kysely.value(1).toDate();
            Tilikausi kausi = kp()->tilikaudet()->tilikausiPaivalle(pvm);
            QString sarja = kysely.value(2).toString();
            // Tyhjä kausi: sama kuin lisaaTaiPaivita. Postgres ei hyväksy
            // BETWEEN '' AND '' date-sarakkeessa, vaan peruu tapahtuman.
            if (!kausi.alkaa().isValid() || !kausi.paattyy().isValid()) {
                tunniste = 1;
            } else if (sarja.isEmpty()) {
                kysely.prepare(QStringLiteral("SELECT MAX(tunniste) FROM Tosite WHERE pvm BETWEEN ? AND ? AND sarja IS NULL"));
                kysely.addBindValue(kausi.alkaa());
                kysely.addBindValue(kausi.paattyy());
                if (kysely.exec() && kysely.next())
                    tunniste = kysely.value(0).toInt() + 1;
            } else {
                kysely.prepare(QStringLiteral("SELECT MAX(tunniste) FROM Tosite WHERE pvm BETWEEN ? AND ? AND sarja = ?"));
                kysely.addBindValue(kausi.alkaa());
                kysely.addBindValue(kausi.paattyy());
                kysely.addBindValue(sarja);
                if (kysely.exec() && kysely.next())
                    tunniste = kysely.value(0).toInt() + 1;
            }
        }
    }

    // Päivitetään
    kysely.prepare(QStringLiteral("UPDATE Tosite SET tila=?, tunniste=? WHERE id=?"));
    kysely.addBindValue(tila);
    kysely.addBindValue(tunniste);
    kysely.addBindValue(tositeid);
    if (!kysely.exec())
        throw SQLiteVirhe(kysely);

    // Lisätään tositelokiin
    kysely.prepare("INSERT INTO Tositeloki (tosite, tila, data) VALUES (?,?,?) ");
    kysely.addBindValue(tositeid);
    kysely.addBindValue(tila);
    kysely.addBindValue(mapToJson(map));
    kysely.exec();

    db().commit();
    return QVariant();
}

QVariant TositeRoute::doDelete(const QString& polku)
{
    int tositeid = polku.toInt();

    QSqlQuery kysely(db());

    // Tilan muutos ja lokirivi yhtenä tapahtumana (yksi levyn synkronointi / verkkokierros)
    const bool tapahtuma = db().transaction();
    kysely.prepare(QStringLiteral("UPDATE Tosite SET tila=0 WHERE id=?"));
    kysely.addBindValue(tositeid);
    if (!kysely.exec()) {
        if (tapahtuma)
            db().rollback();
        throw SQLiteVirhe(kysely);
    }

    // Lisätään tositelokiin
    kysely.prepare("INSERT INTO Tositeloki (tosite, tila) VALUES (?,0) ");
    kysely.addBindValue(tositeid);
    const bool lokiin = kysely.exec();

    if (tapahtuma) {
        // Lokirivin virhe ei estä poistoa (kuten ennenkin), mutta Postgres perui jo
        // koko tapahtuman, joten tila päivitetään silloin uudelleen ilman lokia
        if (lokiin)
            db().commit();
        else {
            db().rollback();
            kysely.prepare(QStringLiteral("UPDATE Tosite SET tila=0 WHERE id=?"));
            kysely.addBindValue(tositeid);
            if (!kysely.exec())
                throw SQLiteVirhe(kysely);
        }
    }

    return QVariant();
}

int TositeRoute::lisaaTaiPaivita(const QVariant pyynto, const int paivitettavanTositeId)
{
    QVariantMap map = pyynto.toMap();
    // QString, not QByteArray: Qt's QPSQL driver binds QByteArray as Postgres bytea,
    // which the jsonb-typed Tositeloki.data column rejects.
    QString lokiin = QString::fromUtf8(QJsonDocument::fromVariant(pyynto).toJson(QJsonDocument::Compact));

    QSqlQuery kysely(db());
    db().transaction();

    QDate pvm = map.take("pvm").toDate();
    int tyyppi = map.take("tyyppi").toInt();
    QVariantList viennit = map.take("viennit").toList();
    int tila = map.contains("tila") ? map.take("tila").toInt() : Tosite::KIRJANPIDOSSA;
    QString otsikko = map.take("otsikko").toString();
    QVariantList rivit = map.take("rivit").toList();
    int kumppani = kumppaniMapista(map);
    QVariantList liita = map.take("liita").toList();
    QString sarja = map.take("sarja").toString();
    int tunniste = map.take("tunniste").toInt();
    QDate laskupvm = map.take("laskupvm").toDate();
    QDate erapvm = map.take("erapvm").toDate();
    QString viitenro = map.take("viite").toString();

    Tilikausi kausi = kp()->tilikaudet()->tilikausiPaivalle(pvm);

    if (tunniste && paivitettavanTositeId) {
        // Tarkistetaan, pitääkö tunniste hakea uudelleen
        kysely.prepare(QStringLiteral("SELECT sarja, alkaa FROM Tosite JOIN Tilikausi ON Tosite.pvm BETWEEN Tilikausi.alkaa AND Tilikausi.loppuu "
                                      "WHERE Tosite.id=?"));
        kysely.addBindValue(paivitettavanTositeId);
        kysely.exec();
        if (!kysely.next() || kysely.value("alkaa").toDate() != kausi.alkaa() || kysely.value("sarja").toString() != sarja)
            tunniste = 0;
    }
    if (tila < Tosite::KIRJANPIDOSSA)
        tunniste = 0;

    // Tunnisteen hakeminen
    if (!tunniste && tila >= Tosite::KIRJANPIDOSSA) {
        // Ilman tilikautta päivämääräväli olisi tyhjä merkkijono. SQLite vertaa
        // päivämääriä tekstinä eikä löydä rivejä (MAX on NULL, tunnisteeksi tulee 1),
        // mutta Postgres hylkää tyhjän date-arvon ja peruu koko tapahtuman, jolloin
        // tosite jää tallentumatta.
        if (!kausi.alkaa().isValid() || !kausi.paattyy().isValid()) {
            tunniste = 1;
        } else if (sarja.isNull()) {
            kysely.prepare(QStringLiteral("SELECT MAX(tunniste) as tunniste FROM Tosite WHERE pvm BETWEEN ? AND ? AND sarja IS NULL AND tila >= 100"));
            kysely.addBindValue(kausi.alkaa());
            kysely.addBindValue(kausi.paattyy());
            if (kysely.exec() && kysely.next())
                tunniste = kysely.value("tunniste").toInt() + 1;
        } else {
            kysely.prepare(QStringLiteral("SELECT MAX(tunniste) as tunniste FROM Tosite WHERE pvm BETWEEN ? AND ? AND sarja=? AND tila >= 100"));
            kysely.addBindValue(kausi.alkaa());
            kysely.addBindValue(kausi.paattyy());
            kysely.addBindValue(sarja);
            if (kysely.exec() && kysely.next())
                tunniste = kysely.value("tunniste").toInt() + 1;
        }
    }
    // Laskun numero ja viite
    if (map.contains("lasku") && !map.value("lasku").toMap().contains("numero") && tila >= Tosite::KIRJANPIDOSSA && tyyppi >= TositeTyyppi::MYYNTILASKU && tyyppi <= TositeTyyppi::MAKSUMUISTUTUS) {
        // LaskuSeuraavaId käsitellään käsin, jotta ei tule päällekkäisiä numeroita
        // vaikka olisi monta instanssia.
        qulonglong laskunumero = kp()->asetukset()->isoluku("LaskuSeuraavaId", 1);

        QSqlQuery laskunumerokysely(db());
        laskunumerokysely.exec("SELECT arvo FROM Asetus WHERE avain='LaskuSeuraavaId'");

        if (laskunumerokysely.next()) {
            qulonglong haettu = laskunumerokysely.value(0).toULongLong();
            if (haettu > laskunumero)
                laskunumero = haettu;
        }
        qulonglong numerointialkaa = kp()->asetukset()->asetus("LaskuNumerointialkaa").toULongLong();
        if (numerointialkaa > laskunumero)
            laskunumero = numerointialkaa;

        QVariantMap laskumap = map.value("lasku").toMap();
        kp()->asetukset()->aseta("LaskuSeuraavaId", laskunumero + 1);

        laskumap.insert("numero", laskunumero);

        if (viitenro.isEmpty()) {
            ViiteNumero viite(ViiteNumero::LASKU, static_cast<qlonglong>(laskunumero));
            laskumap.insert("viite", viite.viite());
            viitenro = viite.viite();
        }
        map.insert("lasku", laskumap);
    }

    // Uuteen alv-ilmoitukseen tallennetaan kauden alv-kirjausten sormenjälki, josta
    // tunnistetaan myöhemmin kirjauksiin tehdyt muutokset (ks. AlvRoute::sormenjalki)
    if (tyyppi == TositeTyyppi::ALVLASKELMA && !paivitettavanTositeId && tila >= Tosite::KIRJANPIDOSSA && map.contains("alv")) {
        QVariantMap alv = map.value("alv").toMap();
        if (!alv.contains("sormenjalki")) {
            alv.insert("sormenjalki", AlvRoute::sormenjalki(db(), alv.value("kausialkaa").toDate(), alv.value("kausipaattyy").toDate()));
            map.insert("alv", alv);
        }
    }

    // Lisätään itse tosite
    QSqlQuery tositelisays(db());

    if (!laskupvm.isValid())
        laskupvm = pvm;

    if (paivitettavanTositeId) {
        tositelisays.prepare("INSERT INTO Tosite (id, pvm, tyyppi, tila, tunniste, otsikko, kumppani, sarja, laskupvm, erapvm, viite, json) "
                             "VALUES (?,?,?,?,?,?,?,?,?,?,?,?) "
                             "ON CONFLICT(id) DO UPDATE "
                             "SET pvm=EXCLUDED.pvm, tyyppi=EXCLUDED.tyyppi, tila=EXCLUDED.tila, tunniste=EXCLUDED.tunniste, otsikko=EXCLUDED.otsikko, "
                             "kumppani=EXCLUDED.kumppani, sarja=EXCLUDED.sarja, laskupvm=EXCLUDED.laskupvm, erapvm=EXCLUDED.erapvm, viite=EXCLUDED.viite, json=EXCLUDED.json");

        tositelisays.addBindValue(paivitettavanTositeId);
    } else {
        tositelisays.prepare("INSERT INTO Tosite (pvm, tyyppi, tila, tunniste, otsikko, kumppani, sarja, laskupvm, erapvm, viite, json) "
                             "VALUES (?,?,?,?,?,?,?,?,?,?,?)");
    }
    tositelisays.addBindValue(pvm);
    tositelisays.addBindValue(tyyppi);
    tositelisays.addBindValue(tila);
    tositelisays.addBindValue(tunniste);
    tositelisays.addBindValue(otsikko);
    tositelisays.addBindValue(kumppani ? kumppani : QVariant());
    tositelisays.addBindValue(sarja);
    tositelisays.addBindValue(laskupvm);
    tositelisays.addBindValue(erapvm);
    tositelisays.addBindValue(viitenro);
    tositelisays.addBindValue(mapToJson(map));
    tositelisays.exec();

    int tositeId = paivitettavanTositeId ? paivitettavanTositeId : tositelisays.lastInsertId().toInt();

    // Lisätään viennit
    QSet<int> vanhatviennit;
    if (paivitettavanTositeId) {
        kysely.prepare(QStringLiteral("SELECT id FROM Vienti WHERE tosite=?"));
        kysely.addBindValue(paivitettavanTositeId);
        kysely.exec();
        while (kysely.next())
            vanhatviennit.insert(kysely.value(0).toInt());
    }

    // Vanhojen (päivitettävien) vientien merkkaukset poistetaan yhdellä kyselyllä etukäteen,
    // sen sijaan että jokaisen viennin kohdalla tehtäisiin oma DELETE-kysely. Uusilla
    // vienneillä ei vielä voi olla merkkauksia, joten niitä ei tarvitse siivota.
    if (!vanhatviennit.isEmpty()) {
        const QList<int> idt = idLista(vanhatviennit);
        kysely.prepare(QStringLiteral("DELETE FROM Merkkaus WHERE vienti IN (%1)")
                           .arg(kysymysmerkkiLista(idt.count())));
        sidoArvot(kysely, idt);
        kysely.exec();
    }

    // Vientirivit kootaan ensin muistiin (arvot pysyvät samassa järjestyksessä kuin
    // sarakeluettelossa alla) ja kirjoitetaan vasta sen jälkeen kahdella monirivisellä
    // kyselyllä - yksi jo olemassa oleville (UPSERT) ja yksi uusille (INSERT ... RETURNING) -
    // sen sijaan että jokainen vienti kirjoitettaisiin omalla kyselyllään. Tämä on tärkeää
    // etäkäytössä, jossa jokainen kysely maksaa verkon edestakaisen viiveen.
    struct VientiRivi {
        int vientiid = 0; // tunnettu id (päivitys) tai 0 (uusi)
        int rivinumero = 0;
        int eraid = 0;
        QVariantList merkkaukset;
        QVariantList arvot; // tosite, pvm, tili, kohdennus, selite, debetsnt, kreditsnt, eraid, json, alvkoodi, alvprosentti, rivi, kumppani, jaksoalkaa, jaksoloppuu, tyyppi, arkistotunnus
    };

    QList<VientiRivi> paivitettavat;
    QList<VientiRivi> uudet;

    int rivinumero = 0;
    for (auto const& vientivar : viennit) {
        QVariantMap vientimap = vientivar.toMap();

        // #1128: Käytetään importid-kenttää silloin kun tuodaan Kitupiikistä tietokantaa ja tämän takia pitää säilyttää
        // vientien id:t vaikka tositteiden id:t muuttuvat (sen takia että Kitupiikki käytti id:tä 0 tilinavauksessa
        VientiRivi rivi;
        rivi.vientiid = paivitettavanTositeId ? vientimap.take("id").toInt() : vientimap.take("importid").toInt();
        QDate vientipvm = vientimap.take("pvm").toDate();
        int tili = vientimap.take("tili").toInt();
        int kohdennus = vientimap.take("kohdennus").toInt();
        QString selite = vientimap.take("selite").toString();
        qlonglong debet = qRound64(vientimap.take("debet").toDouble() * 100);
        qlonglong kredit = qRound64(vientimap.take("kredit").toDouble() * 100);
        rivi.merkkaukset = vientimap.take("merkkaukset").toList();
        int vientiKumppani = kumppaniMapista(vientimap);
        QDate jaksoalkaa = vientimap.take("jaksoalkaa").toDate();
        QDate jaksoloppuu = vientimap.take("jaksoloppuu").toDate();
        int vientityyppi = vientimap.take("tyyppi").toInt();
        double alvprosentti = vientimap.value("alvprosentti", 0.0).toDouble();
        vientimap.take("alvprosentti");
        int alvkoodi = vientimap.take("alvkoodi").toInt();
        rivi.eraid = vientimap.take("era").toMap().value("id").toInt();
        QString arkistotunnus = vientimap.take("arkistotunnus").toString();

        rivinumero++;
        rivi.rivinumero = rivinumero;

        if (paivitettavanTositeId && rivi.vientiid) {
            // Omistajuustarkistus koskee vain olemassa olevan tositteen päivitystä (PUT) -
            // vanhaa Kitupiikki-tietokantaa tuotaessa (POST + importid) vanhatviennit on
            // tyhjä eikä tuotujen vientien id:itä pidä hylätä sen perusteella.
            if (!vanhatviennit.contains(rivi.vientiid)) {
                db().rollback();
                throw SQLiteVirhe("Virheellinen viennin id", 206);
            }
            vanhatviennit.remove(rivi.vientiid);
        }

        rivi.arvot << tositeId << vientipvm << tili << kohdennus << selite
                   << (debet ? debet : QVariant())
                   << (kredit ? kredit : QVariant())
                   << (rivi.eraid > 0 ? rivi.eraid : QVariant())
                   << mapToJson(vientimap)
                   << alvkoodi
                   << (alvkoodi ? QString::number(alvprosentti, 'f', 2) : QVariant())
                   << rivinumero
                   << (vientiKumppani ? vientiKumppani : QVariant())
                   << jaksoalkaa
                   << jaksoloppuu
                   << vientityyppi
                   << arkistotunnus;

        if (rivi.vientiid)
            paivitettavat.append(rivi);
        else
            uudet.append(rivi);
    }

    // Tämä reititin on yhteinen QSQLITE:lle ja QPSQL:lle, ja molempien parametriraja
    // sekä RETURNING-tuki pitää siksi selvittää ajonaikaisesti sen sijaan että
    // oletettaisiin uusin mahdollinen kirjastoversio:
    //  - Postgres on tukenut RETURNINGia aina, protokollaraja on 65535 parametria.
    //  - SQLite tukee RETURNINGia vasta 3.35:stä alkaen, ja nosti oletusarvoisen
    //    parametrirajan (SQLITE_MAX_VARIABLE_NUMBER) 999:stä 32766:een 3.32:ssa.
    bool returningTuettu = true;
    auto erakoko = QList<int>().count(); // qsizetype-leveinen; arvo alla
    erakoko = 3000; // turvamarginaalilla Postgresin 65535/18 parametrin rajasta

    if (db().driverName() == "QSQLITE") {
        // Kirjastoversio ei vaihdu ajon aikana, joten se kysytään vain kerran
        static int tunnettuMajor = -1, tunnettuMinor = 0;
        if (tunnettuMajor < 0) {
            QSqlQuery versiokysely(db());
            if (versiokysely.exec("SELECT sqlite_version()") && versiokysely.next()) {
                const QStringList osat = versiokysely.value(0).toString().split('.');
                tunnettuMajor = osat.value(0).toInt();
                tunnettuMinor = osat.value(1).toInt();
            }
        }
        // Jos versiota ei saatu selville, oletetaan varovasti vanha kirjasto
        const int major = tunnettuMajor < 0 ? 3 : tunnettuMajor;
        const int minor = tunnettuMajor < 0 ? 0 : tunnettuMinor;
        returningTuettu = (major > 3) || (major == 3 && minor >= 35);
        const bool isotParametrit = (major > 3) || (major == 3 && minor >= 32);
        erakoko = isotParametrit ? 1500 : 50; // 1500*18=27000 (<32766); 50*18=900 (<999)
    }

    // Jo olemassa olevat viennit: monirivinen UPSERT paloissa
    if (!paivitettavat.isEmpty()) {
        for (auto alku = erakoko - erakoko; alku < paivitettavat.count(); alku += erakoko) {
            const auto maara = qMin(erakoko, paivitettavat.count() - alku);
            QStringList paikat;
            for (auto i = maara - maara; i < maara; i++)
                paikat << "(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";

            QSqlQuery paivityskysely(db());
            paivityskysely.prepare(QString(
                "INSERT INTO Vienti (id, tosite, pvm, tili, kohdennus, selite, debetsnt, kreditsnt, eraid, json, alvkoodi, alvprosentti, rivi, kumppani, jaksoalkaa, jaksoloppuu, tyyppi, arkistotunnus) "
                "VALUES %1 "
                "ON CONFLICT (id) DO UPDATE SET tosite=EXCLUDED.tosite, pvm=EXCLUDED.pvm, tili=EXCLUDED.tili, kohdennus=EXCLUDED.kohdennus,"
                "selite=EXCLUDED.selite, debetsnt=EXCLUDED.debetsnt, kreditsnt=EXCLUDED.kreditsnt, eraid=EXCLUDED.eraid,"
                "json=EXCLUDED.json, alvkoodi=EXCLUDED.alvkoodi, alvprosentti=EXCLUDED.alvprosentti, rivi=EXCLUDED.rivi,"
                "kumppani=EXCLUDED.kumppani, jaksoalkaa=EXCLUDED.jaksoalkaa, jaksoloppuu=EXCLUDED.jaksoloppuu,"
                "tyyppi=EXCLUDED.tyyppi, arkistotunnus=EXCLUDED.arkistotunnus")
                                       .arg(paikat.join(',')));

            for (auto i = alku; i < alku + maara; i++) {
                const VientiRivi& rivi = paivitettavat.at(i);
                paivityskysely.addBindValue(rivi.vientiid);
                for (const auto& arvo : rivi.arvot)
                    paivityskysely.addBindValue(arvo);
            }
            if (!paivityskysely.exec()) {
                db().rollback();
                throw SQLiteVirhe(paivityskysely);
            }
        }
    }

    // Uudet viennit: id:t saadaan takaisin RETURNING-lauseella silloin kun ajuri sitä tukee.
    // Rivinumero palautetaan mukana, jotta id:t voidaan yhdistää oikeisiin riveihin
    // luottamatta siihen, missä järjestyksessä tietokanta rivit palauttaa.
    QMap<int, int> uudenRivinId; // rivinumero -> uusi vienti-id
    if (!uudet.isEmpty() && returningTuettu) {
        for (auto alku = erakoko - erakoko; alku < uudet.count(); alku += erakoko) {
            const auto maara = qMin(erakoko, uudet.count() - alku);
            QStringList paikat;
            for (auto i = maara - maara; i < maara; i++)
                paikat << "(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";

            QSqlQuery lisayskysely(db());
            lisayskysely.prepare(QString(
                "INSERT INTO Vienti (tosite, pvm, tili, kohdennus, selite, debetsnt, kreditsnt, eraid, json, alvkoodi, alvprosentti, rivi, kumppani, jaksoalkaa, jaksoloppuu, tyyppi, arkistotunnus) "
                "VALUES %1 RETURNING id, rivi")
                                     .arg(paikat.join(',')));

            for (auto i = alku; i < alku + maara; i++) {
                const VientiRivi& rivi = uudet.at(i);
                for (const auto& arvo : rivi.arvot)
                    lisayskysely.addBindValue(arvo);
            }
            if (!lisayskysely.exec()) {
                db().rollback();
                throw SQLiteVirhe(lisayskysely);
            }
            while (lisayskysely.next())
                uudenRivinId.insert(lisayskysely.value(1).toInt(), lisayskysely.value(0).toInt());
        }
    } else if (!uudet.isEmpty()) {
        // Varapolku vanhemmalle SQLitelle (< 3.35), jolla ei ole RETURNING-tukea:
        // lisätään rivi kerrallaan ja luetaan id lastInsertId():lla.
        QSqlQuery lisayskysely(db());
        lisayskysely.prepare(
            "INSERT INTO Vienti (tosite, pvm, tili, kohdennus, selite, debetsnt, kreditsnt, eraid, json, alvkoodi, alvprosentti, rivi, kumppani, jaksoalkaa, jaksoloppuu, tyyppi, arkistotunnus) "
            "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?) ");

        for (const auto& rivi : uudet) {
            for (const auto& arvo : rivi.arvot)
                lisayskysely.addBindValue(arvo);
            if (!lisayskysely.exec()) {
                db().rollback();
                throw SQLiteVirhe(lisayskysely);
            }
            uudenRivinId.insert(rivi.rivinumero, lisayskysely.lastInsertId().toInt());
        }
    }

    // Uuden erän käyttöönotto ja merkkaukset - vaativat lopullisen vienti-id:n.
    // Kaikki UUSI_ERA-rivit kootaan yhteen ja päivitetään yhdellä kyselyllä, jotta
    // esim. kuukausittaisten toistuvien tositteiden luonti ei jää rivi kerrallaan tehtäväksi.
    QSet<int> uudetErat;
    QList<QPair<int, int>> merkkausparit; // (vienti, kohdennus)

    for (const auto& rivi : paivitettavat) {
        if (rivi.eraid == Kitsas::UUSI_ERA)
            uudetErat.insert(rivi.vientiid);
        for (const auto& merkkaus : rivi.merkkaukset)
            merkkausparit.append(qMakePair(rivi.vientiid, merkkaus.toInt()));
    }
    for (const auto& rivi : uudet) {
        int vientiid = uudenRivinId.value(rivi.rivinumero);
        if (rivi.eraid == Kitsas::UUSI_ERA)
            uudetErat.insert(vientiid);
        for (const auto& merkkaus : rivi.merkkaukset)
            merkkausparit.append(qMakePair(vientiid, merkkaus.toInt()));
    }

    if (!uudetErat.isEmpty()) {
        const QList<int> idt = idLista(uudetErat);
        kysely.prepare(QStringLiteral("UPDATE Vienti SET eraid=id WHERE id IN (%1)")
                           .arg(kysymysmerkkiLista(idt.count())));
        sidoArvot(kysely, idt);
        if (!kysely.exec()) {
            db().rollback();
            throw SQLiteVirhe(kysely);
        }
    }

    // Merkkaukset: sama (vienti,kohdennus)-pari karsitaan kertaalleen, koska Merkkauksen
    // perusavain on (vienti,kohdennus) - kaksinkertainen pari kaataisi koko monirivisen
    // lisäyksen. ON CONFLICT DO NOTHING suojaa vielä tämänkin varalta.
    if (!merkkausparit.isEmpty()) {
        QList<QPair<int, int>> uudetMerkkaukset;
        QSet<qint64> nahdyt;
        for (const auto& pari : merkkausparit) {
            qint64 avain = (qint64(pari.first) << 32) | quint32(pari.second);
            if (!nahdyt.contains(avain)) {
                nahdyt.insert(avain);
                uudetMerkkaukset.append(pari);
            }
        }

        for (auto alku = erakoko - erakoko; alku < uudetMerkkaukset.count(); alku += erakoko) {
            const auto maara = qMin(erakoko, uudetMerkkaukset.count() - alku);
            QStringList paikat;
            for (auto i = maara - maara; i < maara; i++)
                paikat << QStringLiteral("(?,?)");
            kysely.prepare(QStringLiteral("INSERT INTO Merkkaus(vienti,kohdennus) VALUES %1 ON CONFLICT (vienti,kohdennus) DO NOTHING")
                               .arg(paikat.join(QLatin1Char(','))));
            for (auto i = alku; i < alku + maara; i++) {
                kysely.addBindValue(uudetMerkkaukset.at(i).first);
                kysely.addBindValue(uudetMerkkaukset.at(i).second);
            }
            if (!kysely.exec()) {
                db().rollback();
                throw SQLiteVirhe(kysely);
            }
        }
    }

    // Kiinnitetään esilähetetyt liitteet
    if (!liita.isEmpty()) {
        QList<int> idt;
        idt.reserve(liita.count());
        for (const auto& liite : liita)
            idt << liite.toInt();
        kysely.prepare(QStringLiteral("UPDATE Liite SET tosite=? WHERE id IN (%1)")
                           .arg(kysymysmerkkiLista(idt.count())));
        kysely.addBindValue(tositeId);
        sidoArvot(kysely, idt);
        kysely.exec();
    }

    if (paivitettavanTositeId) {
        kysely.prepare(QStringLiteral("DELETE FROM Rivi WHERE tosite=?"));
        kysely.addBindValue(paivitettavanTositeId);
        kysely.exec();
    }

    if (!rivit.isEmpty()) {
        for (auto alku = erakoko - erakoko; alku < rivit.count(); alku += erakoko) {
            const auto maara = qMin(erakoko, rivit.count() - alku);
            QStringList paikat;
            for (auto i = maara - maara; i < maara; i++)
                paikat << "(?,?,?,?,?,?,?)";

            QSqlQuery rivikysely(db());
            rivikysely.prepare(QString("INSERT INTO Rivi(tosite,rivi,tuote,myyntikpl,ostokpl, ahinta, json) VALUES %1").arg(paikat.join(',')));
            for (auto rivi = alku; rivi < alku + maara; rivi++) {
                QVariantMap rmap = rivit.at(rivi).toMap();
                rivikysely.addBindValue(tositeId);
                rivikysely.addBindValue(rivi + 1);
                rivikysely.addBindValue(rmap.take("tuote").toString());
                rivikysely.addBindValue(rmap.take("myyntikpl").toDouble());
                rivikysely.addBindValue(rmap.take("ostokpl").toDouble());
                rivikysely.addBindValue(rmap.take("ahinta").toDouble());
                rivikysely.addBindValue(mapToJson(rmap));
            }
            if (!rivikysely.exec()) {
                db().rollback();
                throw SQLiteVirhe(rivikysely);
            }
        }
    }

    // Poistettujen poistamiset
    if (!vanhatviennit.isEmpty()) {
        const QList<int> idt = idLista(vanhatviennit);
        kysely.prepare(QStringLiteral("DELETE FROM Vienti WHERE id IN (%1)")
                           .arg(kysymysmerkkiLista(idt.count())));
        sidoArvot(kysely, idt);
        kysely.exec();
    }

    // Lisätään lokitieto
    kysely.prepare("INSERT INTO Tositeloki (tosite, tila, data) VALUES (?,?,?)");
    kysely.addBindValue(tositeId);
    kysely.addBindValue(tila);
    kysely.addBindValue(lokiin);
    kysely.exec();

    db().commit();
    return tositeId;
}

QVariantList TositeRoute::lokinpurku(QSqlQuery& kysely) const
{
    QVariantList lista;
    while (kysely.next()) {
        // Sijoitetaan ensin json-kenttä
        QVariantMap map;
        const QString data = kysely.value("data").toString();
        if (!data.isEmpty())
            map.insert("data", QJsonDocument::fromJson(data.toUtf8()).toVariant().toMap());
        map.insert("id", kysely.value("id"));
        map.insert("aika", kysely.value("aika"));
        map.insert("tila", kysely.value("tila"));
        lista.append(map);
    }
    return lista;
}

QVariant TositeRoute::hae(int tositeId, bool vainViennit)
{
    QSqlQuery kysely(db());
    if (tositeId > 0) {
        kysely.prepare(QStringLiteral("SELECT tosite.id as id, pvm, tyyppi, tila, tunniste, sarja, otsikko, Tosite.laskupvm, Tosite.erapvm, Tosite.viite, tosite.json as json, "
                                      "tosite.kumppani as kumppani FROM Tosite "
                                      "WHERE tosite.id=?"));
        kysely.addBindValue(tositeId);
    } else {
        kysely.prepare(QStringLiteral("SELECT tosite.id as id, tosite.pvm as pvm, tosite.tyyppi as tosite, tila, tunniste, sarja, otsikko, Tosite.laskupvm, Tosite.erapvm, Tosite.viite, tosite.json as json, "
                                      "tosite.kumppani as kumppani FROM Vienti JOIN Tosite ON Vienti.tosite=Tosite.id "
                                      "WHERE vienti.id=?"));
        kysely.addBindValue(0 - tositeId);
    }
    kysely.exec();

    QVariantMap tosite = resultMap(kysely);

    const int kumppaniId = tosite.value("kumppani").toInt();
    if (kumppaniId) {
        kysely.prepare(QStringLiteral("SELECT * FROM Kumppani WHERE id=?"));
        kysely.addBindValue(kumppaniId);
        kysely.exec();
        tosite.insert("kumppani", resultMap(kysely));
    }

    tositeId = tosite.value("id").toInt();

    // Viennit
    kysely.prepare(QStringLiteral("SELECT vienti.id as id, tyyppi, pvm, tili, kohdennus, selite, debetsnt, kreditsnt, eraid as era_id, alvprosentti, alvkoodi, "
                                  "kumppani.id as kumppani_id, kumppani.nimi as kumppani_nimi, jaksoalkaa, jaksoloppuu, arkistotunnus, vienti.json as json FROM Vienti "
                                  "LEFT OUTER JOIN kumppani ON vienti.kumppani=kumppani.id "
                                  "WHERE tosite=? ORDER BY rivi"));
    kysely.addBindValue(tositeId);
    kysely.exec();
    QVariantList viennit = resultList(kysely);
    taydennaEratJaMerkkaukset(viennit);
    tosite.insert("viennit", viennit);

    if (vainViennit)
        return tosite;

    // Liitteet
    kysely.prepare(QStringLiteral("SELECT id, nimi, roolinimi, tyyppi, json FROM Liite WHERE tosite=?"));
    kysely.addBindValue(tositeId);
    kysely.exec();
    tosite.insert("liitteet", resultList(kysely));

    // Rivit
    kysely.prepare(QStringLiteral("SELECT tuote, myyntikpl, ostokpl, ahinta, json FROM Rivi WHERE tosite=?"));
    kysely.addBindValue(tositeId);
    kysely.exec();
    tosite.insert("rivit", resultList(kysely));

    // Loki. Koko JSON-tilannekuva vain uusimmalta riviltä (virheilmoitus);
    // muiden rivien tiedot haetaan tarvittaessa polulla /tositteet/loki/<id>
    kysely.prepare(QStringLiteral("SELECT id, aika, tila, CASE WHEN id = "
                                  "(SELECT id FROM Tositeloki WHERE tosite=? ORDER BY aika DESC, id DESC LIMIT 1) "
                                  "THEN data END AS data FROM Tositeloki WHERE tosite=? ORDER BY aika DESC, id DESC"));
    kysely.addBindValue(tositeId);
    kysely.addBindValue(tositeId);
    kysely.exec();
    tosite.insert("loki", lokinpurku(kysely));

    return tosite;
}

int TositeRoute::kumppaniMapista(QVariantMap& map)
{
    int kumppaniId = 0;

    QVariantMap kumppani = map.take("kumppani").toMap();
    if (kumppani.isEmpty())
        return 0;

    if (kumppani.contains("id"))
        kumppaniId = kumppani.value("id").toInt();

    const QString& nimi = kumppani.value("nimi").toString();
    if (!kumppaniId && nimi.isEmpty())
        return 0;

    if (!kumppaniId && kumppaniCache_.contains(nimi))
        kumppaniId = kumppaniCache_.value(nimi);

    QSqlQuery kumppaniKysely(db());

    if (!kumppaniId && !map.value("alvtunnus").toString().isEmpty()) {
        kumppaniKysely.prepare(QStringLiteral("SELECT id FROM Kumppani WHERE alvtunnus=?"));
        kumppaniKysely.addBindValue(map.value("alvtunnus").toString());
        if (kumppaniKysely.exec() && kumppaniKysely.next()) {
            kumppaniId = kumppaniKysely.value("id").toInt();
        }
    }

    if (!kumppaniId && !map.value("iban").toList().isEmpty()) {
        kumppaniKysely.prepare(QStringLiteral("SELECT kumppani FROM KumppaniIban WHERE iban=?"));
        for (const QVariant& iban : map.value("iban").toList()) {
            kumppaniKysely.bindValue(0, iban.toString());
            if (kumppaniKysely.exec() && kumppaniKysely.next()) {
                kumppaniId = kumppaniKysely.value("kumppani").toInt();
                break;
            }
        }
    }

    if (!kumppaniId && !nimi.isEmpty()) {
        kumppaniKysely.prepare(QStringLiteral("SELECT id FROM Kumppani WHERE nimi=?"));
        kumppaniKysely.addBindValue(nimi);
        if (kumppaniKysely.exec() && kumppaniKysely.next()) {
            kumppaniId = kumppaniKysely.value("id").toInt();
        }
    }

    // Kumppani pitää lisätä
    if (!kumppaniId) {
        kumppaniId = KumppanitRoute::kumppaninLisays(kumppani, kumppaniKysely);
        if (kumppaniId) {
            kumppaniCache_.insert(nimi, kumppaniId);
        } else {
            db().rollback();
            throw SQLiteVirhe(kumppaniKysely);
        }
    } else if (!map.value("iban").toList().isEmpty()) {
        kumppaniKysely.prepare("INSERT INTO KumppaniIban (kumppani,iban) VALUES (?,?) ON CONFLICT (iban) DO UPDATE SET kumppani=EXCLUDED.kumppani");
        for (const auto& var : map.value("iban").toList()) {
            kumppaniKysely.bindValue(0, kumppaniId);
            kumppaniKysely.bindValue(1, var.toString());
            if (!kumppaniKysely.exec()) {
                db().rollback();
                throw SQLiteVirhe(kumppaniKysely);
            }
        }
    }

    return kumppaniId;
}
