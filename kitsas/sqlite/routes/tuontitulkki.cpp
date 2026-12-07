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
#include "tuontitulkki.h"

#include "db/tositetyyppimodel.h"
#include "model/tositevienti.h"
#include "db/kirjanpito.h"

#include <QRegularExpression>
#include <QDebug>

TuontiTulkki::TuontiTulkki(SqlModel *model) :
    SQLiteRoute(model, "/tuontitulkki")
{

}

QVariant TuontiTulkki::post(const QString &/*polku*/, const QVariant &data)
{
    QVariantMap map = data.toMap();

    if( map.value("tyyppi").toInt() == TositeTyyppi::TILIOTE)
        return tiliote(map);    

    return map;
}

QVariant TuontiTulkki::tiliote( QVariantMap &map)
{
    QVariantList tapahtumat = map.value("tapahtumat").toList();

    QMutableListIterator<QVariant> iter(tapahtumat);
    while( iter.hasNext()) {
        QVariantMap tapahtuma = iter.next().toMap();        
        if( tapahtuma.value("euro").toDouble() > 0)
            tilioteTulorivi(tapahtuma);
        else tilioteMenorivi(tapahtuma);

        iter.setValue(tapahtuma);
    }
    map.insert("tapahtumat", tapahtumat);
    return map;
}

void TuontiTulkki::tilioteTulorivi(QVariantMap &rivi)
{
    // Ensisijaisesti etsitään viitteellä
    QSqlQuery kysely( db() );

    QString viite = rivi.value("viite").toString();
    if( !viite.isEmpty()) {

        // Etsitään vakioviitettä
        kysely.prepare(QStringLiteral("SELECT tili, kohdennus, otsikko FROM Vakioviite WHERE viite=?"));
        kysely.addBindValue(viite.toInt());
        kysely.exec();
        if( kysely.next()) {
            rivi.insert("selite", kysely.value("otsikko"));
            rivi.insert("tili", kysely.value("tili"));
            rivi.insert("kohdennus", kysely.value("kohdennus"));
            return;
        }

        // RF-muodossa olevat viitteet muutetaan kansalliseen muotoon
        if( viite.startsWith("RF"))
            viite = viite.mid(4);

        kysely.prepare(QStringLiteral("SELECT Vienti.eraid, Vienti.tili, Vienti.kumppani, Kumppani.nimi, Tosite.pvm, Vienti.selite, Tosite.tunniste, Tosite.sarja FROM Vienti "
                                      "JOIN Tosite ON Vienti.tosite=Tosite.id "
                                      "LEFT OUTER JOIN Kumppani ON Vienti.kumppani=Kumppani.id "
                                      "WHERE Vienti.tyyppi=? AND Tosite.Viite=? AND Tosite.tila >= 100"));
        kysely.addBindValue(TositeVienti::MYYNTI + TositeVienti::VASTAKIRJAUS);
        kysely.addBindValue(viite);
        if( kysely.exec() && kysely.next()) {
           rivi.insert("saajamaksajaid", kysely.value(2));
           rivi.insert("saajamaksaja", kysely.value(3));
           QVariantMap eramap;
           eramap.insert("id", kysely.value(0));
           eramap.insert("pvm", kysely.value(4));
           eramap.insert("tunniste", kysely.value(6));
           eramap.insert("sarja", kysely.value(7));
           rivi.insert("era", eramap);
           rivi.insert("tili",kysely.value(1));
           rivi.insert("selite", kysely.value(5));
           return;
        }
    }

    QPair<int, QString> kumppani = kumppaniNimella( rivi.value("saajamaksaja").toString() );
    rivi.insert("saajamaksaja", kumppani.second);
    if( kumppani.first)
        rivi.insert("saajamaksajaid", kumppani.first);

    // Korkotulot kirjataan KTO-koodin perusteella
    if( rivi.value("ktokoodi").toInt() == 750) {
        rivi.insert("tili", kp()->asetukset()->luku("PankkiMaksettavakorko"));
        return;
    }

    if( kumppani.first) {

        int tili = 0;
        QVariantMap era;

        // Yritetään löytää tähän kumppaniin liitetty oikean suuruinen erä.
        // Erän saldo lasketaan samassa kyselyssä eikä jokaiselle ehdokkaalle erikseen.
        kysely.prepare(QStringLiteral("SELECT Vienti.id, Tosite.pvm, Vienti.tili, Tosite.tunniste, Tosite.sarja, "
                                      "(SELECT SUM(e.debetsnt) FROM Vienti AS e WHERE e.eraid=Vienti.id), "
                                      "(SELECT SUM(e.kreditsnt) FROM Vienti AS e WHERE e.eraid=Vienti.id) "
                                      "FROM Vienti JOIN Tosite ON Vienti.tosite=Tosite.id WHERE Vienti.tyyppi=? AND "
                                      "Vienti.kumppani=? AND Vienti.debetsnt=? AND Vienti.pvm<?"));
        kysely.addBindValue(TositeVienti::MYYNTI + TositeVienti::VASTAKIRJAUS);
        kysely.addBindValue(kumppani.first);
        kysely.addBindValue(qRound64(rivi.value("euro").toDouble() * 100));
        kysely.addBindValue(rivi.value("pvm").toDate());
        kysely.exec();



        while( kysely.next()) {
            if( kysely.value(5).toLongLong() == qRound64(rivi.value("euro").toDouble() * 100) &&
                    kysely.value(6).toLongLong() == 0l) {
                if(!tili) {
                    era.insert("id", kysely.value(0));
                    era.insert("pvm", kysely.value(1));
                    era.insert("tunniste", kysely.value(3));
                    era.insert("sarja", kysely.value(4));
                    tili = kysely.value(2).toInt();
                } else {
                    tili = -1;      // Löydetty monta, joten ei valita niistä yhtäkään
                }
            }
        }
        if( tili > 0) {
            rivi.insert("era", era);
            rivi.insert("tili", tili);
            return;
        }

        // Viimeisenä toivona etsitään sopivaa tulotiliä ;)

        kysely.prepare(QStringLiteral("SELECT tili FROM Vienti WHERE tyyppi=? AND kumppani=? GROUP BY tili ORDER BY count(tili) LIMIT 1"));
        kysely.addBindValue(TositeVienti::MYYNTI + TositeVienti::KIRJAUS);
        kysely.addBindValue(kumppani.first);
        kysely.exec();
        if( kysely.next())
            rivi.insert("tili", kysely.value(0));


    }
}

