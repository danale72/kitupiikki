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
#include "eraroute.h"
#include "db/tili.h"
#include "db/kirjanpito.h"

#include <QDate>
#include <QHash>
#include <QDebug>
#include <QSqlError>

EraRoute::EraRoute(SqlModel *model) :
    SQLiteRoute(model, "/erat")
{

}

QVariant EraRoute::get(const QString &polku, const QUrlQuery &urlquery)
{
    if(polku == "erittely")
        return erittely( QDate::fromString(urlquery.queryItemValue("alkaa"),Qt::ISODate),
                         QDate::fromString(urlquery.queryItemValue("loppuu"),Qt::ISODate) );



    QSqlQuery kysely( db() );
    QVariantList lista;
    QVariantList arvot;

    QString kysymys("select vienti.eraid as eraid, sum(vienti.debetsnt) as sd, sum(vienti.kreditsnt) as sk, a.selite as selite, tosite.pvm as pvm, a.tili as tili, "
                    "tosite.tunniste as tunniste, tosite.sarja as sarja, tosite.tyyppi as tositetyyppi, "
                    "a.kumppani, kumppani.nimi "
                    "FROM  Vienti JOIN Tosite AS t ON vienti.tosite=t.id "
                    "JOIN Vienti AS a ON vienti.eraid = a.id JOIN Tosite ON a.Tosite=Tosite.id  "
                    "LEFT OUTER JOIN Kumppani ON a.kumppani=Kumppani.id "
                    "WHERE Tosite.tila >= 100 AND t.tila >= 100 ");

    if( urlquery.hasQueryItem("tili")) {
        kysymys.append(QStringLiteral("AND a.tili=? "));
        arvot.append(urlquery.queryItemValue("tili").toInt());
    }
    if( urlquery.hasQueryItem("asiakas")) {
        kysymys.append(QStringLiteral("AND a.kumppani=? "));
        arvot.append(urlquery.queryItemValue("asiakas").toInt());
    }

    // Kaikki ei-koostetut sarakkeet (a.*, tosite.*, kumppani.nimi) ovat riippuvaisia eraid:stä,
    // mutta PostgreSQL vaatii ne silti eksplisiittisesti GROUP BY:hin (SQLite sallii ilman)
    kysymys.append("GROUP BY vienti.eraid, a.selite, tosite.pvm, a.tili, tosite.tunniste, tosite.sarja, "
                   "tosite.tyyppi, a.kumppani, kumppani.nimi ");
    if( !urlquery.hasQueryItem("kaikki") )
                   kysymys.append("HAVING sum(vienti.debetsnt) <> sum(vienti.kreditsnt) OR sum(vienti.debetsnt) IS NULL OR sum(vienti.kreditsnt) IS NULL");

    kysely.prepare(kysymys);
    for( const QVariant& arvo : arvot )
        kysely.addBindValue(arvo);
    kysely.exec();
    while( kysely.next()) {
        QString tili = kysely.value("tili").toString();
        double debet = kysely.value(1).toLongLong() / 100.0;
        double kredit = kysely.value(2).toLongLong() / 100.0;
        double avoin = tili.startsWith('1') ?
                    debet - kredit :
                    kredit - debet;

        QVariantMap map;
        map.insert("id", kysely.value(0).toInt());
        map.insert("tili", tili);
        map.insert("avoin", avoin);
        map.insert("selite", kysely.value("selite"));
        map.insert("pvm", kysely.value("pvm").toDate());
        map.insert("tunniste", kysely.value("tunniste"));
        if( !kysely.value("sarja").toString().isEmpty())
            map.insert("sarja", kysely.value("sarja"));
        if( kysely.value("kumppani").toInt()) {
           QVariantMap kumppaniMap;
           kumppaniMap.insert("nimi", kysely.value("nimi"));
           kumppaniMap.insert("id", kysely.value("kumppani"));
           map.insert("kumppani", kumppaniMap);
        }
        lista.append(map);
    }
    return lista;
}

