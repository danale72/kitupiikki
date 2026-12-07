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
#include "kumppanitroute.h"
#include "model/tositevienti.h"

KumppanitRoute::KumppanitRoute(SqlModel *model) :
    SQLiteRoute(model, "/kumppanit")
{

}

QVariant KumppanitRoute::get(const QString &polku, const QUrlQuery &urlquery)
{
    QSqlQuery kysely(db());

    if( polku.isEmpty())
    {
        if( urlquery.hasQueryItem("ryhma")) {
            kysely.prepare(QStringLiteral("SELECT id,nimi,alvtunnus FROM Kumppani "
                                          "JOIN KumppaniRyhmassa ON Kumppani.id=KumppaniRyhmassa.kumppani "
                                          "WHERE ryhma=? ORDER BY nimi"));
            kysely.addBindValue(urlquery.queryItemValue("ryhma").toInt());
            kysely.exec();
            return resultList(kysely);
        } else if( urlquery.hasQueryItem("alv")) {
            kysely.prepare(QStringLiteral("SELECT * FROM Kumppani WHERE alvtunnus=?"));
            kysely.addBindValue(urlquery.queryItemValue("alv"));
            kysely.exec();
        } else if(urlquery.hasQueryItem("iban")) {
            kysely.prepare(QStringLiteral("SELECT id, nimi, alvtunnus, json FROM KumppaniIban "
                                          "JOIN Kumppani ON KumppaniIban.kumppani=Kumppani.id WHERE iban=?"));
            kysely.addBindValue(urlquery.queryItemValue("iban"));
            kysely.exec();
        }
        else {
            kysely.exec("SELECT id,nimi,alvtunnus FROM Kumppani ORDER BY nimi");
            return resultList(kysely);
        }
    } else {
        kysely.prepare(QStringLiteral("SELECT * FROM Kumppani WHERE id=?"));
        kysely.addBindValue(polku.toInt());
        kysely.exec();
    }


    QVariantMap kumppani = resultMap(kysely);
    if(kumppani.isEmpty())
        return QVariantMap();

    int kumppaniid = kumppani.value("id").toInt();

    // Tilit
    QVariantList tililista;
    kysely.prepare(QStringLiteral("SELECT iban FROM KumppaniIban WHERE kumppani=?"));
    kysely.addBindValue(kumppaniid);
    kysely.exec();
    while(kysely.next())
        tililista.append(kysely.value(0));
    kumppani.insert("iban",tililista);

    // Menotili
    kysely.prepare(QStringLiteral("SELECT tili FROM Vienti WHERE tyyppi=? AND kumppani=? GROUP BY tili ORDER BY count(tili) DESC LIMIT 1"));
    kysely.addBindValue(TositeVienti::OSTO + TositeVienti::KIRJAUS);
    kysely.addBindValue(kumppaniid);
    kysely.exec();
    if( kysely.next())
        kumppani.insert("menotili", kysely.value(0));

    // Tulotili
    kysely.prepare(QStringLiteral("SELECT tili FROM Vienti WHERE tyyppi=? AND kumppani=? GROUP BY tili ORDER BY count(tili) DESC LIMIT 1"));
    kysely.addBindValue(TositeVienti::MYYNTI + TositeVienti::KIRJAUS);
    kysely.addBindValue(kumppaniid);
    kysely.exec();
    if( kysely.next())
        kumppani.insert("tulotili", kysely.value(0));

    // Ryhmat
    QVariantList ryhmat;
    kysely.prepare(QStringLiteral("SELECT ryhma FROM KumppaniRyhmassa WHERE kumppani=?"));
    kysely.addBindValue(kumppaniid);
    kysely.exec();
    while(kysely.next())
        ryhmat.append(kysely.value(0));
    if(!ryhmat.isEmpty())
        kumppani.insert("ryhmat", ryhmat);

    return kumppani;
}

QVariant KumppanitRoute::post(const QString &polku, const QVariant &data)
{

    QVariantMap map = data.toMap();

    if(polku == "yhdista")
        return yhdista(map);

    QVariantMap kopio(map);

    QSqlQuery kysely(db());
    db().transaction();

    int id = kumppaninLisays(map, kysely);
    if( id ) {
        db().commit();
        kopio.insert("id", id);
        return kopio;
    } else {
        db().rollback();
        throw SQLiteVirhe(kysely);
    }
}