void TuontiTulkki::tilioteMenorivi(QVariantMap &rivi)
{
    // Yritetään löytää vastapuoli ensisijaisesti tilinumerolla;
    QPair<int,QString> kumppani;

    if( rivi.contains("iban"))
        kumppani = kumppaniIbanilla(rivi.value("iban").toString());
    if( !kumppani.first )
        kumppani = kumppaniNimella( rivi.value("saajamaksaja").toString());

    if( kumppani.first) {
        rivi.insert("saajamaksajaid", kumppani.first);
        rivi.insert("saajamaksaja", kumppani.second);
    }

    // VEROHALLINNON TUNNISTAMINEN
    // Tunnistetaan viitenumerosta, onko oma-aloitteista veroa vai ennakkoveroa
    if( rivi.value("saajamaksaja").toString().toUpper() == "VEROHALLINTO") {
        QString viite = rivi.value("viite").toString();
        if( kp()->asetukset()->asetus(AsetusModel::VeroTuloViite).endsWith(viite)) {
            rivi.insert("tili", kp()->asetukset()->luku("Tuloveroennakkotili"));
            return;
        } else {
            rivi.insert("tili", kp()->asetukset()->luku("VeroOmaverotili"));
            return;
        }

    }

    // Pankkimaksut
    if( rivi.value("ktokoodi").toInt() == 730)
        rivi.insert("tili", kp()->asetukset()->luku("PankkiPalvelumaksutili"));
    else if( rivi.value("ktokoodi").toInt() == 740)
        rivi.insert("tili", kp()->asetukset()->luku("PankkiMaksettavakorko"));
    else if( kumppani.first){
        // 1) Viitemaksun etsiminen
        QSqlQuery kysely( db() );

        kysely.prepare(QStringLiteral("SELECT Vienti.eraid, Vienti.tili, Vienti.selite, Tosite.pvm, Tosite.tunniste, Tosite.sarja, "
                                      "(SELECT SUM(e.debetsnt) FROM Vienti AS e WHERE e.eraid=Vienti.eraid), "
                                      "(SELECT SUM(e.kreditsnt) FROM Vienti AS e WHERE e.eraid=Vienti.eraid) "
                                      "FROM Vienti "
                                      "JOIN Tosite ON Vienti.tosite=Tosite.id "
                                      "WHERE Vienti.tyyppi=? AND Tosite.Viite=? AND Vienti.kumppani=? AND Tosite.tila >= 100 "
                                      "ORDER BY Vienti.pvm"));
        kysely.addBindValue(TositeVienti::OSTO + TositeVienti::VASTAKIRJAUS);
        kysely.addBindValue(rivi.value("viite").toString());
        kysely.addBindValue(kumppani.first);
        kysely.exec();
        while( kysely.next()) {
            // Jos erä on jo maksettu, ei se kelpaa
           if( kysely.value(7).toLongLong() != qRound64(rivi.value("euro").toDouble() * -100) ||
                   kysely.value(6).toLongLong() != 0l )
               continue;

           QVariantMap eramap;
           eramap.insert("id", kysely.value(0));
           eramap.insert("pvm", kysely.value(3));
           eramap.insert("tunniste", kysely.value(4));
           eramap.insert("sarja", kysely.value(5));
           rivi.insert("era", eramap);
           rivi.insert("tili",kysely.value(1));
           rivi.insert("selite", kysely.value(2));
           return;
        }
        // 2) Viitteettömän erän etsiminen

        int tili = 0;
        QDate pvm;
        QVariantMap era;

        // Yritetään löytää tähän kumppaniin liitetty oikean suuruinen erä
        kysely.prepare(QStringLiteral("SELECT Vienti.id, Tosite.pvm, Vienti.tili, Tosite.tunniste, Tosite.sarja, "
                                      "(SELECT SUM(e.debetsnt) FROM Vienti AS e WHERE e.eraid=Vienti.id), "
                                      "(SELECT SUM(e.kreditsnt) FROM Vienti AS e WHERE e.eraid=Vienti.id) "
                                      "FROM Vienti "
                                      "JOIN Tosite ON Vienti.tosite=Tosite.id WHERE Vienti.tyyppi=? AND "
                                      "Vienti.kumppani=? AND Vienti.kreditsnt=? AND Vienti.pvm<? AND Tosite.tila>=100"));
        kysely.addBindValue(TositeVienti::OSTO + TositeVienti::VASTAKIRJAUS);
        kysely.addBindValue(kumppani.first);
        kysely.addBindValue(qRound64(rivi.value("euro").toDouble() * -100));
        kysely.addBindValue(rivi.value("pvm").toDate());
        kysely.exec();



        while( kysely.next()) {
            if( kysely.value(6).toLongLong() == qRound64(rivi.value("euro").toDouble() * -100) &&
                    kysely.value(5).toLongLong() == 0l) {
                if(!tili) {
                    era.insert("id", kysely.value(0));
                    era.insert("pvm", kysely.value(1));
                    era.insert("tunniste", kysely.value(3));
                    era.insert("sarja", kysely.value(4));
                    tili = kysely.value(2).toInt();
                } else {
                    tili = -1;      // Löydetty monta, joten ei valita niistä yhtäkään
                }
            }
        }
        if( tili > 0) {
            rivi.insert("era", era);
            rivi.insert("tili", tili);
            rivi.insert("laskupvm",pvm);
            return;
        }

        // 3) Viimeisenä toivona etsitään sopivaa menotiliä ;)

        kysely.prepare(QStringLiteral("SELECT tili FROM Vienti WHERE tyyppi=? AND kumppani=? GROUP BY tili ORDER BY count(tili) LIMIT 1"));
        kysely.addBindValue(TositeVienti::OSTO + TositeVienti::KIRJAUS);
        kysely.addBindValue(kumppani.first);
        kysely.exec();
        if( kysely.next())
            rivi.insert("tili", kysely.value(0));

    }
}