QVariant EraRoute::erittely(const QDate &mista, const QDate &pvm)
{
    QMap<QString,Euro> alkusaldot;
    QMap<QString,Euro> loppusaldot;

    // Haetaan loppusaldot
    QSqlQuery kysely( db() );
    kysely.prepare(QStringLiteral("SELECT tili, SUM(debetsnt), SUM(kreditsnt) FROM vienti "
                                  "JOIN Tosite ON Vienti.tosite=Tosite.id WHERE "
                                  "Vienti.pvm <= ? AND Tosite.tila >= 100 "
                                  "AND CAST (tili AS text) < '3' GROUP BY tili"));
    kysely.addBindValue(pvm);
    kysely.exec();
    while( kysely.next()) {
        QString tilinro = kysely.value(0).toString();
        Tili* tili = kp()->tilit()->tili( tilinro.toInt() );
        if( !tili) continue;
        Euro debet = Euro( kysely.value(1).toLongLong() );
        Euro kredit = Euro( kysely.value(2).toLongLong());
        if( tilinro.startsWith('1'))
            loppusaldot.insert(tilinro, debet - kredit);
        else
            loppusaldot.insert(tilinro, kredit - debet);
    }

    // Haetaan alkusaldot
    kysely.prepare(QStringLiteral("SELECT tili, SUM(debetsnt), SUM(kreditsnt) FROM vienti "
                                  "JOIN Tosite ON Vienti.tosite=Tosite.id WHERE "
                                  "Vienti.pvm < ? AND Tosite.tila >= 100 "
                                  "AND CAST (tili AS text) < '3' GROUP BY tili"));
    kysely.addBindValue(mista);
    kysely.exec();
    while( kysely.next()) {
        QString tilinro = kysely.value(0).toString();
        Tili* tili = kp()->tilit()->tili( tilinro.toInt() );
        if( !tili) continue;
        Euro debet = Euro( kysely.value(1).toLongLong() );
        Euro kredit = Euro( kysely.value(2).toLongLong());
        if( tilinro.startsWith('1'))
            alkusaldot.insert(tilinro, debet - kredit);
        else
            alkusaldot.insert(tilinro, kredit - debet);
    }

    // Sitten muodostetaan tase-erittely asetusten mukaisia erittelytapoja käyttäen
    QVariantMap ulos;

    QMapIterator<QString,Euro> iter(loppusaldot);
    while(iter.hasNext()) {
        iter.next();
        QString tiliStr = iter.key();
        Tili* tili = kp()->tilit()->tili(tiliStr.toInt());
        if( !tili) continue;
        Euro loppusaldo = iter.value();
        Euro alkusaldo = alkusaldot.value(iter.key());
        if( tili->taseErittelyTapa() == Tili::TASEERITTELY_TAYSI) {
            ulos.insert( tiliStr + "T", taysiErittely(tili, mista, pvm, alkusaldo, loppusaldo) );
        } else if( tili->taseErittelyTapa() == Tili::TASEERITTELY_LISTA) {
            ulos.insert( tiliStr + "E", listaErittely(tili, mista, pvm, alkusaldo, loppusaldo));
        } else if( tili->taseErittelyTapa() == Tili::TASEERITTELY_MUUTOKSET) {
            ulos.insert( tiliStr + "M", muutosErittely(tili, mista, pvm, alkusaldo, loppusaldo));
        } else {
            ulos.insert(tiliStr + "S", loppusaldo.toString());  // Pelkkä tilin loppusaldo
        }

    }

    // Tulokset
    int betili = kp()->tilit()->tiliTyypilla(TiliLaji::EDELLISTENTULOS).numero();
    qlonglong edelliset = 0;
    kysely.prepare(QStringLiteral("SELECT SUM(kreditsnt), SUM(debetsnt) FROM Vienti JOIN Tosite ON Vienti.tosite=Tosite.id "
                                  "WHERE vienti.pvm<? AND CAST (tili AS text) >= '3' AND Tosite.tila >= 100"));
    kysely.addBindValue(mista);
    kysely.exec();
    if(kysely.next())
        edelliset = kysely.value(0).toLongLong() - kysely.value(1).toLongLong();

    kysely.prepare(QStringLiteral("SELECT SUM(debetsnt), SUM(kreditsnt) FROM Vienti JOIN Tosite ON Vienti.tosite=Tosite.id "
                                  "WHERE Vienti.pvm<=? AND Vienti.tili=? AND Tosite.tila>=100"));
    kysely.addBindValue(pvm);
    kysely.addBindValue(betili);
    kysely.exec();
    if( kysely.next() )
        edelliset += kysely.value(1).toLongLong() - kysely.value(0).toLongLong();

    ulos.insert(QString("%1S").arg(betili), edelliset / 100.0 );

    int ttili = kp()->tilit()->tiliTyypilla(TiliLaji::KAUDENTULOS).numero();
    kysely.prepare(QStringLiteral("SELECT SUM(kreditsnt), SUM(debetsnt) FROM Vienti JOIN Tosite ON Vienti.tosite=Tosite.id "
                                  "WHERE vienti.pvm BETWEEN ? AND ? AND CAST (tili AS text) >= '3' AND Tosite.tila >= 100"));
    kysely.addBindValue(mista);
    kysely.addBindValue(pvm);
    kysely.exec();
    if(kysely.next())
        ulos.insert(QString("%1S").arg(ttili), (kysely.value(0).toLongLong() - kysely.value(1).toLongLong()) / 100.0 );


    return ulos;
}

