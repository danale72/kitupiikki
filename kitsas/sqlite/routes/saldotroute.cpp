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
#include "saldotroute.h"

#include "db/kirjanpito.h"

#include <QDebug>

SaldotRoute::SaldotRoute(SqlModel* model) :
    SQLiteRoute(model, "/saldot")
{

}

QVariant SaldotRoute::get(const QString &/*polku*/, const QUrlQuery &urlquery)
{
    QDate pvm = QDate::fromString(urlquery.queryItemValue("pvm"),Qt::ISODate);
    Tilikausi kausi = kp()->tilikaudet()->tilikausiPaivalle(pvm);
    QDate kaudenalku = kausi.alkaa();
    if( urlquery.hasQueryItem("alkupvm"))
        kaudenalku = QDate::fromString( urlquery.queryItemValue("alkupvm"), Qt::ISODate );
    if( urlquery.hasQueryItem("kustannuspaikat"))
        return kustannuspaikat( kaudenalku, pvm, false );
    if( urlquery.hasQueryItem("projektit")) {
        int kuuluu = -1;
        if( urlquery.hasQueryItem("kohdennus"))
            kuuluu = urlquery.queryItemValue("kohdennus").toInt();
        return kustannuspaikat( kaudenalku, pvm, true, kuuluu );
    }

    QSqlQuery kysely(db());
    QVariantMap saldot;


    if( urlquery.hasQueryItem("tili")) {
        Tili* tili = kp()->tilit()->tili(urlquery.queryItemValue("tili").toInt());
        if(tili) {
            QString kysymys = QStringLiteral("SELECT sum(debetsnt), sum(kreditsnt) "
                                            "FROM Vienti JOIN Tosite ON Vienti.tosite=Tosite.id "
                                            "WHERE Vienti.tili = ? AND Tosite.tila >= 100 AND ");
            if( tili->onko(TiliLaji::TULOS) )
                kysymys += QStringLiteral("vienti.pvm BETWEEN ? AND ?");
            else if( urlquery.hasQueryItem("alkusaldot") )
                kysymys += QStringLiteral("vienti.pvm < ?");
            else
                kysymys += QStringLiteral("vienti.pvm <= ?");

            kysely.prepare(kysymys);
            kysely.addBindValue(tili->numero());
            if( tili->onko(TiliLaji::TULOS) ) {
                kysely.addBindValue(kaudenalku);
                kysely.addBindValue(pvm);
            } else {
                kysely.addBindValue(pvm);
            }
            kysely.exec();
            if(kysely.next()) {
                double saldo = tili->onko(TiliLaji::VASTAAVAA)
                        ? (kysely.value(0).toLongLong() - kysely.value(1).toLongLong()) / 100.0
                        : (kysely.value(1).toLongLong() - kysely.value(0).toLongLong()) / 100.0;
                saldot.insert(urlquery.queryItemValue("tili"), saldo);
            }
        }
        return saldot;
    }




    if( !urlquery.hasQueryItem("tuloslaskelma")) {
        // Tasetilien saldot sekä edellisten ja nykyisen kauden tulos yhdellä kyselyllä:
        // tulostilien osalta erotellaan ehdollisilla summilla kautta edeltävät viennit
        // Ilman tilikautta CASE-ehto on aina epätosi (1=0).
        QString kysymys;
        if( kausi.alkaa().isValid() ) {
            kysymys = QStringLiteral("SELECT tili, sum(debetsnt), sum(kreditsnt), "
                                     "sum(CASE WHEN vienti.pvm < ? THEN debetsnt END), "
                                     "sum(CASE WHEN vienti.pvm < ? THEN kreditsnt END) "
                                     "FROM Vienti JOIN Tosite ON Vienti.tosite=Tosite.id WHERE vienti.pvm ");
        } else {
            kysymys = QStringLiteral("SELECT tili, sum(debetsnt), sum(kreditsnt), "
                                     "sum(CASE WHEN 1=0 THEN debetsnt END), "
                                     "sum(CASE WHEN 1=0 THEN kreditsnt END) "
                                     "FROM Vienti JOIN Tosite ON Vienti.tosite=Tosite.id WHERE vienti.pvm ");
        }
        kysymys += urlquery.hasQueryItem("alkusaldot") ? QStringLiteral("< ? ") : QStringLiteral("<= ? ");
        kysymys += QStringLiteral(" AND tili IS NOT NULL AND Tosite.tila >= 100 GROUP BY tili ORDER BY tili ");

        qlonglong edellisetSnt = 0;
        qlonglong nykyinenSnt = 0;

        kysely.setForwardOnly(true);
        kysely.prepare(kysymys);
        if( kausi.alkaa().isValid() ) {
            kysely.addBindValue(kausi.alkaa());
            kysely.addBindValue(kausi.alkaa());
        }
        kysely.addBindValue(pvm);
        kysely.exec();
        while (kysely.next()) {
            const QString tilistr = kysely.value(0).toString();
            const qlonglong debet = kysely.value(1).toLongLong();
            const qlonglong kredit = kysely.value(2).toLongLong();
            if( tilistr.compare(QLatin1String("3")) < 0 ) {
                // Tasetili (sama ehto kuin SQL:n CAST(tili AS text) < '3')
                if( tilistr.startsWith(QChar('1')))
                    saldot.insert( tilistr, Euro::fromCents(debet - kredit).toString());
                else
                    saldot.insert( tilistr, Euro::fromCents(kredit - debet).toString());
            } else {
                const qlonglong debetEnnen = kysely.value(3).toLongLong();
                const qlonglong kreditEnnen = kysely.value(4).toLongLong();
                edellisetSnt += kreditEnnen - debetEnnen;
                nykyinenSnt += (kredit - kreditEnnen) - (debet - debetEnnen);
            }
        }

        // Edellisten tulos. Tilikartassa ei välttämättä ole tiliä (testikartta):
        // numero 0 ei ole tili, eikä sitä pidä kirjoittaa avaimeksi "0".
        {
            const int edNumero = kp()->tilit()->tiliTyypilla(TiliLaji::EDELLISTENTULOS).numero();
            if( edNumero ) {
                const QString edtili = QString::number(edNumero);
                double saldo = ( qRound64(saldot.value(edtili).toDouble()*100) + edellisetSnt ) / 100.0 ;
                saldot[edtili] = saldo;
            }
        }

        if( !urlquery.hasQueryItem("alkusaldot")) {
            // Nykyisen tulos
            const int tulosNumero = kp()->tilit()->tiliTyypilla(TiliLaji::KAUDENTULOS).numero();
            if( tulosNumero )
                saldot.insert(QString::number(tulosNumero), nykyinenSnt / 100.0 );
        }
    }

    if( !urlquery.hasQueryItem("tase")) {
        Kohdennus kohdennus = kp()->kohdennukset()->kohdennus( urlquery.queryItemValue("kohdennus").toInt() );

        QString kysymys("SELECT tili, SUM(kreditsnt), SUM(debetsnt) FROM Vienti JOIN Tosite ON Vienti.tosite=Tosite.id ");
        if( kohdennus.tyyppi() == Kohdennus::KUSTANNUSPAIKKA || kohdennus.tyyppi() == Kohdennus::PROJEKTI ) {
            kysymys.append("JOIN Kohdennus ON Vienti.kohdennus=Kohdennus.id");
        } else if( kohdennus.tyyppi() == Kohdennus::MERKKAUS) {
            kysymys.append("LEFT OUTER JOIN Merkkaus ON Vienti.id=Merkkaus.vienti ");
        }


        kysymys.append(" WHERE vienti.pvm ");

        if( urlquery.hasQueryItem("alkusaldot"))
            kysymys += "<";
        else
            kysymys += "<=";
        kysymys += QStringLiteral(" ? ");

        if( kohdennus.tyyppi() == Kohdennus::KUSTANNUSPAIKKA || kohdennus.tyyppi() == Kohdennus::PROJEKTI ) {
            kysymys += QStringLiteral(" AND (kohdennus.id=? OR kohdennus.kuuluu=?) ");
        } else if( kohdennus.tyyppi() == Kohdennus::MERKKAUS) {
            kysymys += QStringLiteral(" AND Merkkaus.kohdennus=? ");
        }

        kysymys += QStringLiteral(" AND vienti.pvm >= ? AND CAST(tili as text) >= '3' AND Tosite.tila >= 100 GROUP BY tili ORDER BY tili");

        kysely.prepare(kysymys);
        kysely.addBindValue(pvm);
        if( kohdennus.tyyppi() == Kohdennus::KUSTANNUSPAIKKA || kohdennus.tyyppi() == Kohdennus::PROJEKTI ) {
            kysely.addBindValue(kohdennus.id());
            kysely.addBindValue(kohdennus.id());
        } else if( kohdennus.tyyppi() == Kohdennus::MERKKAUS) {
            kysely.addBindValue(kohdennus.id());
        }
        kysely.addBindValue(kaudenalku);
        if( !kysely.exec() )
            throw SQLiteVirhe(kysely);

        while( kysely.next()) {
            Euro kredit = Euro::fromCents(kysely.value(1).toLongLong());
            Euro debet = Euro::fromCents(kysely.value(2).toLongLong());
            saldot.insert( kysely.value(0).toString(), (kredit-debet).toString());
        }
    }
    return saldot;
}

