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
#include "ostolaskutroute.h"

#include "model/tosite.h"
#include "model/tositevienti.h"

#include "model/euro.h"

#include <QDate>
#include <QDebug>

OstolaskutRoute::OstolaskutRoute(SqlModel* model)
    : SQLiteRoute(model, "/ostolaskut")
{
}

QString OstolaskutRoute::sqlKysymys(const QUrlQuery& urlquery, bool hyvitys, QVariantList* arvot) const
{

    QString kysymys("select tosite.id as tosite, tosite.viite as viite,tosite.laskupvm as pvm, tosite.erapvm as erapvm, "
                    "COALESCE(kreditsnt,0) - COALESCE(debetsnt,0) as summasnt, q.avoinsnt AS avoinsnt, kumppani.nimi as toimittaja, kumppani.id as toimittajaid, vienti.eraid as eraid, vienti.tili as tili, "
                    "vienti.selite as selite, tosite.tunniste as tunniste, tosite.sarja as sarja, tosite.tyyppi as tyyppi, tosite.pvm as tositepvm "
                    "from Tosite JOIN "
                    "Vienti ON vienti.tosite=tosite.id ");

    if (!urlquery.hasQueryItem("avoin") && !urlquery.hasQueryItem("eraantynyt"))
        kysymys.append(" LEFT OUTER ");

    const int vientityyppi = hyvitys ? TositeVienti::MYYNTI + TositeVienti::VASTAKIRJAUS : TositeVienti::OSTO + TositeVienti::VASTAKIRJAUS;

    // Saldot lasketaan vain laskuvientien erille eikä kaikille kirjanpidon erille
    kysymys.append(QStringLiteral("JOIN ( SELECT eraid, COALESCE(SUM(kreditsnt),0) - COALESCE(SUM(debetsnt),0) as avoinsnt FROM Vienti JOIN Tosite ON Vienti.tosite=Tosite.id WHERE Tosite.tila >= 100 "
                                  "AND Vienti.eraid IN (SELECT lv.eraid FROM Vienti AS lv WHERE lv.tyyppi = ?) "));
    if (arvot)
        arvot->append(vientityyppi);

    auto sidoPvm = [&](const QString& ehto, const QString& arvo) {
        const QDate pvm = QDate::fromString(arvo, Qt::ISODate);
        if (pvm.isValid() && pvm.toString(Qt::ISODate) == arvo) {
            kysymys.append(ehto);
            if (arvot)
                arvot->append(pvm);
        } else {
            kysymys.append(QStringLiteral(" AND 1=0 "));
        }
    };

    if (urlquery.hasQueryItem("saldopvm"))
        sidoPvm(QStringLiteral(" AND Vienti.pvm <= ? "), urlquery.queryItemValue("saldopvm"));

    kysymys.append("GROUP BY eraid");

    if (urlquery.hasQueryItem("avoin") || urlquery.hasQueryItem("eraantynyt"))
        kysymys.append(QString(" HAVING COALESCE(SUM(kreditsnt),0) %1 COALESCE(SUM(debetsnt),0) ")
                           .arg(urlquery.queryItemValue("avoin") == "maksut" ? ">" : "<>"));
    kysymys.append(QString(")  AS q  ON vienti.eraid=q.eraid LEFT OUTER JOIN "
                           "Kumppani ON vienti.kumppani=kumppani.id "
                           "WHERE vienti.tyyppi=? AND tosite.tila >= %1")
                       .arg(Tosite::KIRJANPIDOSSA));
    if (arvot)
        arvot->append(vientityyppi);

    if (urlquery.hasQueryItem("alkupvm"))
        sidoPvm(QStringLiteral(" AND tosite.laskupvm >= ? "), urlquery.queryItemValue("alkupvm"));
    if (urlquery.hasQueryItem("loppupvm"))
        sidoPvm(QStringLiteral(" AND tosite.laskupvm <= ? "), urlquery.queryItemValue("loppupvm"));

    if (urlquery.hasQueryItem("eraalkupvm"))
        sidoPvm(QStringLiteral(" AND tosite.erapvm >= ? "), urlquery.queryItemValue("eraalkupvm"));
    if (urlquery.hasQueryItem("eraloppupvm")) {
        if (urlquery.hasQueryItem("eraantynyt"))
            sidoPvm(QStringLiteral(" AND tosite.erapvm < ? "), urlquery.queryItemValue("eraloppupvm"));
        else
            sidoPvm(QStringLiteral(" AND tosite.erapvm <= ? "), urlquery.queryItemValue("eraloppupvm"));
    }
    if (urlquery.queryItemValue("avoin") == "maksut")
        kysymys.append(" AND Vienti.eraid=Vienti.id ");

    kysymys.append(" ORDER BY pvm, viite");
    return kysymys;
}

QVariant OstolaskutRoute::get(const QString& /*polku*/, const QUrlQuery& urlquery)
{
    auto suorita = [&](bool hyvitys) {
        QVariantList arvot;
        QSqlQuery kysely(db());
        kysely.prepare(sqlKysymys(urlquery, hyvitys, &arvot));
        for (const QVariant& arvo : arvot)
            kysely.addBindValue(arvo);
        kysely.exec();
        return resultList(kysely);
    };

    QVariantList lista = suorita(false);

    if (urlquery.queryItemValue("avoin") == "maksut")
        lista.append(suorita(true));

    return lista;
}