QVariant KumppanitRoute::put(const QString &polku, const QVariant &data)
{
    QVariantMap map = data.toMap();
    QVariantMap kopio(map);

    int id = polku.toInt();
    kopio.insert("id", id);

    QString nimi = map.take("nimi").toString();
    QString alvtunnus = map.take("alvtunnus").toString();
    QVariantList iban = map.take("iban").toList();
    QVariantList ryhmat = map.take("ryhmat").toList();

    map.remove("menotili");
    map.remove("tulotili");

    QSqlQuery kysely(db());

    db().transaction();

    kysely.prepare("INSERT INTO Kumppani (id,nimi,alvtunnus,json) VALUES (?,?,?,?)"
                   "ON CONFLICT (id) DO UPDATE SET nimi=EXCLUDED.nimi, alvtunnus=EXCLUDED.alvtunnus, json=EXCLUDED.json");
    kysely.addBindValue(id);
    kysely.addBindValue(nimi);
    kysely.addBindValue(alvtunnus);
    kysely.addBindValue( mapToJson(map) );
    if(!kysely.exec()) {
        db().rollback();
        throw SQLiteVirhe(kysely);
    }

    kysely.prepare(QStringLiteral("DELETE FROM KumppaniIban WHERE kumppani=?"));
    kysely.addBindValue(id);
    kysely.exec();

    kysely.prepare("INSERT INTO KumppaniIban (kumppani,iban) VALUES (?,?) ON CONFLICT (iban) DO UPDATE SET kumppani=EXCLUDED.kumppani");
    for(const QVariant& var : qAsConst( iban )) {
        kysely.addBindValue(id);
        kysely.addBindValue(var.toString());
        if(!kysely.exec()) {
            db().rollback();
            throw SQLiteVirhe(kysely);
        }
    }

    kysely.prepare(QStringLiteral("DELETE FROM KumppaniRyhmassa WHERE kumppani=?"));
    kysely.addBindValue(id);
    kysely.exec();

    kysely.prepare("INSERT INTO KumppaniRyhmassa (kumppani,ryhma) VALUES (?,?)");
    for( const QVariant& ryhma : qAsConst( ryhmat )) {
        kysely.addBindValue(id);
        kysely.addBindValue(ryhma.toInt());
        if(!kysely.exec()) {
            db().rollback();
            throw SQLiteVirhe(kysely);
        }
    }

    db().commit();

    return kopio;
}

QVariant KumppanitRoute::doDelete(const QString &polku)
{
    QSqlQuery kysely(db());
    kysely.prepare(QStringLiteral("DELETE FROM Kumppani WHERE id=?"));
    kysely.addBindValue(polku.toInt());
    kysely.exec();
    return QVariant();

}

int KumppanitRoute::kumppaninLisays(QVariantMap &map, QSqlQuery &kysely)
{
    QString nimi = map.take("nimi").toString();
    QString alvtunnus = map.take("alvtunnus").toString();
    QVariantList iban = map.take("iban").toList();
    QVariantList ryhmat = map.take("ryhmat").toList();

    kysely.prepare("INSERT INTO Kumppani (nimi,alvtunnus,json) VALUES (?,?,?)");
    kysely.addBindValue(nimi);
    kysely.addBindValue(alvtunnus);
    kysely.addBindValue( mapToJson(map) );
    if(!kysely.exec()) {
        return 0;
    }

    int id = kysely.lastInsertId().toInt();

    kysely.prepare("INSERT INTO KumppaniIban (kumppani,iban) VALUES (?,?) ON CONFLICT (iban) DO UPDATE SET kumppani=EXCLUDED.kumppani");
    for(const QVariant& var : qAsConst( iban )) {
        kysely.addBindValue(id);
        kysely.addBindValue(var.toString());
        if(!kysely.exec()) {
            return 0;
        }
    }

    kysely.prepare("INSERT INTO KumppaniRyhmassa (kumppani,ryhma) VALUES (?,?)");
    for( const QVariant& ryhma : qAsConst( ryhmat )) {
        kysely.addBindValue(id);
        kysely.addBindValue(ryhma.toInt());
        if(!kysely.exec()) {
            return 0;
        }
    }
    return id;

}

QVariant KumppanitRoute::yhdista(const QVariantMap& data)
{
    int vanha = data.value("vanha").toInt();
    int uusi = data.value("uusi").toInt();

    QSqlQuery kysely(db());
    db().transaction();

    kysely.prepare(QStringLiteral("UPDATE Vienti SET kumppani=? WHERE kumppani=?"));
    kysely.addBindValue(uusi);
    kysely.addBindValue(vanha);
    kysely.exec();

    kysely.prepare(QStringLiteral("UPDATE Tosite SET kumppani=? WHERE kumppani=?"));
    kysely.addBindValue(uusi);
    kysely.addBindValue(vanha);
    kysely.exec();

    kysely.prepare(QStringLiteral("DELETE FROM KumppaniIban WHERE kumppani=?"));
    kysely.addBindValue(vanha);
    kysely.exec();

    kysely.prepare(QStringLiteral("DELETE FROM Kumppani WHERE id=?"));
    kysely.addBindValue(vanha);
    kysely.exec();

    db().commit();
    return QVariant();
}
