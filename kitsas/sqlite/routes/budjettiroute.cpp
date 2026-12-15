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
#include "budjettiroute.h"

#include <QDebug>

BudjettiRoute::BudjettiRoute(SqlModel* model)
    : SQLiteRoute(model, "/budjetti")
{
}

QVariant BudjettiRoute::get(const QString& polku, const QUrlQuery& urlquery)
{
    QSqlQuery kysely(db());
    QVariantMap vastaus;

    if (urlquery.hasQueryItem("kohdennus")) {
        kysely.prepare(QStringLiteral("SELECT tili,sum(sentti) FROM Budjetti "
                                      "JOIN Kohdennus ON Budjetti.kohdennus=Kohdennus.id "
                                      "WHERE tilikausi=? AND (kohdennus=? OR kuuluu=?) "
                                      "GROUP BY tili ORDER BY CAST(tili AS text)"));
        const int kohdennus = urlquery.queryItemValue("kohdennus").toInt();
        kysely.addBindValue(polku);
        kysely.addBindValue(kohdennus);
        kysely.addBindValue(kohdennus);
        kysely.exec();
        while (kysely.next())
            vastaus.insert(kysely.value(0).toString(), kysely.value(1).toInt() / 100.0);
    } else if (urlquery.hasQueryItem("kohdennukset")) {
        kysely.prepare(QStringLiteral("SELECT kohdennus, tili, sentti FROM Budjetti WHERE tilikausi=? "
                                      "ORDER BY CAST(tili AS text) "));
        kysely.addBindValue(polku);
        kysely.exec();
        while (kysely.next()) {
            QString kohdennus = kysely.value(0).toString();
            QVariantMap kmap = vastaus.value(kohdennus, QVariantMap()).toMap();
            kmap.insert(kysely.value(1).toString(), kysely.value(2).toInt() / 100.0);
            vastaus.insert(kohdennus, kmap);
        }
    } else {
        kysely.prepare(QStringLiteral("SELECT tili, SUM(sentti) as summa FROM Budjetti "
                                      "WHERE tilikausi=? GROUP BY tili ORDER BY CAST(tili as text)"));
        kysely.addBindValue(polku);
        kysely.exec();
        while (kysely.next())
            vastaus.insert(kysely.value(0).toString(), kysely.value(1).toInt() / 100.0);
    }
    return vastaus;
}

QVariant BudjettiRoute::put(const QString& polku, const QVariant& data)
{
    QSqlQuery kysely(db());
    db().transaction();

    kysely.prepare(QStringLiteral("DELETE FROM Budjetti WHERE tilikausi=?"));
    kysely.addBindValue(polku);
    kysely.exec();

    struct Rivi {
        int kohdennus;
        int tili;
        qlonglong sentti;
    };
    QList<Rivi> rivit;

    QVariantMap map = data.toMap();
    QMapIterator<QString, QVariant> paaIter(map);

    while (paaIter.hasNext()) {
        paaIter.next();
        QVariantMap alimap = paaIter.value().toMap();
        QMapIterator<QString, QVariant> aliIter(alimap);
        while (aliIter.hasNext()) {
            aliIter.next();
            rivit.append(Rivi { paaIter.key().toInt(), aliIter.key().toInt(), qRound64(aliIter.value().toDouble() * 100) });
        }
    }

    // Monirivisinä INSERTeinä; 200 riviä * 4 parametria pysyy SQLiten 999 parametrin rajan alla
    auto erakoko = rivit.count();
    erakoko = 200;
    for (auto alku = rivit.count() - rivit.count(); alku < rivit.count(); alku += erakoko) {
        const auto maara = qMin(erakoko, rivit.count() - alku);
        QStringList paikat;
        for (auto i = maara - maara; i < maara; i++)
            paikat << QStringLiteral("(?,?,?,?)");
        kysely.prepare("INSERT INTO Budjetti(tilikausi,kohdennus,tili, sentti) VALUES " + paikat.join(','));
        for (auto i = alku; i < alku + maara; i++) {
            kysely.addBindValue(polku);
            kysely.addBindValue(rivit.at(i).kohdennus);
            kysely.addBindValue(rivit.at(i).tili);
            kysely.addBindValue(rivit.at(i).sentti);
        }
        if (!kysely.exec()) {
            db().rollback();
            throw SQLiteVirhe(kysely);
        }
    }
    db().commit();
    return QVariant();
}