QVariant EraRoute::taysiErittely(Tili *tili, const QDate &mista, const QDate &mihin, const Euro &alkusaldo, const Euro &loppusaldo)
{
    QVariantList erat;
    Euro erittellytAlussa;
    Euro eritellytLopussa;

    const bool vastaavaa = tili->onko(TiliLaji::VASTAAVAA);
    const auto etumerkki = [vastaavaa](qlonglong debet, qlonglong kredit) {
        return Euro::fromCents( vastaavaa ? debet - kredit : kredit - debet );
    };

    // Erien saldot kauden alussa ja kauden muutokset: IN (SELECT …) sidotuilla parametreilla
    const QString tilinErat = QStringLiteral(
        "SELECT a.id FROM Vienti AS a WHERE a.tili=? AND a.id=a.eraid AND a.pvm <= ?");

    QHash<int, Euro> eratKaudenAlussa;
    QHash<int, QVariantList> eranMuutokset;
    QHash<int, Euro> eranMuutosSummat;
    {
        QSqlQuery apukysely( db() );
        apukysely.setForwardOnly(true);

        apukysely.prepare(QStringLiteral("SELECT Vienti.eraid, sum(debetsnt), sum(kreditsnt) FROM Vienti JOIN Tosite ON Vienti.tosite=Tosite.id "
                                         "WHERE Vienti.eraid IN (%1) AND Vienti.pvm<? AND Tosite.tila >= 100 GROUP BY Vienti.eraid")
                          .arg(tilinErat));
        apukysely.addBindValue(tili->numero());
        apukysely.addBindValue(mihin);
        apukysely.addBindValue(mista);
        apukysely.exec();
        while( apukysely.next())
            eratKaudenAlussa.insert( apukysely.value(0).toInt(),
                                     etumerkki(apukysely.value(1).toLongLong(), apukysely.value(2).toLongLong()));

        apukysely.prepare(QStringLiteral("select Vienti.eraid, vienti.debetsnt, vienti.kreditsnt, vienti.selite, Tosite.pvm as pvm, Tosite.sarja, "
                                         "Tosite.tunniste, tosite.id, Vienti.pvm as vientipvm, Kumppani.nimi AS kumppaninimi "
                                         "FROM Vienti  JOIN Tosite ON Vienti.tosite = Tosite.id  "
                                         "LEFT OUTER JOIN Kumppani ON Vienti.kumppani = Kumppani.id "
                                         "WHERE Vienti.eraid IN (%1) AND Vienti.id<>Vienti.eraid "
                                         "AND Vienti.pvm BETWEEN ? AND ? AND Tosite.tila >= 100 ORDER BY Vienti.pvm, Vienti.id")
                          .arg(tilinErat));
        apukysely.addBindValue(tili->numero());
        apukysely.addBindValue(mihin);
        apukysely.addBindValue(mista);
        apukysely.addBindValue(mihin);
        apukysely.exec();
        while( apukysely.next() )
        {
            const int eraid = apukysely.value(0).toInt();
            const Euro summa = etumerkki(apukysely.value(1).toLongLong(), apukysely.value(2).toLongLong());

            QVariantMap map;
            map.insert("pvm", apukysely.value(4).toDate());
            map.insert("sarja", apukysely.value(5));
            map.insert("tunniste", apukysely.value(6));
            map.insert("id", apukysely.value(7).toInt());
            map.insert("vientipvm", apukysely.value(8).toDate());
            map.insert("selite", apukysely.value(3).toString());
            map.insert("eur", summa.toString());
            map.insert("kumppani", apukysely.value(9));
            eranMuutokset[eraid].append(map);
            eranMuutosSummat[eraid] += summa;
        }
    }

    // Tase-erät
    QSqlQuery erakysely(db());
    erakysely.prepare(QStringLiteral("select vienti.eraid, vienti.debetsnt, vienti.kreditsnt, vienti.selite, Tosite.pvm as pvm, Tosite.sarja, "
                                     "Tosite.tunniste, tosite.id, Vienti.pvm as vientipvm, Kumppani.nimi AS kumppaninimi "
                                     "FROM Vienti JOIN Tosite ON Vienti.tosite = Tosite.id LEFT OUTER JOIN Kumppani ON Vienti.kumppani=Kumppani.id "
                                     "WHERE Vienti.tili=? AND Vienti.id=Vienti.eraid "
                                     "AND Vienti.pvm <= ? AND Tosite.tila >= 100 ORDER BY Vienti.pvm"));
    erakysely.addBindValue(tili->numero());
    erakysely.addBindValue(mihin);
    erakysely.exec();

    while( erakysely.next()) {
        // Tässä haetaan erän aloittavat
        int eraid = erakysely.value(0).toInt();
        Euro alkuMaara = etumerkki(erakysely.value(1).toLongLong(), erakysely.value(2).toLongLong());

        const Euro eranKaudenAlussa = eratKaudenAlussa.value(eraid);
        const QVariantList muutokset = eranMuutokset.value(eraid);

        // Jos erä alkaa tältä tilikaudelta, on erän aloitus osa muutosta
        Euro eranMuutos = erakysely.value("vientipvm").toDate() < mista ? Euro::Zero : alkuMaara ;
        eranMuutos += eranMuutosSummat.value(eraid);

        if( !eranMuutos && !eranKaudenAlussa )
            continue;
        QVariantMap era;
        era.insert("id", erakysely.value(7).toInt());
        era.insert("vientipvm", erakysely.value(8).toDate());
        era.insert("pvm", erakysely.value(4).toDate());
        era.insert("sarja",erakysely.value(5));
        era.insert("tunniste", erakysely.value(6));
        era.insert("selite", erakysely.value("selite"));
        era.insert("kumppani", erakysely.value("kumppaninimi"));
        era.insert("eur", alkuMaara.toString() );

        QVariantMap emap;
        emap.insert("era", era);
        emap.insert("ennen", eranKaudenAlussa);
        emap.insert("kausi", muutokset);
        emap.insert("saldo",  eranKaudenAlussa + eranMuutos);
        erat.append(emap);

        erittellytAlussa += eranKaudenAlussa;
        eritellytLopussa += eranKaudenAlussa + eranMuutos;
    }

    Euro erittelematonAlussa = alkusaldo - erittellytAlussa;
    Euro erittelematonLopussa = loppusaldo - eritellytLopussa;
    Euro erittelematonKausiSumma;

    erakysely.prepare(QStringLiteral("select vienti.debetsnt, vienti.kreditsnt, vienti.selite, Tosite.pvm as pvm, Tosite.sarja, "
                                     "Tosite.tunniste, tosite.id, Vienti.pvm as vientipvm, Kumppani.nimi AS kumppani "
                                     "FROM Vienti  JOIN Tosite ON Vienti.tosite = Tosite.id  "
                                     "LEFT OUTER JOIN Kumppani ON Vienti.kumppani = Kumppani.id "
                                     "WHERE Vienti.tili=? AND Vienti.eraid IS NULL "
                                     "AND Vienti.pvm BETWEEN ? AND ? AND Tosite.tila >= 100 ORDER BY Vienti.pvm"));
    erakysely.addBindValue(tili->numero());
    erakysely.addBindValue(mista);
    erakysely.addBindValue(mihin);
    erakysely.exec();

    QVariantList erittelemattomienLista;
    while(erakysely.next()) {
        QVariantMap map;
        Euro summa = (tili->onko(TiliLaji::VASTAAVAA) ?
                    erakysely.value(0).toLongLong() - erakysely.value(1).toLongLong() :
                    erakysely.value(1).toLongLong() - erakysely.value(0).toLongLong()) ;
        map.insert("pvm", erakysely.value(3).toDate());
        map.insert("sarja", erakysely.value(4));
        map.insert("tunniste", erakysely.value(5));
        map.insert("id", erakysely.value(6).toInt());
        map.insert("vientipvm", erakysely.value(7).toDate());
        map.insert("selite", erakysely.value(2).toString());
        map.insert("eur", summa);
        map.insert("kumppani", erakysely.value("kumppani"));
        erittelematonKausiSumma += summa;
        erittelemattomienLista.append(map);
    }

    if( erittelematonAlussa || erittelematonLopussa || erittelematonKausiSumma) {
        QVariantMap emap;
        emap.insert("ennen", erittelematonAlussa);
        emap.insert("kausi", erittelemattomienLista);
        emap.insert("saldo", erittelematonLopussa);
        erat.append(emap);
    }
    return erat;
}

