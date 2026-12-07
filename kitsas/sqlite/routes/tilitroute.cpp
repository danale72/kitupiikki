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
#include "tilitroute.h"

#include <QSqlQuery>

TilitRoute::TilitRoute(SqlModel *model) :
    SQLiteRoute(model, "/tilit")
{

}

QVariant TilitRoute::put(const QString &osoite, const QVariant &data)
{
    QVariantMap map = data.toMap();
    QSqlQuery query( db());
    QString tyyppi = map.take("tyyppi").toString();

    if( osoite.contains('/')) {
        int kautta = osoite.indexOf('/');
        int numero = osoite.left(kautta).toInt();
        int taso = osoite.mid(kautta+1).toInt();

        map.take("numero");
        map.take("tyyppi");

        query.prepare("INSERT INTO Otsikko (numero, taso, json, muokattu) VALUES "
                      "(?,?,?,CURRENT_TIMESTAMP) "
                      "ON CONFLICT(numero,taso) DO UPDATE SET "
                      "json=EXCLUDED.json, muokattu=CURRENT_TIMESTAMP");
        query.addBindValue(numero);
        query.addBindValue( taso );
        query.addBindValue( mapToJson(map) );
    } else {
        int numero = map.take("numero").toInt();
        query.prepare("INSERT INTO Tili (numero, tyyppi, iban, json, muokattu) VALUES "
                      "(?,?,?,?,CURRENT_TIMESTAMP) "
                      "ON CONFLICT(numero) DO UPDATE SET "
                      "tyyppi=EXCLUDED.tyyppi, iban=EXCLUDED.iban, json=EXCLUDED.json, muokattu=CURRENT_TIMESTAMP");
        query.addBindValue(numero);
        query.addBindValue(tyyppi);
        query.addBindValue(map.take("iban"));
        query.addBindValue( mapToJson(map) );
    }
    query.exec();

    return QVariant();
}

QVariant TilitRoute::doDelete(const QString &polku)
{
    QSqlQuery kysely( db() );
    if( polku.contains('/')) {
        kysely.prepare(QStringLiteral("DELETE FROM Otsikko WHERE numero=? AND taso=?"));
        kysely.addBindValue(polku.left(polku.indexOf('/')).toInt());
        kysely.addBindValue(polku.mid(polku.indexOf('/')+1).toInt());
        kysely.exec();
    } else {
        kysely.prepare(QStringLiteral("DELETE FROM Tili WHERE numero=?"));
        kysely.addBindValue(polku.toInt());
        kysely.exec();
    }
    return QVariant();
}