QPair<int,QString> TuontiTulkki::kumppaniNimella(const QString &nimi)
{
    QSqlQuery kysely( db());

    // Siivotaan skandeja, jotta saadaan merkkikokoriippumaton haku
    QString hakunimi(nimi);
    hakunimi.replace(QRegularExpression("[åäöÅÄÖ']"),"_");

    kysely.prepare(QStringLiteral("SELECT id, nimi FROM Kumppani WHERE nimi LIKE ?"));
    kysely.addBindValue(hakunimi);
    if( kysely.exec() && kysely.next()) {
        return qMakePair( kysely.value(0).toInt(), kysely.value(1).toString() );
    }

    // Muuten tehdään nimihaku paloista, jolloin useimmat henkilönimet löytyvät
    QStringList paloina = hakunimi.split(QRegularExpression("\\s"));
    if( paloina.size() > 1) {
        kysely.prepare(QStringLiteral("SELECT id,nimi FROM Kumppani WHERE nimi LIKE ? AND nimi LIKE ?"));
        kysely.addBindValue(QStringLiteral("%") + paloina.value(0) + QLatin1Char('%'));
        kysely.addBindValue(QStringLiteral("%") + paloina.value(1) + QLatin1Char('%'));
        if( kysely.exec() && kysely.next()) {
            return qMakePair( kysely.value(0).toInt(), kysely.value(1).toString() );
        }
    }

    return qMakePair(0, nimi);
}

QPair<int, QString> TuontiTulkki::kumppaniIbanilla(const QString &iban)
{
    QSqlQuery kysely( db());
    kysely.prepare(QStringLiteral("SELECT id, nimi FROM KumppaniIban JOIN Kumppani ON KumppaniIban.kumppani=Kumppani.id WHERE iban=?"));
    kysely.addBindValue(iban);
    if( kysely.exec() && kysely.next())
        return qMakePair(kysely.value(0).toInt(), kysely.value(1).toString());
    return qMakePair(0, QString());
}