QVariant EraRoute::listaErittely(Tili *tili, const QDate & /* mista */, const QDate &mihin, const Euro & /* alkusaldo */, const Euro &loppusaldo)
{
    QSqlQuery apukysely( db() );
    QVariantList erat;
    Euro erittelematta = loppusaldo;

    // Erän päivämäärä, sarja ja tunniste haetaan erän aloittavan viennin tositteelta (et), ei
    // summattavilta viennit-riveiltä, ja kaikki ei-koostetut sarakkeet on GROUP BY:ssä PostgreSQL:n takia
    apukysely.prepare(QStringLiteral("select vienti.eraid, sum(vienti.debetsnt) as sd, sum(vienti.kreditsnt) as sk, a.selite, et.pvm, "
                                     "et.sarja, et.tunniste, a.pvm, Kumppani.nimi AS Kumppani "
                                     "FROM Vienti "
                                     "join Vienti as a on vienti.eraid = a.id "
                                     "join Tosite on vienti.tosite=tosite.id "
                                     "join Tosite as et on a.tosite=et.id "
                                     "LEFT OUTER JOIN Kumppani ON a.kumppani=Kumppani.id "
                                     "WHERE vienti.tili=? AND vienti.pvm <= ?  AND Tosite.tila >= 100 "
                                     "GROUP BY vienti.eraid, a.selite, a.pvm, a.tili, et.pvm, et.sarja, et.tunniste, Kumppani.nimi "
                                     "HAVING sum(vienti.debetsnt) <> sum(vienti.kreditsnt) OR sum(vienti.debetsnt) IS NULL OR sum(vienti.kreditsnt) IS NULL"));
    apukysely.addBindValue(tili->numero());
    apukysely.addBindValue(mihin);
    apukysely.exec();

    while( apukysely.next()) {
        QVariantMap era;
        era.insert("id", apukysely.value(0).toInt());
        era.insert("pvm", apukysely.value(4).toDate() );
        era.insert("sarja", apukysely.value(5));
        era.insert("tunniste", apukysely.value(6));
        era.insert("vientipvm", apukysely.value(7).toDate());
        era.insert("selite", apukysely.value(3));
        era.insert("kumppani", apukysely.value("kumppani"));
        Euro summa = Euro(tili->onko(TiliLaji::VASTAAVAA) ?
                    apukysely.value(1).toLongLong() - apukysely.value(2).toLongLong() :
                    apukysely.value(2).toLongLong() - apukysely.value(1).toLongLong() );
        era.insert("eur", summa);
        erat.append(era);
        erittelematta -= summa;
    }

    // Erittelemättömät loppuun
    if( erittelematta ) {
        QVariantMap erittelematon;
        erittelematon.insert("eur", erittelematta);
        erat.append(erittelematon);
    }
    return erat;
}