QVariant SaldotRoute::kustannuspaikat(const QDate &mista, const QDate &mihin, bool projektit, int kuuluu)
{
    QVariantMap kohdennukset;

    QSqlQuery kysely(db());
    QString kysymys;

    if( projektit) {
        kysymys = QStringLiteral("SELECT kohdennus, tili, SUM(kreditsnt) as ks, SUM(debetsnt) as ds "
                                 "FROM Vienti JOIN Tosite ON Vienti.tosite=Tosite.id "
                                 "JOIN Kohdennus ON Vienti.kohdennus=Kohdennus.id "
                                 "WHERE Tosite.tila >= 100 AND Kohdennus.tyyppi=2 AND CAST(tili as text) >= '3' "
                                 "AND Vienti.pvm BETWEEN ? AND ? ");
        if( kuuluu > -1 )
            kysymys += QStringLiteral("AND kuuluu=? ");
        kysymys += QStringLiteral("GROUP BY kohdennus,tili ");
    }
    else
        kysymys = QStringLiteral("SELECT kohdennus, kuuluu, tili, SUM(kreditsnt) as ks, SUM(debetsnt) as ds "
                                 "FROM Vienti JOIN Tosite ON Vienti.tosite=Tosite.id "
                                 "JOIN Kohdennus ON Vienti.kohdennus=Kohdennus.id "
                                 "WHERE Tosite.tila >= 100 AND CAST(tili as text) >= '3' "
                                 "AND Vienti.pvm BETWEEN ? AND ? "
                                 "GROUP BY kohdennus, kuuluu, tili ");

    kysely.prepare(kysymys);
    kysely.addBindValue(mista);
    kysely.addBindValue(mihin);
    if( projektit && kuuluu > -1 )
        kysely.addBindValue(kuuluu);
    if( !kysely.exec() )
        throw SQLiteVirhe(kysely);

    while( kysely.next()) {
        QString kohdennus = kysely.value("kohdennus").toString();
        if( !projektit && !kysely.value("kuuluu").isNull())
            kohdennus = kysely.value("kuuluu").toString();

        QString tilistr = kysely.value("tili").toString();

        QVariantMap kmap = kohdennukset.value(kohdennus).toMap();
        kmap.insert(tilistr, (  qRound64(kmap.value(tilistr).toDouble() * 100.0 ) +
                                qRound64(kysely.value("ks").toDouble() ) -
                                qRound64(kysely.value("ds").toDouble() )) / 100.0 );

        kohdennukset.insert( kohdennus, kmap);
    }


    return kohdennukset;
}