QVariant EraRoute::muutosErittely(Tili *tili, const QDate &mista, const QDate &mihin, const Euro &alkusaldo, const Euro &loppusaldo)
{
    QSqlQuery apukysely( db());
    apukysely.prepare(QStringLiteral("select vienti.debetsnt, vienti.kreditsnt, vienti.selite, Tosite.pvm, Tosite.sarja, "
                                     "Tosite.tunniste, Vienti.pvm, Kumppani.nimi AS Kumppani "
                                     "FROM Vienti JOIN Tosite ON Vienti.tosite = Tosite.id  "
                                     "LEFT OUTER JOIN Kumppani ON Vienti.kumppani=Kumppani.id "
                                     "WHERE Vienti.tili=? "
                                     "AND Vienti.pvm BETWEEN ? AND ? AND Tosite.tila >= 100 ORDER BY vienti.pvm"));
    apukysely.addBindValue(tili->numero());
    apukysely.addBindValue(mista);
    apukysely.addBindValue(mihin);
    apukysely.exec();

    QVariantList muutokset;
    while( apukysely.next() )
    {
        QVariantMap map;
        Euro summa = Euro(tili->onko(TiliLaji::VASTAAVAA) ?
                    apukysely.value(0).toLongLong() - apukysely.value(1).toLongLong() :
                    apukysely.value(1).toLongLong() - apukysely.value(0).toLongLong()) ;

        map.insert("pvm", apukysely.value(3).toDate());
        map.insert("sarja", apukysely.value(4));
        map.insert("tunniste", apukysely.value(5));
        map.insert("vientipvm", apukysely.value(6).toDate());
        map.insert("selite", apukysely.value(2).toString());
        map.insert("kumppani", apukysely.value("kumppani"));
        map.insert("eur", summa);
        muutokset.append(map);
    }
    QVariantMap map;
    map.insert("saldo", loppusaldo);
    map.insert("kausi", muutokset);
    map.insert("ennen", alkusaldo);
    return map;
}
