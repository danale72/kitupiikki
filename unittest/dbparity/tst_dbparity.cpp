/*
   Copyright (C) 2026 Kitsas contributors

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
*/
#include "testdb.h"

#include "db/kirjanpito.h"
#include "db/kohdennus.h"
#include "db/tili.h"
#include "db/tilimodel.h"
#include "db/tositetyyppimodel.h"
#include "kitsas.h"
#include "kieli/kielet.h"
#include "model/tosite.h"
#include "model/tositevienti.h"
#include "model/tositeviennit.h"
#include "maaritys/perusvalinnat.h"
#include "tools/kpdateedit.h"
#include "postgres/postgresmodel.h"
#include "postgres/sqlitetuoja.h"
#include "selaus/selausmodel.h"
#include "sql/sqlalustaja.h"
#include "sqlite/sqlitemodel.h"
#include "uusikirjanpito/uusivelho.h"

#include <QApplication>
#include <QCryptographicHash>
#include <QFile>
#include <QJsonDocument>
#include <QProcessEnvironment>
#include <QSet>
#include <QSqlError>
#include <QSqlQuery>
#include <QUrl>
#include <QUrlQuery>
#include <QtTest>
#include <functional>

class DbParityTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanupTestCase();

    void sqlFiles_sameTables();
    void sqlFiles_sameColumns();
    void sqlFiles_identityIsTheOnlyNormalizedDifference();

    void liveSchema_sameTables();
    void liveSchema_sameColumns();
    void liveSchema_sameSeedRows();
    void indeksit_luodaanJaPoistetaanAvattaessa();
    void sqlite_pragmatAsetetaanAvattaessa();

    void binding_jsonAsStringRoundtripsOnBoth();
    void binding_jsonAsByteArrayRejectedOnPostgresJsonb();
    void binding_liiteByteArrayRoundtrips();
    void binding_lastInsertId();

    void constraints_vientiCheck();
    void constraints_kohdennusTyyppi();
    void constraints_cascadeDeleteTosite();
    void constraints_restrictDeleteTiliInUse();
    void constraints_liiteUniqueRooli();
    void constraints_onConflictUpsert();

    void route_asetukset();
    void route_tilit();
    void route_init();
    void uusiKirjanpito_velhonMuotoisillaTiedoillaTilikaudetOvatEhjat();
    void velho_postgresPolkuKulkeeTilikausisivunKautta();
    void velho_otsikoidenMaaraTunnistaaOtsikottomanKartan();
    void postgresUusiKirjanpito_yhteyttaEiVaihdetaKeskenLuonnin();
    void postgresUusiKirjanpito_epaonnistuminenEiJataMitaan();
    void route_kohdennukset();
    void route_ryhmat();
    void route_kumppanit();
    void route_kumppanitHakuIbanillaJaAlvtunnuksella();
    void route_kumppanitHakuEiTulkitseLainausmerkkiaSqliksi();
    void route_tuotteet();
    void route_budjetti();
    void route_budjettiKohdennuksella();
    void route_budjettiPolkuEiTulkitseLainausmerkkiaSqliksi();
    void route_vakioviitteet();
    void route_liitteet();
    void route_kirjanpidonLiiteTallentuuJaSailyySuljettaessa();
    void route_kirjanpidonLiiteLoytaaVanhanTosite0Rivin();
    void route_asetuksetPoistoNullArvolla();
    void route_asetuksetPoistoAvaimellaJossaLainausmerkki();
    void route_tositeLogic();
    void route_tositeKumppaniLoytyyAlvtunnuksellaJaIbanilla();
    void route_tositeKumppaniLoytyyNimellaJossaLainausmerkki();
    void route_tositeSarjallaOmaTunnistesarja();
    void route_tositeSarjaJossaLainausmerkkiSailyyOmassaSarjassaan();
    void route_viennitSuodattaaTilinJaPaivamaaran();
    void route_viennitPaivamaaraEiTulkitseLainausmerkkiaSqliksi();
    void route_viennitVastatilitMonelleTositteelle();
    void route_tositteetSuodatusEiTulkitseLainausmerkkiaSqliksi();
    void route_tositePoistaaVanhatViennitJaLiittaaLiitteetInListalla();
    void route_myyntilaskutPaivamaaraEiTulkitseLainausmerkkiaSqliksi();
    void route_ostolaskutPaivamaaraEiTulkitseLainausmerkkiaSqliksi();
    void route_asiakkaatToimittajatLaskutAlv();
    void route_saldotSisaltaaViisinumeroisenVelkatilin();
    void route_saldotYhdellaKyselyllaTulostiliJaKustannuspaikat();
    void route_tilikaudetLuvutJaNumerointi();
    void route_tositeLokiTilannekuvaHaetaanErikseen();
    void route_tositeVainViennit();
    void route_tositeTallennusPalauttaaTunnisteetTaiKokoTositteen();
    void route_tositeListaLiitteetJaSumma();
    void selaus_sqliteRivitVastaavatViennitReittia();
    void selaus_sqlitePaivamaaraEiTulkitseLainausmerkkiaSqliksi();
    void route_tuontitulkkiLoytaaViitteettomanEran();
    void route_tuontitulkkiLoytaaKumppaninIbanilla();
    void route_tuontitulkkiIbanEiTulkitseLainausmerkkiaSqliksi();
    void route_tuontitulkkiNimiJossaLainausmerkkiLoytyy();
    void route_taseErittelyEratJaMuutokset();
    void route_kumppaniValimuistiTyhjeneeKirjanpidonVaihtuessa();
    void route_eratListaaAvoimetTaseEratMolemmissa();
    void route_alvIlmoituksenMuokkausTunnistetaan();
    void route_veroTositeViiteJaJsonKulkevatMolemmissa();
    void route_veroLahetysvarausEstaaRinnakkaisen();

    void tositeViennit_kaannettyOstoKirjaaVeronJaVahennyksenTilinValinnassa();
    void tositeViennit_kaannetynOstonPoistettuVeroEiPalaa();
    void perusvalinnat_eiMuokattuHetiAvattaessa_data();
    void perusvalinnat_eiMuokattuHetiAvattaessa();

    void sqliteTuoja_kopioiKaikkiTaulut();
    void sqliteTuoja_hylkaaVaarinVersioidunTiedoston();

    void postgresLuoTietokanta_paallekkainenNimiAntaaTunnistettavanVirhekoodin();
    void postgresTietokantaOlemassa_tunnistaaOlemassaOlevanKannan();
    void postgresLuoTietokanta_olemassaOlevaaKitsasKantaaEiPoisteta();
    void postgresTuoSqlitesta_siivoaaEpaonnistuneenTuonninJaljet();

private:
    bool avaaKaannetynOstonKirjanpito();
    void vertaa(const QVariant& sqlite, const QVariant& postgres, const QString& konteksti = QString());
    QVariant suoritaMolemmissa(const std::function<QVariant()>& toiminto);

    int lisaaTosite(const QString& otsikko, int tyyppi = TositeTyyppi::TULO,
        const QVariantList& viennit = {}, int kumppani = 0);
    QByteArray sha256(const QByteArray& data) const;

    TestDb db_;
};

void DbParityTest::initTestCase()
{
    static char appName[] = "dbparity";
    static char* argv[] = { appName, nullptr };
    static int argc = 1;
    new QApplication(argc, argv);

    QVERIFY2(QFile::exists(TestDb::sqliteLuoSqlPolku()),
        qPrintable(TestDb::sqliteLuoSqlPolku()));
    QVERIFY2(QFile::exists(TestDb::postgresLuoSqlPolku()),
        qPrintable(TestDb::postgresLuoSqlPolku()));
    QVERIFY2(QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE")),
        "QSQLITE driver is not available");

    Kielet::alustaKielet(QStringLiteral(":/tr/tulkki.json"));
    Kirjanpito::asetaInstanssi(new Kirjanpito(db_.portablePolku()));

    QVERIFY(db_.alusta());
    if (!db_.postgresKaytossa()) {
        const bool vaaditaan = QProcessEnvironment::systemEnvironment()
                                   .contains(QStringLiteral("KITSAS_REQUIRE_POSTGRES"));
        const QString viesti = QStringLiteral("PostgreSQL is not available: %1").arg(db_.postgresVirhe());
        if (vaaditaan)
            QFAIL(qPrintable(viesti));
        qWarning() << viesti;
    }
}

void DbParityTest::cleanupTestCase()
{
    db_.sulje();
}

void DbParityTest::vertaa(const QVariant& sqlite, const QVariant& postgres, const QString& konteksti)
{
    const QVariant a = TestDb::normalisoi(sqlite);
    const QVariant b = TestDb::normalisoi(postgres);
    if (a != b) {
        const QString viesti = QStringLiteral("%1\nSQLite: %2\nPostgres: %3")
                                   .arg(konteksti,
                                       QString::fromUtf8(QJsonDocument::fromVariant(a).toJson()),
                                       QString::fromUtf8(QJsonDocument::fromVariant(b).toJson()));
        QFAIL(qPrintable(viesti));
    }
}

QVariant DbParityTest::suoritaMolemmissa(const std::function<QVariant()>& toiminto)
{
    if (!db_.postgresKaytossa()) {
        QTest::qSkip("PostgreSQL is not available (start docker compose or set KITSAS_PG_* )",
            __FILE__, __LINE__);
        return {};
    }
    if (!QTest::qVerify(db_.avaaSqlite(), "db_.avaaSqlite()", "", __FILE__, __LINE__))
        return {};
    const QVariant sqlite = toiminto();
    db_.sulje();
    if (!QTest::qVerify(db_.avaaPostgres(), "db_.avaaPostgres()", "", __FILE__, __LINE__))
        return {};
    const QVariant postgres = toiminto();
    db_.sulje();
    vertaa(sqlite, postgres);
    return sqlite;
}

int DbParityTest::lisaaTosite(const QString& otsikko, int tyyppi, const QVariantList& viennit, int kumppani)
{
    QVariantMap map;
    map.insert(QStringLiteral("pvm"), QDate(2019, 3, 1));
    map.insert(QStringLiteral("tyyppi"), tyyppi);
    map.insert(QStringLiteral("tila"), Tosite::KIRJANPIDOSSA);
    map.insert(QStringLiteral("otsikko"), otsikko);
    if (kumppani)
        map.insert(QStringLiteral("kumppani"), kumppani);
    if (!viennit.isEmpty())
        map.insert(QStringLiteral("viennit"), viennit);
    return db_.kysy(QStringLiteral("/tositteet"), KpKysely::POST, map).toMap().value(QStringLiteral("id")).toInt();
}

QByteArray DbParityTest::sha256(const QByteArray& data) const
{
    return QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex();
}

void DbParityTest::sqlFiles_sameTables()
{
    const QString sqliteSql = TestDb::lueTiedosto(TestDb::sqliteLuoSqlPolku());
    const QString pgSql = TestDb::lueTiedosto(TestDb::postgresLuoSqlPolku());
    QCOMPARE(TestDb::luoSqlTaulut(sqliteSql), TestDb::luoSqlTaulut(pgSql));
    QStringList odotetut = TestDb::kTables;
    odotetut.sort(Qt::CaseInsensitive);
    QCOMPARE(TestDb::luoSqlTaulut(sqliteSql), odotetut);
}

void DbParityTest::sqlFiles_sameColumns()
{
    const QVariantMap sqlite = TestDb::luoSqlSarakkeet(TestDb::lueTiedosto(TestDb::sqliteLuoSqlPolku()));
    const QVariantMap postgres = TestDb::luoSqlSarakkeet(TestDb::lueTiedosto(TestDb::postgresLuoSqlPolku()));
    QStringList sqliteKeys = sqlite.keys();
    QStringList postgresKeys = postgres.keys();
    sqliteKeys.sort();
    postgresKeys.sort();
    QCOMPARE(sqliteKeys, postgresKeys);
    for (auto it = sqlite.constBegin(); it != sqlite.constEnd(); ++it)
        QCOMPARE(it.value().toStringList(), postgres.value(it.key()).toStringList());
}

void DbParityTest::sqlFiles_identityIsTheOnlyNormalizedDifference()
{
    QString sqlite = TestDb::normalisoiKaavioSql(TestDb::lueTiedosto(TestDb::sqliteLuoSqlPolku()));
    QString postgres = TestDb::normalisoiKaavioSql(TestDb::lueTiedosto(TestDb::postgresLuoSqlPolku()));
    QCOMPARE(sqlite, postgres);
}

void DbParityTest::liveSchema_sameTables()
{
    const auto toiminto = [this]() -> QVariant {
        QStringList nimet = TestDb::taulut(db_.sql());
        for (QString& n : nimet)
            n = n.toLower();
        nimet.sort();
        return nimet;
    };
    suoritaMolemmissa(toiminto);
}

void DbParityTest::liveSchema_sameColumns()
{
    const auto toiminto = [this]() -> QVariant {
        QVariantMap map;
        for (const QString& taulu : TestDb::kTables)
            map.insert(taulu.toLower(), TestDb::sarakkeet(db_.sql(), taulu));
        return map;
    };
    suoritaMolemmissa(toiminto);
}

void DbParityTest::liveSchema_sameSeedRows()
{
    const auto toiminto = [this]() -> QVariant {
        QVariantMap map;
        map.insert(QStringLiteral("kohdennus"),
            TestDb::dump(db_.sql(), QStringLiteral("SELECT id, tyyppi, json FROM Kohdennus ORDER BY id")));
        map.insert(QStringLiteral("kumppani"),
            TestDb::dump(db_.sql(), QStringLiteral("SELECT nimi, alvtunnus, json FROM Kumppani ORDER BY id")));
        map.insert(QStringLiteral("iban"),
            TestDb::dump(db_.sql(), QStringLiteral("SELECT iban FROM KumppaniIban ORDER BY iban")));
        return map;
    };
    suoritaMolemmissa(toiminto);
}

void DbParityTest::indeksit_luodaanJaPoistetaanAvattaessa()
{
    // Uudessa kannassa luo.sql luo lisäindeksit; vanhassa kannassa SqlModel::varmistaIndeksit
    // luo puuttuvat ja poistaa tarpeettomat avattaessa
    const auto indeksit = [this]() {
        QSqlQuery q(db_.sql());
        if (db_.sql().driverName() == QLatin1String("QPSQL"))
            q.exec(QStringLiteral("SELECT indexname FROM pg_indexes WHERE schemaname = current_schema()"));
        else
            q.exec(QStringLiteral("SELECT name FROM sqlite_master WHERE type='index'"));
        QSet<QString> nimet;
        while (q.next())
            nimet.insert(q.value(0).toString().toLower());
        return nimet;
    };
    const auto tila = [&indeksit]() {
        const QSet<QString> nimet = indeksit();
        QVariantMap map;
        for (const auto& indeksi : SqlModel::lisaIndeksit())
            map.insert(indeksi.first, nimet.contains(indeksi.first));
        for (const QString& nimi : SqlModel::poistetutIndeksit())
            map.insert(nimi, nimet.contains(nimi));
        return map;
    };

    const auto toiminto = [this, &tila]() -> QVariant {
        QVariantMap tulos;
        tulos.insert(QStringLiteral("uusi"), tila());

        {
            // Kysely on suljettava ennen kannan sulkemista: SQLiten exclusive-lukko
            // jää muuten voimaan ja indeksin poisto avattaessa epäonnistuu.
            QSqlQuery q(db_.sql());
            for (const auto& indeksi : SqlModel::lisaIndeksit())
                q.exec(QStringLiteral("DROP INDEX %1").arg(indeksi.first));
            q.exec(QStringLiteral("CREATE INDEX liite_tosite ON Liite (tosite)"));
            q.exec(QStringLiteral("CREATE INDEX rivi_tosite ON Rivi (tosite)"));
        }
        tulos.insert(QStringLiteral("vanha"), tila());

        if (!QTest::qVerify(db_.avaaUudelleen(), "db_.avaaUudelleen()", "", __FILE__, __LINE__))
            return {};
        tulos.insert(QStringLiteral("avattu"), tila());
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    for (const QString& vaihe : { QStringLiteral("uusi"), QStringLiteral("avattu") }) {
        const QVariantMap map = tulos.value(vaihe).toMap();
        for (const auto& indeksi : SqlModel::lisaIndeksit())
            QVERIFY2(map.value(indeksi.first).toBool(), qPrintable(vaihe + ": " + indeksi.first));
        for (const QString& nimi : SqlModel::poistetutIndeksit())
            QVERIFY2(!map.value(nimi).toBool(), qPrintable(vaihe + ": " + nimi));
    }
    const QVariantMap vanha = tulos.value(QStringLiteral("vanha")).toMap();
    for (const auto& indeksi : SqlModel::lisaIndeksit())
        QVERIFY2(!vanha.value(indeksi.first).toBool(), qPrintable(indeksi.first));
    for (const QString& nimi : SqlModel::poistetutIndeksit())
        QVERIFY2(vanha.value(nimi).toBool(), qPrintable(nimi));
}

void DbParityTest::sqlite_pragmatAsetetaanAvattaessa()
{
    QVERIFY(db_.avaaSqlite());
    const auto pragma = [this](const QString& nimi) {
        QSqlQuery q(db_.sql());
        q.exec(QStringLiteral("PRAGMA %1").arg(nimi));
        return q.next() ? q.value(0).toString().toLower() : QString();
    };
    QCOMPARE(pragma(QStringLiteral("journal_mode")), QStringLiteral("wal"));
    QCOMPARE(pragma(QStringLiteral("synchronous")), QStringLiteral("1")); // NORMAL
    QCOMPARE(pragma(QStringLiteral("temp_store")), QStringLiteral("2")); // MEMORY
    QCOMPARE(pragma(QStringLiteral("cache_size")), QStringLiteral("-16000"));
    QCOMPARE(pragma(QStringLiteral("foreign_keys")), QStringLiteral("1"));
    db_.sulje();
}

void DbParityTest::binding_jsonAsStringRoundtripsOnBoth()
{
    const auto toiminto = [this]() -> QVariant {
        QVariantMap kumppani { { QStringLiteral("nimi"), QStringLiteral("Json Oy") },
            { QStringLiteral("osoite"), QStringLiteral("äöå") } };
        db_.kysy(QStringLiteral("/kumppanit"), KpKysely::POST, kumppani);
        return TestDb::dump(db_.sql(), QStringLiteral("SELECT nimi, json FROM Kumppani WHERE nimi='Json Oy'"));
    };
    suoritaMolemmissa(toiminto);
}

void DbParityTest::binding_jsonAsByteArrayRejectedOnPostgresJsonb()
{
    if (!db_.postgresKaytossa())
        QSKIP("PostgreSQL is not available (start docker compose or set KITSAS_PG_* )");
    const QByteArray json = QJsonDocument::fromVariant(QVariantMap { { QStringLiteral("x"), 1 } })
                                .toJson(QJsonDocument::Compact);
    auto insertByteArray = [&json](QSqlDatabase sql) {
        QSqlQuery q(sql);
        q.prepare(QStringLiteral("INSERT INTO Tositeloki(tosite, tila, data) VALUES (NULL, 100, ?)"));
        q.addBindValue(json);
        return q.exec();
    };

    QVERIFY(db_.avaaSqlite());
    QVERIFY2(insertByteArray(db_.sql()), "SQLite should accept a QByteArray json bind");
    db_.sulje();

    QVERIFY(db_.avaaPostgres());
    QVERIFY2(!insertByteArray(db_.sql()),
        "Postgres jsonb must reject a QByteArray/bytea bind");
    db_.sulje();
}

void DbParityTest::binding_liiteByteArrayRoundtrips()
{
    const QByteArray pdf("%PDF-1.4 test");
    const QString odotettuSha = QString::fromLatin1(sha256(pdf));
    const auto toiminto = [this, pdf]() -> QVariant {
        const int tosite = lisaaTosite(QStringLiteral("Liite"));
        QMap<QString, QString> meta;
        meta.insert(QStringLiteral("Filename"), QStringLiteral("kuitti.pdf"));
        meta.insert(QStringLiteral("Content-type"), QStringLiteral("application/pdf"));
        db_.lahetaTiedosto(QStringLiteral("/liitteet/%1").arg(tosite), pdf, meta);
        return TestDb::dump(db_.sql(), QStringLiteral("SELECT nimi, tyyppi, sha FROM Liite ORDER BY id"));
    };
    const QVariantList rivit = suoritaMolemmissa(toiminto).toList();
    QCOMPARE(rivit.value(0).toMap().value(QStringLiteral("sha")).toString(), odotettuSha);
}

void DbParityTest::binding_lastInsertId()
{
    const auto toiminto = [this]() -> QVariant {
        QVariantMap ryhma { { QStringLiteral("nimi"), QStringLiteral("Hallitus") } };
        return db_.kysy(QStringLiteral("/ryhmat"), KpKysely::POST, ryhma);
    };
    const QVariant tulos = suoritaMolemmissa(toiminto);
    QVERIFY(tulos.toMap().value(QStringLiteral("id")).toInt() > 0);
}

void DbParityTest::constraints_vientiCheck()
{
    auto insertBad = [this]() {
        QSqlQuery q(db_.sql());
        q.prepare(QStringLiteral(
            "INSERT INTO Vienti(rivi,tosite,pvm,tili,debetsnt,kreditsnt) VALUES (1,?,?,?,?,?)"));
        const int tosite = lisaaTosite(QStringLiteral("x"));
        q.addBindValue(tosite);
        q.addBindValue(QDate(2019, 3, 1));
        q.addBindValue(1910);
        q.addBindValue(100);
        q.addBindValue(50);
        return q.exec();
    };
    if (!db_.postgresKaytossa())
        QSKIP("PostgreSQL is not available (start docker compose or set KITSAS_PG_* )");
    QVERIFY(db_.avaaSqlite());
    QVERIFY(!insertBad());
    db_.sulje();
    QVERIFY(db_.avaaPostgres());
    QVERIFY(!insertBad());
    db_.sulje();
}

void DbParityTest::constraints_kohdennusTyyppi()
{
    auto insertBad = [this]() {
        QSqlQuery q(db_.sql());
        return q.exec(QStringLiteral("INSERT INTO Kohdennus(tyyppi, json) VALUES (9, '{}')"));
    };
    if (!db_.postgresKaytossa())
        QSKIP("PostgreSQL is not available (start docker compose or set KITSAS_PG_* )");
    QVERIFY(db_.avaaSqlite());
    QVERIFY(!insertBad());
    db_.sulje();
    QVERIFY(db_.avaaPostgres());
    QVERIFY(!insertBad());
    db_.sulje();
}

void DbParityTest::constraints_cascadeDeleteTosite()
{
    const auto toiminto = [this]() -> QVariant {
        QVariantList viennit;
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 3, 1) },
            { QStringLiteral("tili"), 1910 },
            { QStringLiteral("debet"), 10.0 },
        });
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 3, 1) },
            { QStringLiteral("tili"), 3000 },
            { QStringLiteral("kredit"), 10.0 },
        });
        const int tosite = lisaaTosite(QStringLiteral("x"), TositeTyyppi::TULO, viennit);
        QSqlQuery q(db_.sql());
        q.exec(QStringLiteral("DELETE FROM Tosite WHERE id=%1").arg(tosite));
        QVariantMap map;
        q.exec(QStringLiteral("SELECT COUNT(*) FROM Vienti"));
        q.next();
        map.insert(QStringLiteral("vienti"), q.value(0).toInt());
        return map;
    };
    suoritaMolemmissa(toiminto);
}

void DbParityTest::constraints_restrictDeleteTiliInUse()
{
    auto yritaPoistaa = [this]() {
        QVariantList viennit;
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 3, 1) },
            { QStringLiteral("tili"), 1910 },
            { QStringLiteral("debet"), 10.0 },
        });
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 3, 1) },
            { QStringLiteral("tili"), 3000 },
            { QStringLiteral("kredit"), 10.0 },
        });
        lisaaTosite(QStringLiteral("x"), TositeTyyppi::TULO, viennit);
        QSqlQuery q(db_.sql());
        return q.exec(QStringLiteral("DELETE FROM Tili WHERE numero=1910"));
    };
    if (!db_.postgresKaytossa())
        QSKIP("PostgreSQL is not available (start docker compose or set KITSAS_PG_* )");
    QVERIFY(db_.avaaSqlite());
    QVERIFY(!yritaPoistaa());
    db_.sulje();
    QVERIFY(db_.avaaPostgres());
    QVERIFY(!yritaPoistaa());
    db_.sulje();
}

void DbParityTest::constraints_liiteUniqueRooli()
{
    auto kaksoiskappale = [this]() {
        const int tosite = lisaaTosite(QStringLiteral("x"));
        QSqlQuery q(db_.sql());
        q.prepare(QStringLiteral("INSERT INTO Liite(tosite,roolinimi,nimi,data) VALUES (?,?,?,?)"));
        q.addBindValue(tosite);
        q.addBindValue(QStringLiteral("logo"));
        q.addBindValue(QStringLiteral("a.png"));
        q.addBindValue(QByteArray("A"));
        q.exec();
        q.prepare(QStringLiteral("INSERT INTO Liite(tosite,roolinimi,nimi,data) VALUES (?,?,?,?)"));
        q.addBindValue(tosite);
        q.addBindValue(QStringLiteral("logo"));
        q.addBindValue(QStringLiteral("b.png"));
        q.addBindValue(QByteArray("B"));
        return q.exec();
    };
    if (!db_.postgresKaytossa())
        QSKIP("PostgreSQL is not available (start docker compose or set KITSAS_PG_* )");
    QVERIFY(db_.avaaSqlite());
    QVERIFY(!kaksoiskappale());
    db_.sulje();
    QVERIFY(db_.avaaPostgres());
    QVERIFY(!kaksoiskappale());
    db_.sulje();
}

void DbParityTest::constraints_onConflictUpsert()
{
    const auto toiminto = [this]() -> QVariant {
        db_.kysy(QStringLiteral("/asetukset"), KpKysely::PATCH,
            QVariantMap { { QStringLiteral("Nimi"), QStringLiteral("Yksi") } });
        db_.kysy(QStringLiteral("/asetukset"), KpKysely::PATCH,
            QVariantMap { { QStringLiteral("Nimi"), QStringLiteral("Kaksi") } });
        return db_.kysy(QStringLiteral("/asetukset")).toMap().value(QStringLiteral("Nimi"));
    };
    QCOMPARE(suoritaMolemmissa(toiminto).toString(), QStringLiteral("Kaksi"));
}

void DbParityTest::route_asetukset()
{
    const auto toiminto = [this]() -> QVariant {
        db_.kysy(QStringLiteral("/asetukset"), KpKysely::PATCH,
            QVariantMap { { QStringLiteral("Kotipaikka"), QStringLiteral("Testilä") } });
        QVariantMap asetukset = db_.kysy(QStringLiteral("/asetukset")).toMap();
        asetukset.remove(QStringLiteral("Avattu"));
        asetukset.remove(QStringLiteral("UID"));
        return asetukset;
    };
    suoritaMolemmissa(toiminto);
}

void DbParityTest::route_asetuksetPoistoNullArvolla()
{
    // PATCH null-arvolla poistaa avaimen. Kahden poiston + yhden upsertin sama
    // PATCH ei saa jättää toista avainta jäljelle (prepare+addBindValue-kertymä).
    const auto toiminto = [this]() -> QVariant {
        db_.kysy(QStringLiteral("/asetukset"), KpKysely::PATCH, QVariantMap {
                                                                    { QStringLiteral("PoistoTesti"), QStringLiteral("arvo") },
                                                                    { QStringLiteral("PoistoTesti2"), QStringLiteral("arvo2") },
                                                                    { QStringLiteral("SailyTesti"), QStringLiteral("jaa") },
                                                                });
        QVariantMap ennen = db_.kysy(QStringLiteral("/asetukset")).toMap();
        db_.kysy(QStringLiteral("/asetukset"), KpKysely::PATCH, QVariantMap {
                                                                    { QStringLiteral("PoistoTesti"), QVariant() },
                                                                    { QStringLiteral("PoistoTesti2"), QVariant() },
                                                                    { QStringLiteral("SailyTesti"), QStringLiteral("paivitetty") },
                                                                });
        QVariantMap jalkeen = db_.kysy(QStringLiteral("/asetukset")).toMap();

        QVariantMap tulos;
        tulos.insert(QStringLiteral("ennenOli"),
            ennen.contains(QStringLiteral("PoistoTesti"))
                && ennen.contains(QStringLiteral("PoistoTesti2")));
        tulos.insert(QStringLiteral("jalkeenPoissa"),
            !jalkeen.contains(QStringLiteral("PoistoTesti"))
                && !jalkeen.contains(QStringLiteral("PoistoTesti2")));
        tulos.insert(QStringLiteral("sailyi"), jalkeen.value(QStringLiteral("SailyTesti")).toString());
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QVERIFY(tulos.value(QStringLiteral("ennenOli")).toBool());
    QVERIFY(tulos.value(QStringLiteral("jalkeenPoissa")).toBool());
    QCOMPARE(tulos.value(QStringLiteral("sailyi")).toString(), QStringLiteral("paivitetty"));
}

void DbParityTest::route_asetuksetPoistoAvaimellaJossaLainausmerkki()
{
    // DELETE FROM Asetus WHERE avain=? — avain, jossa on lainausmerkki, poistuu
    // täsmälleen, eikä injektio ei-null-arvoisena saa pyyhkiä muita avaimia.
    const auto toiminto = [this]() -> QVariant {
        const QString erikois = QStringLiteral("O'BrienAvain");
        db_.kysy(QStringLiteral("/asetukset"), KpKysely::PATCH, QVariantMap {
                                                                    { erikois, QStringLiteral("erikoisarvo") },
                                                                    { QStringLiteral("SailyTesti"), QStringLiteral("jaa") },
                                                                });
        QVariantMap ennen = db_.kysy(QStringLiteral("/asetukset")).toMap();
        db_.kysy(QStringLiteral("/asetukset"), KpKysely::PATCH,
            QVariantMap { { erikois, QVariant() } });
        QVariantMap jalkeen = db_.kysy(QStringLiteral("/asetukset")).toMap();

        QVariantMap tulos;
        tulos.insert(QStringLiteral("ennenOli"), ennen.contains(erikois));
        tulos.insert(QStringLiteral("jalkeenPoissa"), !jalkeen.contains(erikois));
        tulos.insert(QStringLiteral("sailyi"), jalkeen.value(QStringLiteral("SailyTesti")).toString());
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QVERIFY(tulos.value(QStringLiteral("ennenOli")).toBool());
    QVERIFY(tulos.value(QStringLiteral("jalkeenPoissa")).toBool());
    QCOMPARE(tulos.value(QStringLiteral("sailyi")).toString(), QStringLiteral("jaa"));
}

void DbParityTest::route_tilit()
{
    const auto toiminto = [this]() -> QVariant {
        QVariantMap tili;
        tili.insert(QStringLiteral("numero"), 1920);
        tili.insert(QStringLiteral("tyyppi"), QStringLiteral("ARP"));
        tili.insert(QStringLiteral("iban"), QStringLiteral("FI2112345600000785"));
        tili.insert(QStringLiteral("nimi"), QStringLiteral("Toinen tili"));
        db_.kysy(QStringLiteral("/tilit"), KpKysely::PUT, tili);
        return db_.kysy(QStringLiteral("/init")).toMap().value(QStringLiteral("tilit"));
    };
    suoritaMolemmissa(toiminto);
}

void DbParityTest::route_init()
{
    const auto toiminto = [this]() -> QVariant {
        QVariantMap init = db_.kysy(QStringLiteral("/init")).toMap();
        init.remove(QStringLiteral("kierrot"));
        QVariantMap asetukset = init.value(QStringLiteral("asetukset")).toMap();
        asetukset.remove(QStringLiteral("Avattu"));
        asetukset.remove(QStringLiteral("UID"));
        init.insert(QStringLiteral("asetukset"), asetukset);
        return init;
    };
    suoritaMolemmissa(toiminto);
}

void DbParityTest::uusiKirjanpito_velhonMuotoisillaTiedoillaTilikaudetOvatEhjat()
{
    // Rakennetaan init-data samassa muodossa kuin UusiVelho::data() +
    // TilikausiSivu::validatePage(): oikea tilikartta, tilikausien päivät
    // ISO-merkkijonoina ja asetuksissa QDate-arvoja. Kaksi tilikautta, jolloin
    // luodaan myös tilinavaustosite.
    UusiVelho velho;
    QVERIFY(velho.lataaKartta(QStringLiteral(":/tilikartat/yritys.kitsaskartta")));
    velho.asetukset_.insert(QStringLiteral("Nimi"), QStringLiteral("Velho Oy"));
    velho.asetukset_.insert(QStringLiteral("Tilinavaus"), 2);
    velho.asetukset_.insert(QStringLiteral("TilinavausPvm"), QDate(2025, 12, 31));
    velho.asetukset_.insert(QStringLiteral("TilitPaatetty"), QStringLiteral("2025-12-31"));
    velho.asetukset_.insert(QStringLiteral("AlvAlkaa"), QDate(2026, 1, 1));
    velho.tilikaudet_ = QVariantList {
        QVariantMap { { QStringLiteral("alkaa"), QStringLiteral("2025-01-01") },
            { QStringLiteral("loppuu"), QStringLiteral("2025-12-31") } },
        QVariantMap { { QStringLiteral("alkaa"), QStringLiteral("2026-01-01") },
            { QStringLiteral("loppuu"), QStringLiteral("2026-12-31") } }
    };
    const QVariantMap alustus = velho.data();

    const auto luku = [this]() {
        QVariantMap tulos;
        tulos.insert(QStringLiteral("tilikaudet"),
            TestDb::dump(db_.sql(), QStringLiteral("SELECT alkaa, loppuu, json FROM Tilikausi ORDER BY alkaa")));
        tulos.insert(QStringLiteral("avaustosite"),
            TestDb::dump(db_.sql(), QStringLiteral("SELECT pvm, tyyppi, tila, tunniste, otsikko FROM Tosite ORDER BY id")));
        tulos.insert(QStringLiteral("tilikausiAsetukset"),
            TestDb::dump(db_.sql(), QStringLiteral("SELECT avain, arvo FROM Asetus WHERE avain IN "
                                                   "('Tilinavaus','TilinavausPvm','TilitPaatetty','AlvAlkaa') ORDER BY avain")));
        tulos.insert(QStringLiteral("tilit"),
            TestDb::dump(db_.sql(), QStringLiteral("SELECT COUNT(*) AS lkm FROM Tili")));
        tulos.insert(QStringLiteral("otsikot"),
            TestDb::dump(db_.sql(), QStringLiteral("SELECT COUNT(*) AS lkm FROM Otsikko")));
        tulos.insert(QStringLiteral("laskuSeuraavaId"),
            TestDb::dump(db_.sql(), QStringLiteral("SELECT arvo FROM Asetus WHERE avain='LaskuSeuraavaId'")));
        return tulos;
    };

    // Tilikartan yksilölliset tilit ja otsikot (yritys.kitsaskartta sisältää
    // otsikon 262/H4 kahdesti - ensimmäinen voittaa).
    QSet<int> karttaTilit;
    QSet<QPair<int, QString>> karttaOtsikot;
    for (const QVariant& var : velho.tilit_) {
        const QVariantMap tili = var.toMap();
        const QString tyyppi = tili.value(QStringLiteral("tyyppi")).toString();
        if (tyyppi.startsWith(QLatin1Char('H')))
            karttaOtsikot.insert(qMakePair(tili.value(QStringLiteral("numero")).toInt(), tyyppi));
        else
            karttaTilit.insert(tili.value(QStringLiteral("numero")).toInt());
    }
    const auto lkm = [](const QVariantMap& tulos, const QString& avain) {
        return tulos.value(avain).toList().value(0).toMap().value(QStringLiteral("lkm")).toInt();
    };

    if (!db_.postgresKaytossa()) {
        QTest::qSkip("PostgreSQL is not available", __FILE__, __LINE__);
        return;
    }
    QVERIFY(db_.avaaSqlite(alustus));
    const QVariantMap sqlite = luku();
    db_.sulje();
    QVERIFY(db_.avaaPostgres(alustus));
    const QVariantMap postgres = luku();
    db_.sulje();

    QCOMPARE(sqlite.value(QStringLiteral("tilikaudet")).toList().count(), 2);
    QCOMPARE(sqlite.value(QStringLiteral("avaustosite")).toList().count(), 1);
    QCOMPARE(postgres.value(QStringLiteral("tilikaudet")).toList().count(), 2);
    // Regressio: aleksei_kuzin-kannasta puuttuivat kaikki otsikot ja osa tileistä.
    QCOMPARE(lkm(postgres, QStringLiteral("tilit")), karttaTilit.count());
    QCOMPARE(lkm(postgres, QStringLiteral("otsikot")), karttaOtsikot.count());
    QCOMPARE(postgres.value(QStringLiteral("laskuSeuraavaId")).toList().count(), 1);
    vertaa(sqlite, postgres);
}

void DbParityTest::velho_otsikoidenMaaraTunnistaaOtsikottomanKartan()
{
    // Regressio (aleksei_kuzin, lintu_tale): tiedostosta tuotu tilikartta, josta
    // puuttuivat kaikki H-rivit, tuotti kirjanpidon ilman otsikoita. Velho
    // varoittaa, kun otsikoidenMaara() on nolla.
    UusiVelho velho;
    QVERIFY(velho.lataaKartta(QStringLiteral(":/tilikartat/yritys.kitsaskartta")));
    QCOMPARE(UusiVelho::otsikoidenMaara(velho.tilit_), 208);

    QVariantList ilmanOtsikoita;
    for (const QVariant& tili : std::as_const(velho.tilit_)) {
        if (!tili.toMap().value(QStringLiteral("tyyppi")).toString().startsWith(QLatin1Char('H')))
            ilmanOtsikoita.append(tili);
    }
    QVERIFY(!ilmanOtsikoita.isEmpty());
    QCOMPARE(UusiVelho::otsikoidenMaara(ilmanOtsikoita), 0);
}

void DbParityTest::postgresUusiKirjanpito_yhteyttaEiVaihdetaKeskenLuonnin()
{
    if (!db_.postgresKaytossa())
        QSKIP("PostgreSQL is not available (start docker compose or set KITSAS_PG_* )");

    // Regressio (2026-09-20, asiakas aleksei_kuzin): luonnin aikana pyörinyt
    // tapahtumasilmukka päästi aloitussivun asiakaslistan napsautuksen
    // PostgresModel::avaa():an, joka avasi jaetun yhteyden toiseen asiakkaaseen,
    // ja luonnin loput INSERTit ohjautuivat sinne. Varauksen aikana yhteyttä ei
    // saa vaihtaa eikä sulkea.
    QVERIFY(db_.avaaPostgres());
    PostgresModel* malli = kp()->postgres();
    const QString kanta = TestDb::postgresYhteys().database;
    const auto nykyinenKanta = [malli]() {
        QSqlQuery q(malli->tietokanta());
        return q.exec(QStringLiteral("SELECT current_database()")) && q.next()
            ? q.value(0).toString()
            : QString();
    };
    QCOMPARE(nykyinenKanta(), kanta);
    {
        PostgresModel::KirjoitusVaraus varaus(malli);
        QVERIFY2(!malli->avaa(TestDb::postgresYhteys().asiakasYhteys(QStringLiteral("postgres")), false),
            "avaa() vaihtoi yhteyden kesken kirjanpidon luonnin");
        QCOMPARE(nykyinenKanta(), kanta);
        malli->sulje();
        QVERIFY2(malli->tietokanta().isOpen(), "sulje() sulki yhteyden kesken kirjanpidon luonnin");
        QCOMPARE(nykyinenKanta(), kanta);
    }
    db_.sulje();
}

void DbParityTest::postgresUusiKirjanpito_epaonnistuminenEiJataMitaan()
{
    if (!db_.postgresKaytossa())
        QSKIP("PostgreSQL is not available (start docker compose or set KITSAS_PG_* )");

    // Kaksi tilikautta samalla päättymispäivällä rikkoo Tilikausi.loppuu-
    // yksilöllisyyden vasta kun asetukset ja koko tilikartta on jo kirjoitettu.
    // Aiemmin virhe ohitettiin hiljaa ja syntyi kirjanpito ilman tilikautta;
    // nyt luonnin pitää epäonnistua ja koko tapahtuman perua.
    QVariantMap alustus = TestDb::initials();
    QVariantMap init = alustus.value(QStringLiteral("init")).toMap();
    init.insert(QStringLiteral("tilikaudet"), QVariantList { QVariantMap { { QStringLiteral("alkaa"), QStringLiteral("2026-01-01") }, { QStringLiteral("loppuu"), QStringLiteral("2026-12-31") } }, QVariantMap { { QStringLiteral("alkaa"), QStringLiteral("2026-06-01") }, { QStringLiteral("loppuu"), QStringLiteral("2026-12-31") } } });
    alustus.insert(QStringLiteral("init"), init);

    QVERIFY2(!db_.avaaPostgres(alustus), "Rikkinäisellä init-datalla luonnin pitäisi epäonnistua");

    // Kutsuja ei pyytänyt pudotusta (TestDb loi kannan itse), joten kanta jää,
    // mutta tapahtuma on peruttu: kaaviota ei ole lainkaan.
    const PostgresYhteys yhteys = TestDb::postgresYhteys();
    {
        QSqlDatabase tarkistus = QSqlDatabase::addDatabase(QStringLiteral("QPSQL"), QStringLiteral("LUONTIVIRHE_TARKISTUS"));
        tarkistus.setHostName(yhteys.host);
        tarkistus.setPort(yhteys.port);
        tarkistus.setDatabaseName(yhteys.database);
        tarkistus.setUserName(yhteys.username);
        tarkistus.setPassword(yhteys.password);
        QVERIFY(tarkistus.open());
        QSqlQuery q(tarkistus);
        QVERIFY(q.exec(QStringLiteral("SELECT to_regclass('asetus') IS NULL AND to_regclass('tili') IS NULL")));
        QVERIFY(q.next());
        QVERIFY2(q.value(0).toBool(), "Epäonnistunut luonti jätti kaavion tai tietoja kantaan");
        tarkistus.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("LUONTIVIRHE_TARKISTUS"));
    db_.sulje();
}

void DbParityTest::velho_postgresPolkuKulkeeTilikausisivunKautta()
{
    // Ajetaan velhoa samoin kuin UusiVelho::uusiPostgresAsiakas() (alkaa
    // VARMISTA-sivulta, "postgres" päällä) mutta ilman modaalista exec()-kutsua.
    UusiVelho velho;
    velho.setField(QStringLiteral("pilveen"), false);
    velho.setField(QStringLiteral("postgres"), true);
    velho.setField(QStringLiteral("pgHost"), QStringLiteral("localhost"));
    velho.setField(QStringLiteral("pgPort"), 5432);
    velho.setField(QStringLiteral("pgDatabase"), QStringLiteral("asiakas"));
    velho.setField(QStringLiteral("nimi"), QStringLiteral("Velho Oy"));
    velho.setStartId(UusiVelho::VARMISTA);
    velho.restart();

    QList<int> kaydyt;
    for (int i = 0; i < 20 && velho.currentId() != UusiVelho::LOPPU; ++i) {
        kaydyt.append(velho.currentId());
        const int ennen = velho.currentId();
        velho.next();
        if (velho.currentId() == ennen)
            break;
    }
    qInfo() << "Velhon sivut:" << kaydyt << "loppui sivulle" << velho.currentId();
    QVERIFY2(kaydyt.contains(UusiVelho::TILIKAUSI), "Velho ohitti tilikausisivun");
    QCOMPARE(velho.tilikaudet_.count(), 2);
    QCOMPARE(velho.data().value(QStringLiteral("init")).toMap().value(QStringLiteral("tilikaudet")).toList().count(), 2);
}

void DbParityTest::route_kohdennukset()
{
    const auto toiminto = [this]() -> QVariant {
        QVariantMap kpMap;
        kpMap.insert(QStringLiteral("tyyppi"), Kohdennus::KUSTANNUSPAIKKA);
        kpMap.insert(QStringLiteral("nimi"), QStringLiteral("Hallinto"));
        const QVariantMap luotu = db_.kysy(QStringLiteral("/kohdennukset"), KpKysely::POST, kpMap).toMap();
        QVariantMap projekti;
        projekti.insert(QStringLiteral("tyyppi"), Kohdennus::PROJEKTI);
        projekti.insert(QStringLiteral("kuuluu"), luotu.value(QStringLiteral("id")));
        projekti.insert(QStringLiteral("nimi"), QStringLiteral("Remontti"));
        db_.kysy(QStringLiteral("/kohdennukset"), KpKysely::POST, projekti);
        return db_.kysy(QStringLiteral("/kohdennukset"));
    };
    suoritaMolemmissa(toiminto);
}

void DbParityTest::route_ryhmat()
{
    const auto toiminto = [this]() -> QVariant {
        QVariantMap ryhma { { QStringLiteral("nimi"), QStringLiteral("VIP") } };
        const QVariantMap luotu = db_.kysy(QStringLiteral("/ryhmat"), KpKysely::POST, ryhma).toMap();
        ryhma.insert(QStringLiteral("nimi"), QStringLiteral("VVIP"));
        db_.kysy(QStringLiteral("/ryhmat/%1").arg(luotu.value(QStringLiteral("id")).toInt()),
            KpKysely::PUT, ryhma);
        const QVariant lista = db_.kysy(QStringLiteral("/ryhmat"));
        db_.kysy(QStringLiteral("/ryhmat/%1").arg(luotu.value(QStringLiteral("id")).toInt()),
            KpKysely::DELETE);
        QVariantMap map;
        map.insert(QStringLiteral("ennen"), lista);
        map.insert(QStringLiteral("jalkeen"), db_.kysy(QStringLiteral("/ryhmat")));
        return map;
    };
    suoritaMolemmissa(toiminto);
}

void DbParityTest::route_kumppanit()
{
    const auto toiminto = [this]() -> QVariant {
        QVariantMap ryhma { { QStringLiteral("nimi"), QStringLiteral("Asiakkaat") } };
        const int ryhmaId = db_.kysy(QStringLiteral("/ryhmat"), KpKysely::POST, ryhma)
                                .toMap()
                                .value(QStringLiteral("id"))
                                .toInt();
        QVariantMap asiakas;
        asiakas.insert(QStringLiteral("nimi"), QStringLiteral("Testi Oy"));
        asiakas.insert(QStringLiteral("alvtunnus"), QStringLiteral("FI12345671"));
        asiakas.insert(QStringLiteral("iban"), QVariantList { QStringLiteral("FI2112345600000785") });
        asiakas.insert(QStringLiteral("ryhmat"), QVariantList { ryhmaId });
        asiakas.insert(QStringLiteral("osoite"), QStringLiteral("Katu 1"));
        const QVariantMap luotu = db_.kysy(QStringLiteral("/kumppanit"), KpKysely::POST, asiakas).toMap();
        return db_.kysy(QStringLiteral("/kumppanit/%1").arg(luotu.value(QStringLiteral("id")).toInt()));
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    QCOMPARE(tulos.value(QStringLiteral("nimi")).toString(), QStringLiteral("Testi Oy"));
}

void DbParityTest::route_kumppanitHakuIbanillaJaAlvtunnuksella()
{
    // GET /kumppanit?iban= ja ?alv= rakentavat merkkijonokyselyn. Kahdesta kumppanista
    // pitää löytyä juuri oikea, ja väärä tunniste ei saa palauttaa toista.
    const auto toiminto = [this]() -> QVariant {
        const QVariantMap a = db_.kysy(QStringLiteral("/kumppanit"), KpKysely::POST, QVariantMap {
                                                                                         { QStringLiteral("nimi"), QStringLiteral("Alpha Oy") },
                                                                                         { QStringLiteral("alvtunnus"), QStringLiteral("FI10000001") },
                                                                                         { QStringLiteral("iban"), QVariantList { QStringLiteral("FI2112345600000785") } },
                                                                                     })
                                  .toMap();
        const QVariantMap b = db_.kysy(QStringLiteral("/kumppanit"), KpKysely::POST, QVariantMap {
                                                                                         { QStringLiteral("nimi"), QStringLiteral("Beta Oy") },
                                                                                         { QStringLiteral("alvtunnus"), QStringLiteral("FI20000002") },
                                                                                         { QStringLiteral("iban"), QVariantList { QStringLiteral("FI5542345670000081") } },
                                                                                     })
                                  .toMap();
        if (!QTest::qVerify(a.value(QStringLiteral("id")).toInt() > 0, "alphaId", "", __FILE__, __LINE__))
            return {};
        if (!QTest::qVerify(b.value(QStringLiteral("id")).toInt() > 0, "betaId", "", __FILE__, __LINE__))
            return {};

        const QVariantMap ibanilla = db_.kysy(QStringLiteral("/kumppanit?iban=FI2112345600000785")).toMap();
        const QVariantMap alvilla = db_.kysy(QStringLiteral("/kumppanit?alv=FI20000002")).toMap();
        const QVariantMap vaaraIban = db_.kysy(QStringLiteral("/kumppanit?iban=FI0000000000000000")).toMap();
        const QVariantMap vaaraAlv = db_.kysy(QStringLiteral("/kumppanit?alv=FI99999999")).toMap();

        QVariantMap tulos;
        tulos.insert(QStringLiteral("ibanNimi"), ibanilla.value(QStringLiteral("nimi")));
        tulos.insert(QStringLiteral("ibanId"), ibanilla.value(QStringLiteral("id")).toInt());
        tulos.insert(QStringLiteral("alvNimi"), alvilla.value(QStringLiteral("nimi")));
        tulos.insert(QStringLiteral("alvId"), alvilla.value(QStringLiteral("id")).toInt());
        tulos.insert(QStringLiteral("vaaraIbanTyhja"), vaaraIban.isEmpty());
        tulos.insert(QStringLiteral("vaaraAlvTyhja"), vaaraAlv.isEmpty());
        tulos.insert(QStringLiteral("alphaId"), a.value(QStringLiteral("id")).toInt());
        tulos.insert(QStringLiteral("betaId"), b.value(QStringLiteral("id")).toInt());
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QCOMPARE(tulos.value(QStringLiteral("ibanNimi")).toString(), QStringLiteral("Alpha Oy"));
    QCOMPARE(tulos.value(QStringLiteral("ibanId")).toInt(), tulos.value(QStringLiteral("alphaId")).toInt());
    QCOMPARE(tulos.value(QStringLiteral("alvNimi")).toString(), QStringLiteral("Beta Oy"));
    QCOMPARE(tulos.value(QStringLiteral("alvId")).toInt(), tulos.value(QStringLiteral("betaId")).toInt());
    QVERIFY(tulos.value(QStringLiteral("vaaraIbanTyhja")).toBool());
    QVERIFY(tulos.value(QStringLiteral("vaaraAlvTyhja")).toBool());
}

void DbParityTest::route_kumppanitHakuEiTulkitseLainausmerkkiaSqliksi()
{
    // Parametrisoidun haun on käsiteltävä lainausmerkkiä arvona: injektioeihto
    // ei saa palauttaa kaikkia kumppaneita eikä kaataa kyselyä.
    const auto toiminto = [this]() -> QVariant {
        db_.kysy(QStringLiteral("/kumppanit"), KpKysely::POST, QVariantMap {
                                                                   { QStringLiteral("nimi"), QStringLiteral("Alpha Oy") },
                                                                   { QStringLiteral("alvtunnus"), QStringLiteral("FI10000001") },
                                                                   { QStringLiteral("iban"), QVariantList { QStringLiteral("FI2112345600000785") } },
                                                               });
        db_.kysy(QStringLiteral("/kumppanit"), KpKysely::POST, QVariantMap {
                                                                   { QStringLiteral("nimi"), QStringLiteral("Beta Oy") },
                                                                   { QStringLiteral("alvtunnus"), QStringLiteral("FI20000002") },
                                                               });

        QUrlQuery alvKysely;
        alvKysely.addQueryItem(QStringLiteral("alv"), QStringLiteral("x' OR '1'='1"));
        QUrlQuery ibanKysely;
        ibanKysely.addQueryItem(QStringLiteral("iban"), QStringLiteral("FI' OR '1'='1"));

        const QVariantMap alvInjektio = db_.kysy(
                                               QStringLiteral("/kumppanit?") + alvKysely.query(QUrl::FullyEncoded))
                                            .toMap();
        const QVariantMap ibanInjektio = db_.kysy(
                                                QStringLiteral("/kumppanit?") + ibanKysely.query(QUrl::FullyEncoded))
                                             .toMap();
        const auto kaikki = db_.kysy(QStringLiteral("/kumppanit")).toList().count();

        QVariantMap tulos;
        tulos.insert(QStringLiteral("alvTyhja"), alvInjektio.isEmpty());
        tulos.insert(QStringLiteral("ibanTyhja"), ibanInjektio.isEmpty());
        tulos.insert(QStringLiteral("kaikki"), kaikki);
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QVERIFY(tulos.value(QStringLiteral("alvTyhja")).toBool());
    QVERIFY(tulos.value(QStringLiteral("ibanTyhja")).toBool());
    QVERIFY(tulos.value(QStringLiteral("kaikki")).toInt() >= 2);
}

void DbParityTest::route_tuotteet()
{
    const auto toiminto = [this]() -> QVariant {
        QVariantMap tuote;
        tuote.insert(QStringLiteral("nimike"), QStringLiteral("Konsultointi"));
        tuote.insert(QStringLiteral("ahinta"), 100.0);
        db_.kysy(QStringLiteral("/tuotteet"), KpKysely::POST, tuote);
        return db_.kysy(QStringLiteral("/tuotteet"));
    };
    suoritaMolemmissa(toiminto);
}

void DbParityTest::route_budjetti()
{
    const auto toiminto = [this]() -> QVariant {
        QVariantMap data;
        data.insert(QStringLiteral("0"), QVariantMap { { QStringLiteral("3000"), 1234.56 } });
        db_.kysy(QStringLiteral("/budjetti/2019-01-01"), KpKysely::PUT, data);
        return db_.kysy(QStringLiteral("/budjetti/2019-01-01"));
    };
    suoritaMolemmissa(toiminto);
}

void DbParityTest::route_budjettiKohdennuksella()
{
    // polku (tilikausi) ja ?kohdennus= menevät merkkijonokyselyyn; väärä kohdennus ei
    // saa palauttaa toisen kohdennuksen summia.
    const auto toiminto = [this]() -> QVariant {
        const QVariantMap kpMap = db_.kysy(QStringLiteral("/kohdennukset"), KpKysely::POST,
                                         QVariantMap { { QStringLiteral("nimi"), QStringLiteral("Projekti A") },
                                             { QStringLiteral("tyyppi"), Kohdennus::KUSTANNUSPAIKKA } })
                                      .toMap();
        const int kpId = kpMap.value(QStringLiteral("id")).toInt();
        if (!QTest::qVerify(kpId > 0, "kpId", "", __FILE__, __LINE__))
            return {};

        QVariantMap data;
        data.insert(QStringLiteral("0"), QVariantMap { { QStringLiteral("3000"), 100.0 } });
        data.insert(QString::number(kpId), QVariantMap { { QStringLiteral("3000"), 250.0 } });
        db_.kysy(QStringLiteral("/budjetti/2019-01-01"), KpKysely::PUT, data);

        const QVariantMap yleinen = db_.kysy(QStringLiteral("/budjetti/2019-01-01?kohdennus=0")).toMap();
        const QVariantMap projektin = db_.kysy(QStringLiteral("/budjetti/2019-01-01?kohdennus=%1").arg(kpId)).toMap();
        const QVariantMap vaara = db_.kysy(QStringLiteral("/budjetti/2019-01-01?kohdennus=999999")).toMap();

        QVariantMap tulos;
        tulos.insert(QStringLiteral("yleinen"), yleinen.value(QStringLiteral("3000")).toDouble());
        tulos.insert(QStringLiteral("projekti"), projektin.value(QStringLiteral("3000")).toDouble());
        tulos.insert(QStringLiteral("vaaraTyhja"), vaara.isEmpty());
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QCOMPARE(tulos.value(QStringLiteral("yleinen")).toDouble(), 100.0);
    QCOMPARE(tulos.value(QStringLiteral("projekti")).toDouble(), 250.0);
    QVERIFY(tulos.value(QStringLiteral("vaaraTyhja")).toBool());
}

void DbParityTest::route_budjettiPolkuEiTulkitseLainausmerkkiaSqliksi()
{
    // GET/DELETE tilikausi-polussa: lainausmerkki on arvo, ei SQL-ehto. Injektio-
    // polku ei saa palauttaa oikean kauden budjettia eikä tyhjentää sitä PUT:lla.
    const auto toiminto = [this]() -> QVariant {
        QVariantMap data;
        data.insert(QStringLiteral("0"), QVariantMap { { QStringLiteral("3000"), 77.0 } });
        db_.kysy(QStringLiteral("/budjetti/2019-01-01"), KpKysely::PUT, data);

        const QString injektioPolku = QStringLiteral("2019-01-01' OR '1'='1");
        const QVariantMap injektioGet = db_.kysy(QStringLiteral("/budjetti/") + injektioPolku).toMap();
        db_.kysy(QStringLiteral("/budjetti/") + injektioPolku, KpKysely::PUT, QVariantMap());
        const QVariantMap jalkeen = db_.kysy(QStringLiteral("/budjetti/2019-01-01")).toMap();

        QVariantMap tulos;
        tulos.insert(QStringLiteral("injektioTyhja"), injektioGet.isEmpty());
        tulos.insert(QStringLiteral("oikeaSailyi"), jalkeen.value(QStringLiteral("3000")).toDouble());
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QVERIFY(tulos.value(QStringLiteral("injektioTyhja")).toBool());
    QCOMPARE(tulos.value(QStringLiteral("oikeaSailyi")).toDouble(), 77.0);
}

void DbParityTest::route_vakioviitteet()
{
    const auto toiminto = [this]() -> QVariant {
        QVariantMap data;
        data.insert(QStringLiteral("tili"), 1700);
        data.insert(QStringLiteral("kohdennus"), 0);
        data.insert(QStringLiteral("otsikko"), QStringLiteral("Jäsenmaksu"));
        db_.kysy(QStringLiteral("/vakioviitteet"), KpKysely::POST, data);
        return db_.kysy(QStringLiteral("/vakioviitteet"));
    };
    suoritaMolemmissa(toiminto);
}

void DbParityTest::route_liitteet()
{
    const QByteArray png = QByteArray::fromHex("89504e470d0a1a0a");
    const auto toiminto = [this, png]() -> QVariant {
        const int tosite = lisaaTosite(QStringLiteral("Liite"));
        QMap<QString, QString> meta;
        meta.insert(QStringLiteral("Filename"), QStringLiteral("a.png"));
        meta.insert(QStringLiteral("Content-type"), QStringLiteral("image/png"));
        db_.lahetaTiedosto(QStringLiteral("/liitteet/%1").arg(tosite), png, meta);
        return db_.kysy(QStringLiteral("/liitteet?alkupvm=2019-01-01&loppupvm=2019-12-31"));
    };
    suoritaMolemmissa(toiminto);
}

void DbParityTest::route_kirjanpidonLiiteTallentuuJaSailyySuljettaessa()
{
    // Tilinpäätös, tilinpäätösteksti, logo ja bannerit tallennetaan polkuun
    // /liitteet/0/<roolinimi>. tosite=0 rikkoi liite_tosite_fkey:n molemmissa
    // kannoissa, ja SqlModel::sulje() poisti tosite=NULL -rivit (ks. MIGRATION_NOTES).
    const auto toiminto = [this]() -> QVariant {
        QMap<QString, QString> meta;
        meta.insert(QStringLiteral("Filename"), QStringLiteral("tilinpaatos.pdf"));
        meta.insert(QStringLiteral("Content-type"), QStringLiteral("application/pdf"));
        db_.lahetaTiedosto(QStringLiteral("/liitteet/0/TP_2019-12-31"), QByteArray("%PDF vanha"), meta, KpKysely::PUT);
        db_.lahetaTiedosto(QStringLiteral("/liitteet/0/TP_2019-12-31"), QByteArray("%PDF uusi"), meta, KpKysely::PUT);
        meta.insert(QStringLiteral("Filename"), QStringLiteral("logo.png"));
        meta.insert(QStringLiteral("Content-type"), QStringLiteral("image/png"));
        db_.lahetaTiedosto(QStringLiteral("/liitteet/0/logo"), QByteArray("logo"), meta, KpKysely::PUT);
        // Tositetta odottamaan jäävä nimetön liite siivotaan edelleen suljettaessa
        db_.lahetaTiedosto(QStringLiteral("/liitteet"), QByteArray("odottaa"), meta);

        if (!QTest::qVerify(db_.avaaUudelleen(), "db_.avaaUudelleen()", "", __FILE__, __LINE__))
            return {};

        const QByteArray tp = db_.kysy(QStringLiteral("/liitteet/0/TP_2019-12-31")).toByteArray();
        const QByteArray logo = db_.kysy(QStringLiteral("/liitteet/0/logo")).toByteArray();
        if (!QTest::qCompare(tp, QByteArray("%PDF uusi"), "tp", "\"%PDF uusi\"", __FILE__, __LINE__))
            return {};
        if (!QTest::qCompare(logo, QByteArray("logo"), "logo", "\"logo\"", __FILE__, __LINE__))
            return {};

        QVariantMap tulos;
        tulos.insert(QStringLiteral("tp"), tp);
        tulos.insert(QStringLiteral("logo"), logo);
        tulos.insert(QStringLiteral("rivit"), TestDb::dump(db_.sql(), QStringLiteral("SELECT tosite, roolinimi, nimi, tyyppi, sha FROM Liite ORDER BY id")));
        return tulos;
    };
    const QVariantList rivit = suoritaMolemmissa(toiminto).toMap().value(QStringLiteral("rivit")).toList();
    if (QTest::currentTestFailed() || rivit.isEmpty())
        return;
    // Täsmälleen yksi TP-rivi (päivitetty, ei kahdennettu) ja logo; nimetön liite poistettu
    QCOMPARE(rivit.count(), 2);
    for (const QVariant& rivi : rivit)
        QVERIFY(rivi.toMap().value(QStringLiteral("tosite")).isNull());
}

void DbParityTest::route_kirjanpidonLiiteLoytaaVanhanTosite0Rivin()
{
    // Vanhoissa SQLite-kirjanpidoissa kirjanpidon liitteet ovat tosite=0 -riveinä
    // (syntyneet ennen kuin SQLiten viiteavaimet otettiin käyttöön). Ne on löydettävä,
    // ja uudelleentallennus muuntaa rivin NULL:ksi kahdentamatta sitä.
    QVERIFY(db_.avaaSqlite());
    QSqlQuery q(db_.sql());
    QVERIFY(q.exec(QStringLiteral("PRAGMA foreign_keys = OFF")));
    QVERIFY(q.exec(QStringLiteral("INSERT INTO Liite(tosite,nimi,data,roolinimi) "
                                  "VALUES (0,'tpteksti.txt',X'56616E6861','TPTEKSTI_2019-12-31')")));
    QVERIFY(q.exec(QStringLiteral("PRAGMA foreign_keys = ON")));

    QCOMPARE(db_.kysy(QStringLiteral("/liitteet/0/TPTEKSTI_2019-12-31")).toByteArray(), QByteArray("Vanha"));

    db_.lahetaTiedosto(QStringLiteral("/liitteet/0/TPTEKSTI_2019-12-31"), QByteArray("Uusi"), {}, KpKysely::PUT);
    QCOMPARE(db_.kysy(QStringLiteral("/liitteet/0/TPTEKSTI_2019-12-31")).toByteArray(), QByteArray("Uusi"));

    QVERIFY(q.exec(QStringLiteral("SELECT tosite FROM Liite WHERE roolinimi='TPTEKSTI_2019-12-31'")));
    QVERIFY(q.next());
    QVERIFY(q.value(0).isNull());
    QVERIFY(!q.next());
    db_.sulje();
}

void DbParityTest::route_tositeKumppaniLoytyyAlvtunnuksellaJaIbanilla()
{
    // TositeRoute::kumppaniMapista hakee olemassa olevan kumppanin alvtunnuksella
    // tai ibanilla ilman id:tä (merkkijonokysely). Uutta kumppania ei saa syntyä.
    const auto toiminto = [this]() -> QVariant {
        const int alvId = db_.kysy(QStringLiteral("/kumppanit"), KpKysely::POST, QVariantMap {
                                                                                     { QStringLiteral("nimi"), QStringLiteral("Alv Kumppani") },
                                                                                     { QStringLiteral("alvtunnus"), QStringLiteral("FI12345678") },
                                                                                 })
                              .toMap()
                              .value(QStringLiteral("id"))
                              .toInt();
        const int ibanId = db_.kysy(QStringLiteral("/kumppanit"), KpKysely::POST, QVariantMap {
                                                                                      { QStringLiteral("nimi"), QStringLiteral("Iban Kumppani") },
                                                                                      { QStringLiteral("iban"), QVariantList { QStringLiteral("FI2112345600000785") } },
                                                                                  })
                               .toMap()
                               .value(QStringLiteral("id"))
                               .toInt();
        if (!QTest::qVerify(alvId > 0 && ibanId > 0 && alvId != ibanId, "kaksiKumppania", "", __FILE__, __LINE__))
            return {};

        // alvtunnus/iban luetaan tositteen juuresta (ei kumppani-mapista) kumppaniMapista():ssa
        const auto tallenna = [this](const QVariantMap& kumppani, const QVariantMap& juuri) {
            QVariantList viennit;
            viennit.append(QVariantMap {
                { QStringLiteral("pvm"), QDate(2019, 3, 1) },
                { QStringLiteral("tili"), 1910 },
                { QStringLiteral("debet"), 10.0 },
            });
            viennit.append(QVariantMap {
                { QStringLiteral("pvm"), QDate(2019, 3, 1) },
                { QStringLiteral("tili"), 3000 },
                { QStringLiteral("kredit"), 10.0 },
            });
            QVariantMap map = juuri;
            map.insert(QStringLiteral("pvm"), QDate(2019, 3, 1));
            map.insert(QStringLiteral("tyyppi"), TositeTyyppi::TULO);
            map.insert(QStringLiteral("tila"), Tosite::KIRJANPIDOSSA);
            map.insert(QStringLiteral("otsikko"), QStringLiteral("Haku"));
            map.insert(QStringLiteral("kumppani"), kumppani);
            map.insert(QStringLiteral("viennit"), viennit);
            const int id = db_.kysy(QStringLiteral("/tositteet"), KpKysely::POST, map)
                               .toMap()
                               .value(QStringLiteral("id"))
                               .toInt();
            return db_.kysy(QStringLiteral("/tositteet/%1").arg(id)).toMap().value(QStringLiteral("kumppani")).toMap().value(QStringLiteral("id")).toInt();
        };

        // Eri nimet kuin tallennetuilla, jotta osuma tulee alvtunnus/iban-kyselystä eikä nimellä
        const int alvLoytyi = tallenna(
            QVariantMap { { QStringLiteral("nimi"), QStringLiteral("Alv Hakunimi") } },
            QVariantMap { { QStringLiteral("alvtunnus"), QStringLiteral("FI12345678") } });
        const int ibanLoytyi = tallenna(
            QVariantMap { { QStringLiteral("nimi"), QStringLiteral("Iban Hakunimi") } },
            QVariantMap { { QStringLiteral("iban"), QVariantList { QStringLiteral("FI2112345600000785") } } });

        QStringList nimet;
        for (const QVariant& rivi : db_.kysy(QStringLiteral("/kumppanit")).toList())
            nimet << rivi.toMap().value(QStringLiteral("nimi")).toString();

        QVariantMap tulos;
        tulos.insert(QStringLiteral("alvId"), alvId);
        tulos.insert(QStringLiteral("ibanId"), ibanId);
        tulos.insert(QStringLiteral("alvLoytyi"), alvLoytyi);
        tulos.insert(QStringLiteral("ibanLoytyi"), ibanLoytyi);
        tulos.insert(QStringLiteral("loytyyAlv"), nimet.contains(QStringLiteral("Alv Kumppani")));
        tulos.insert(QStringLiteral("loytyyIban"), nimet.contains(QStringLiteral("Iban Kumppani")));
        // Hakunimillä ei saa syntyä uutta kumppania, kun alvtunnus/iban osui
        tulos.insert(QStringLiteral("eiHakunimea"),
            !nimet.contains(QStringLiteral("Alv Hakunimi"))
                && !nimet.contains(QStringLiteral("Iban Hakunimi")));
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QCOMPARE(tulos.value(QStringLiteral("alvLoytyi")).toInt(), tulos.value(QStringLiteral("alvId")).toInt());
    QCOMPARE(tulos.value(QStringLiteral("ibanLoytyi")).toInt(), tulos.value(QStringLiteral("ibanId")).toInt());
    QVERIFY(tulos.value(QStringLiteral("loytyyAlv")).toBool());
    QVERIFY(tulos.value(QStringLiteral("loytyyIban")).toBool());
    QVERIFY(tulos.value(QStringLiteral("eiHakunimea")).toBool());
}

void DbParityTest::route_tositeKumppaniLoytyyNimellaJossaLainausmerkki()
{
    // Ennen parametrisointia nimi, jossa on ', ohitettiin. Nyt haku sitoo nimen
    // parametrina ja löytää olemassa olevan kumppanin ilman uutta riviä.
    const auto toiminto = [this]() -> QVariant {
        const QString nimi = QStringLiteral("O'Brien Oy");
        const int odotettu = db_.kysy(QStringLiteral("/kumppanit"), KpKysely::POST, QVariantMap {
                                                                                        { QStringLiteral("nimi"), nimi },
                                                                                    })
                                 .toMap()
                                 .value(QStringLiteral("id"))
                                 .toInt();
        if (!QTest::qVerify(odotettu > 0, "kumppaniId", "", __FILE__, __LINE__))
            return {};

        QVariantList viennit;
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 3, 1) },
            { QStringLiteral("tili"), 1910 },
            { QStringLiteral("debet"), 10.0 },
        });
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 3, 1) },
            { QStringLiteral("tili"), 3000 },
            { QStringLiteral("kredit"), 10.0 },
        });
        QVariantMap map;
        map.insert(QStringLiteral("pvm"), QDate(2019, 3, 1));
        map.insert(QStringLiteral("tyyppi"), TositeTyyppi::TULO);
        map.insert(QStringLiteral("tila"), Tosite::KIRJANPIDOSSA);
        map.insert(QStringLiteral("otsikko"), QStringLiteral("Nimihaku"));
        map.insert(QStringLiteral("kumppani"), QVariantMap { { QStringLiteral("nimi"), nimi } });
        map.insert(QStringLiteral("viennit"), viennit);
        const int tositeId = db_.kysy(QStringLiteral("/tositteet"), KpKysely::POST, map)
                                 .toMap()
                                 .value(QStringLiteral("id"))
                                 .toInt();
        const int loytyi = db_.kysy(QStringLiteral("/tositteet/%1").arg(tositeId)).toMap().value(QStringLiteral("kumppani")).toMap().value(QStringLiteral("id")).toInt();

        int samannimisia = 0;
        for (const QVariant& rivi : db_.kysy(QStringLiteral("/kumppanit")).toList()) {
            if (rivi.toMap().value(QStringLiteral("nimi")).toString() == nimi)
                samannimisia++;
        }

        QVariantMap tulos;
        tulos.insert(QStringLiteral("odotettu"), odotettu);
        tulos.insert(QStringLiteral("loytyi"), loytyi);
        tulos.insert(QStringLiteral("samannimisia"), samannimisia);
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QCOMPARE(tulos.value(QStringLiteral("loytyi")).toInt(), tulos.value(QStringLiteral("odotettu")).toInt());
    QCOMPARE(tulos.value(QStringLiteral("samannimisia")).toInt(), 1);
}

void DbParityTest::route_tositeSarjallaOmaTunnistesarja()
{
    // Tosite.sarja menee MAX(tunniste)-kyselyyn merkkijonona. Kahden sarjan
    // tunnisteet eivät saa sekoittua.
    const auto toiminto = [this]() -> QVariant {
        const auto tallenna = [this](const QString& sarja, const QString& otsikko) {
            QVariantList viennit;
            viennit.append(QVariantMap {
                { QStringLiteral("pvm"), QDate(2019, 3, 1) },
                { QStringLiteral("tili"), 1910 },
                { QStringLiteral("debet"), 5.0 },
            });
            viennit.append(QVariantMap {
                { QStringLiteral("pvm"), QDate(2019, 3, 1) },
                { QStringLiteral("tili"), 3000 },
                { QStringLiteral("kredit"), 5.0 },
            });
            QVariantMap map;
            map.insert(QStringLiteral("pvm"), QDate(2019, 3, 1));
            map.insert(QStringLiteral("tyyppi"), TositeTyyppi::TULO);
            map.insert(QStringLiteral("tila"), Tosite::KIRJANPIDOSSA);
            map.insert(QStringLiteral("otsikko"), otsikko);
            map.insert(QStringLiteral("sarja"), sarja);
            map.insert(QStringLiteral("viennit"), viennit);
            const int id = db_.kysy(QStringLiteral("/tositteet"), KpKysely::POST, map)
                               .toMap()
                               .value(QStringLiteral("id"))
                               .toInt();
            return db_.kysy(QStringLiteral("/tositteet/%1").arg(id)).toMap();
        };

        const QVariantMap a1 = tallenna(QStringLiteral("A"), QStringLiteral("A1"));
        const QVariantMap b1 = tallenna(QStringLiteral("B"), QStringLiteral("B1"));
        const QVariantMap a2 = tallenna(QStringLiteral("A"), QStringLiteral("A2"));

        QVariantMap tulos;
        tulos.insert(QStringLiteral("a1Sarja"), a1.value(QStringLiteral("sarja")));
        tulos.insert(QStringLiteral("a1Tunniste"), a1.value(QStringLiteral("tunniste")).toInt());
        tulos.insert(QStringLiteral("b1Sarja"), b1.value(QStringLiteral("sarja")));
        tulos.insert(QStringLiteral("b1Tunniste"), b1.value(QStringLiteral("tunniste")).toInt());
        tulos.insert(QStringLiteral("a2Sarja"), a2.value(QStringLiteral("sarja")));
        tulos.insert(QStringLiteral("a2Tunniste"), a2.value(QStringLiteral("tunniste")).toInt());
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QCOMPARE(tulos.value(QStringLiteral("a1Sarja")).toString(), QStringLiteral("A"));
    QCOMPARE(tulos.value(QStringLiteral("b1Sarja")).toString(), QStringLiteral("B"));
    QCOMPARE(tulos.value(QStringLiteral("a2Sarja")).toString(), QStringLiteral("A"));
    QCOMPARE(tulos.value(QStringLiteral("a1Tunniste")).toInt(), 1);
    QCOMPARE(tulos.value(QStringLiteral("b1Tunniste")).toInt(), 1);
    QCOMPARE(tulos.value(QStringLiteral("a2Tunniste")).toInt(), 2);
}

void DbParityTest::route_tositeSarjaJossaLainausmerkkiSailyyOmassaSarjassaan()
{
    // MAX(tunniste) … sarja=? — lainausmerkki sarjassa on arvo. Kahden eri sarjan
    // (normaalinen ja erikoinen) tunnisteet eivät sekoitu.
    const auto toiminto = [this]() -> QVariant {
        const auto tallenna = [this](const QString& sarja) {
            QVariantList viennit;
            viennit.append(QVariantMap {
                { QStringLiteral("pvm"), QDate(2019, 3, 1) },
                { QStringLiteral("tili"), 1910 },
                { QStringLiteral("debet"), 5.0 },
            });
            viennit.append(QVariantMap {
                { QStringLiteral("pvm"), QDate(2019, 3, 1) },
                { QStringLiteral("tili"), 3000 },
                { QStringLiteral("kredit"), 5.0 },
            });
            QVariantMap map;
            map.insert(QStringLiteral("pvm"), QDate(2019, 3, 1));
            map.insert(QStringLiteral("tyyppi"), TositeTyyppi::TULO);
            map.insert(QStringLiteral("tila"), Tosite::KIRJANPIDOSSA);
            map.insert(QStringLiteral("otsikko"), sarja);
            map.insert(QStringLiteral("sarja"), sarja);
            map.insert(QStringLiteral("viennit"), viennit);
            const int id = db_.kysy(QStringLiteral("/tositteet"), KpKysely::POST, map)
                               .toMap()
                               .value(QStringLiteral("id"))
                               .toInt();
            return db_.kysy(QStringLiteral("/tositteet/%1").arg(id)).toMap();
        };

        const QString erikois = QStringLiteral("O'A");
        const QVariantMap e1 = tallenna(erikois);
        const QVariantMap n1 = tallenna(QStringLiteral("N"));
        const QVariantMap e2 = tallenna(erikois);

        QVariantMap tulos;
        tulos.insert(QStringLiteral("e1Sarja"), e1.value(QStringLiteral("sarja")));
        tulos.insert(QStringLiteral("e1Tunniste"), e1.value(QStringLiteral("tunniste")).toInt());
        tulos.insert(QStringLiteral("n1Tunniste"), n1.value(QStringLiteral("tunniste")).toInt());
        tulos.insert(QStringLiteral("e2Tunniste"), e2.value(QStringLiteral("tunniste")).toInt());
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QCOMPARE(tulos.value(QStringLiteral("e1Sarja")).toString(), QStringLiteral("O'A"));
    QCOMPARE(tulos.value(QStringLiteral("e1Tunniste")).toInt(), 1);
    QCOMPARE(tulos.value(QStringLiteral("n1Tunniste")).toInt(), 1);
    QCOMPARE(tulos.value(QStringLiteral("e2Tunniste")).toInt(), 2);
}

void DbParityTest::route_viennitSuodattaaTilinJaPaivamaaran()
{
    // /viennit?alkupvm=&loppupvm=&tili= rakentaa ehdot query-parametreista.
    // Suodatuksen on rajattava sekä päivämäärä että tili.
    const auto toiminto = [this]() -> QVariant {
        QVariantList maaliskuu;
        maaliskuu.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 3, 15) },
            { QStringLiteral("tili"), 1910 },
            { QStringLiteral("debet"), 11.0 },
        });
        maaliskuu.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 3, 15) },
            { QStringLiteral("tili"), 3000 },
            { QStringLiteral("kredit"), 11.0 },
        });
        lisaaTosite(QStringLiteral("Maalis"), TositeTyyppi::TULO, maaliskuu);

        QVariantList huhtikuu;
        huhtikuu.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 4, 15) },
            { QStringLiteral("tili"), 1910 },
            { QStringLiteral("debet"), 22.0 },
        });
        huhtikuu.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 4, 15) },
            { QStringLiteral("tili"), 3000 },
            { QStringLiteral("kredit"), 22.0 },
        });
        lisaaTosite(QStringLiteral("Huhti"), TositeTyyppi::TULO, huhtikuu);

        const QVariantList pankkiMaalis = db_.kysy(
                                                 QStringLiteral("/viennit?alkupvm=2019-03-01&loppupvm=2019-03-31&tili=1910"))
                                              .toList();
        const QVariantList kaikkiHuhti = db_.kysy(
                                                QStringLiteral("/viennit?alkupvm=2019-04-01&loppupvm=2019-04-30"))
                                             .toList();
        const QVariantList tyhja = db_.kysy(
                                          QStringLiteral("/viennit?alkupvm=2019-05-01&loppupvm=2019-05-31&tili=1910"))
                                       .toList();

        QVariantMap tulos;
        tulos.insert(QStringLiteral("pankkiMaalis"), pankkiMaalis.count());
        tulos.insert(QStringLiteral("pankkiMaalisDebet"),
            pankkiMaalis.isEmpty()
                ? QString()
                : pankkiMaalis.first().toMap().value(QStringLiteral("debet")).toString());
        tulos.insert(QStringLiteral("kaikkiHuhti"), kaikkiHuhti.count());
        tulos.insert(QStringLiteral("tyhja"), tyhja.count());
        bool vainPankki = true;
        for (const QVariant& rivi : pankkiMaalis) {
            if (rivi.toMap().value(QStringLiteral("tili")).toInt() != 1910)
                vainPankki = false;
        }
        tulos.insert(QStringLiteral("vainPankki"), vainPankki);
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QCOMPARE(tulos.value(QStringLiteral("pankkiMaalis")).toInt(), 1);
    QCOMPARE(Euro::fromString(tulos.value(QStringLiteral("pankkiMaalisDebet")).toString()), Euro::fromCents(1100));
    QVERIFY(tulos.value(QStringLiteral("vainPankki")).toBool());
    QCOMPARE(tulos.value(QStringLiteral("kaikkiHuhti")).toInt(), 2);
    QCOMPARE(tulos.value(QStringLiteral("tyhja")).toInt(), 0);
}

void DbParityTest::route_viennitPaivamaaraEiTulkitseLainausmerkkiaSqliksi()
{
    // alkupvm/loppupvm sidotaan parametreina. Injektioeihto ei saa laajentaa hakua
    // kaikkiin vienteihin.
    const auto toiminto = [this]() -> QVariant {
        QVariantList viennit;
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 3, 15) },
            { QStringLiteral("tili"), 1910 },
            { QStringLiteral("debet"), 11.0 },
        });
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 3, 15) },
            { QStringLiteral("tili"), 3000 },
            { QStringLiteral("kredit"), 11.0 },
        });
        lisaaTosite(QStringLiteral("Maalis"), TositeTyyppi::TULO, viennit);

        QUrlQuery q;
        q.addQueryItem(QStringLiteral("alkupvm"), QStringLiteral("2019-01-01' OR '1'='1"));
        q.addQueryItem(QStringLiteral("tili"), QStringLiteral("1910"));
        const QVariantList injektio = db_.kysy(
                                             QStringLiteral("/viennit?") + q.query(QUrl::FullyEncoded))
                                          .toList();
        const auto kaikki = db_.kysy(
                                   QStringLiteral("/viennit?alkupvm=2019-01-01&loppupvm=2019-12-31"))
                                .toList()
                                .count();

        QVariantMap tulos;
        tulos.insert(QStringLiteral("injektio"), injektio.count());
        tulos.insert(QStringLiteral("kaikki"), kaikki);
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QCOMPARE(tulos.value(QStringLiteral("injektio")).toInt(), 0);
    QVERIFY(tulos.value(QStringLiteral("kaikki")).toInt() >= 2);
}

void DbParityTest::route_viennitVastatilitMonelleTositteelle()
{
    // taydennaVastatilit hakee tosite IN (?…?) -listalla. Kahden tositteen
    // vastatilien on erotuttava toisistaan.
    const auto toiminto = [this]() -> QVariant {
        QVariantList a;
        a.append(QVariantMap { { QStringLiteral("pvm"), QDate(2019, 3, 1) },
            { QStringLiteral("tili"), 1910 },
            { QStringLiteral("debet"), 10.0 } });
        a.append(QVariantMap { { QStringLiteral("pvm"), QDate(2019, 3, 1) },
            { QStringLiteral("tili"), 3000 },
            { QStringLiteral("kredit"), 10.0 } });
        lisaaTosite(QStringLiteral("A"), TositeTyyppi::TULO, a);

        QVariantList b;
        b.append(QVariantMap { { QStringLiteral("pvm"), QDate(2019, 3, 2) },
            { QStringLiteral("tili"), 1910 },
            { QStringLiteral("debet"), 20.0 } });
        b.append(QVariantMap { { QStringLiteral("pvm"), QDate(2019, 3, 2) },
            { QStringLiteral("tili"), 4000 },
            { QStringLiteral("kredit"), 20.0 } });
        lisaaTosite(QStringLiteral("B"), TositeTyyppi::TULO, b);

        const QVariantList lista = db_.kysy(
                                          QStringLiteral("/viennit?alkupvm=2019-03-01&loppupvm=2019-03-31&tili=1910&vastatilit"))
                                       .toList();

        QVariantMap tulos;
        tulos.insert(QStringLiteral("maara"), lista.count());
        QStringList vastatilit;
        for (const QVariant& rivi : lista) {
            QStringList tilit;
            for (const QVariant& v : rivi.toMap().value(QStringLiteral("vastatilit")).toList())
                tilit << QString::number(v.toInt());
            tilit.sort();
            vastatilit << tilit.join(QLatin1Char(','));
        }
        vastatilit.sort();
        tulos.insert(QStringLiteral("vastatilit"), vastatilit.join(QLatin1Char('|')));
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QCOMPARE(tulos.value(QStringLiteral("maara")).toInt(), 2);
    QCOMPARE(tulos.value(QStringLiteral("vastatilit")).toString(), QStringLiteral("3000|4000"));
}

void DbParityTest::route_tositteetSuodatusEiTulkitseLainausmerkkiaSqliksi()
{
    // TositeRoute::kysymys sitoo pvm/viite-ehdot. Injektio pvm-parametrissa ei saa
    // palauttaa kaikkia tositteita.
    const auto toiminto = [this]() -> QVariant {
        lisaaTosite(QStringLiteral("Yksi"));
        lisaaTosite(QStringLiteral("Kaksi"));

        QUrlQuery q;
        q.addQueryItem(QStringLiteral("pvm"), QStringLiteral("2019-03-01' OR '1'='1"));
        const QVariantList injektio = db_.kysy(
                                             QStringLiteral("/tositteet?") + q.query(QUrl::FullyEncoded))
                                          .toList();
        const auto kaikki = db_.kysy(QStringLiteral("/tositteet")).toList().count();

        QVariantMap tulos;
        tulos.insert(QStringLiteral("injektio"), injektio.count());
        tulos.insert(QStringLiteral("kaikki"), kaikki);
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QCOMPARE(tulos.value(QStringLiteral("injektio")).toInt(), 0);
    QVERIFY(tulos.value(QStringLiteral("kaikki")).toInt() >= 2);
}

void DbParityTest::route_tositePoistaaVanhatViennitJaLiittaaLiitteetInListalla()
{
    // PUT poistaa pois jätetyt viennit DELETE … IN (?…?), kirjoittaa merkkaukset
    // monirivisenä INSERTinä ja kiinnittää odottavat liitteet UPDATE … IN (?…?).
    const auto toiminto = [this]() -> QVariant {
        const int merkkausId = db_.kysy(QStringLiteral("/kohdennukset"), KpKysely::POST,
                                      QVariantMap { { QStringLiteral("tyyppi"), Kohdennus::MERKKAUS },
                                          { QStringLiteral("nimi"), QStringLiteral("Projekti") } })
                                   .toMap()
                                   .value(QStringLiteral("id"))
                                   .toInt();
        if (!QTest::qVerify(merkkausId > 0, "merkkausId", "", __FILE__, __LINE__))
            return {};

        QVariantList viennit;
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 3, 1) },
            { QStringLiteral("tili"), 1910 },
            { QStringLiteral("debet"), 30.0 },
            { QStringLiteral("era"), QVariantMap { { QStringLiteral("id"), Kitsas::UUSI_ERA } } },
        });
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 3, 1) },
            { QStringLiteral("tili"), 3000 },
            { QStringLiteral("kredit"), 20.0 },
            { QStringLiteral("merkkaukset"), QVariantList { merkkausId } },
        });
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 3, 1) },
            { QStringLiteral("tili"), 4000 },
            { QStringLiteral("kredit"), 10.0 },
        });
        QVariantMap map;
        map.insert(QStringLiteral("pvm"), QDate(2019, 3, 1));
        map.insert(QStringLiteral("tyyppi"), TositeTyyppi::TULO);
        map.insert(QStringLiteral("tila"), Tosite::KIRJANPIDOSSA);
        map.insert(QStringLiteral("otsikko"), QStringLiteral("Kolme rivia"));
        map.insert(QStringLiteral("viennit"), viennit);
        const int tositeId = db_.kysy(QStringLiteral("/tositteet"), KpKysely::POST, map)
                                 .toMap()
                                 .value(QStringLiteral("id"))
                                 .toInt();
        QVariantMap luettu = db_.kysy(QStringLiteral("/tositteet/%1").arg(tositeId)).toMap();
        QVariantList vanhat = luettu.value(QStringLiteral("viennit")).toList();
        if (!QTest::qVerify(vanhat.count() == 3, "kolmeVientia", "", __FILE__, __LINE__))
            return {};

        int pankkiId = 0;
        int myyntiId = 0;
        for (const QVariant& v : vanhat) {
            const QVariantMap vm = v.toMap();
            if (vm.value(QStringLiteral("tili")).toInt() == 1910)
                pankkiId = vm.value(QStringLiteral("id")).toInt();
            else if (vm.value(QStringLiteral("tili")).toInt() == 3000)
                myyntiId = vm.value(QStringLiteral("id")).toInt();
        }

        QMap<QString, QString> meta;
        meta.insert(QStringLiteral("Filename"), QStringLiteral("a.pdf"));
        meta.insert(QStringLiteral("Content-type"), QStringLiteral("application/pdf"));
        const int liiteA = db_.lahetaTiedosto(QStringLiteral("/liitteet"), QByteArray("%PDF a"), meta)
                               .toMap()
                               .value(QStringLiteral("liite"))
                               .toInt();
        meta.insert(QStringLiteral("Filename"), QStringLiteral("b.pdf"));
        const int liiteB = db_.lahetaTiedosto(QStringLiteral("/liitteet"), QByteArray("%PDF b"), meta)
                               .toMap()
                               .value(QStringLiteral("liite"))
                               .toInt();
        if (!QTest::qVerify(liiteA > 0 && liiteB > 0 && liiteA != liiteB, "kaksiLiitetta", "", __FILE__, __LINE__))
            return {};

        // Poistetaan tili 4000 -rivi; säilytetään pankki+myynti ja kiinnitetään liitteet
        QVariantList uudet;
        for (const QVariant& v : vanhat) {
            QVariantMap vm = v.toMap();
            if (vm.value(QStringLiteral("tili")).toInt() == 4000)
                continue;
            if (vm.value(QStringLiteral("tili")).toInt() == 3000)
                vm.insert(QStringLiteral("merkkaukset"), QVariantList { merkkausId });
            uudet.append(vm);
        }
        luettu.insert(QStringLiteral("viennit"), uudet);
        luettu.insert(QStringLiteral("liita"), QVariantList { liiteA, liiteB });
        db_.kysy(QStringLiteral("/tositteet/%1").arg(tositeId), KpKysely::PUT, luettu);

        const QVariantMap jalkeen = db_.kysy(QStringLiteral("/tositteet/%1").arg(tositeId)).toMap();
        QVariantList jalkeenViennit = jalkeen.value(QStringLiteral("viennit")).toList();
        QVariantList jalkeenLiitteet = jalkeen.value(QStringLiteral("liitteet")).toList();

        auto merkkauksia = 0;
        bool pankkiEra = false;
        for (const QVariant& v : jalkeenViennit) {
            const QVariantMap vm = v.toMap();
            if (vm.value(QStringLiteral("id")).toInt() == myyntiId)
                merkkauksia = static_cast<int>(vm.value(QStringLiteral("merkkaukset")).toList().count());
            if (vm.value(QStringLiteral("id")).toInt() == pankkiId)
                pankkiEra = vm.value(QStringLiteral("era")).toMap().value(QStringLiteral("id")).toInt() == pankkiId;
        }

        QVariantMap tulos;
        tulos.insert(QStringLiteral("vientienMaara"), jalkeenViennit.count());
        tulos.insert(QStringLiteral("liitteidenMaara"), jalkeenLiitteet.count());
        tulos.insert(QStringLiteral("merkkauksia"), merkkauksia);
        tulos.insert(QStringLiteral("pankkiEra"), pankkiEra);
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QCOMPARE(tulos.value(QStringLiteral("vientienMaara")).toInt(), 2);
    QCOMPARE(tulos.value(QStringLiteral("liitteidenMaara")).toInt(), 2);
    QCOMPARE(tulos.value(QStringLiteral("merkkauksia")).toInt(), 1);
    QVERIFY(tulos.value(QStringLiteral("pankkiEra")).toBool());
}

void DbParityTest::route_myyntilaskutPaivamaaraEiTulkitseLainausmerkkiaSqliksi()
{
    const auto toiminto = [this]() -> QVariant {
        const int kumppaniId = db_.kysy(QStringLiteral("/kumppanit"), KpKysely::POST,
                                      QVariantMap { { QStringLiteral("nimi"), QStringLiteral("Asiakas Oy") } })
                                   .toMap()
                                   .value(QStringLiteral("id"))
                                   .toInt();
        QVariantList viennit;
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 5, 2) },
            { QStringLiteral("tili"), 1700 },
            { QStringLiteral("debet"), 124.0 },
            { QStringLiteral("tyyppi"), TositeVienti::MYYNTI + TositeVienti::VASTAKIRJAUS },
            { QStringLiteral("kumppani"), kumppaniId },
            { QStringLiteral("era"), QVariantMap { { QStringLiteral("id"), -1 } } },
        });
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 5, 2) },
            { QStringLiteral("tili"), 3000 },
            { QStringLiteral("kredit"), 100.0 },
            { QStringLiteral("tyyppi"), TositeVienti::MYYNTI + TositeVienti::KIRJAUS },
            { QStringLiteral("kumppani"), kumppaniId },
        });
        QVariantMap tosite;
        tosite.insert(QStringLiteral("pvm"), QDate(2019, 5, 2));
        tosite.insert(QStringLiteral("laskupvm"), QDate(2019, 5, 2));
        tosite.insert(QStringLiteral("tyyppi"), TositeTyyppi::MYYNTILASKU);
        tosite.insert(QStringLiteral("tila"), Tosite::KIRJANPIDOSSA);
        tosite.insert(QStringLiteral("otsikko"), QStringLiteral("Lasku"));
        tosite.insert(QStringLiteral("kumppani"), kumppaniId);
        tosite.insert(QStringLiteral("viennit"), viennit);
        db_.kysy(QStringLiteral("/tositteet"), KpKysely::POST, tosite);

        QUrlQuery q;
        q.addQueryItem(QStringLiteral("alkupvm"), QStringLiteral("2019-01-01' OR '1'='1"));
        const QVariantList injektio = db_.kysy(
                                             QStringLiteral("/myyntilaskut?") + q.query(QUrl::FullyEncoded))
                                          .toList();
        const auto kaikki = db_.kysy(QStringLiteral("/myyntilaskut")).toList().count();

        QVariantMap tulos;
        tulos.insert(QStringLiteral("injektio"), injektio.count());
        tulos.insert(QStringLiteral("kaikki"), kaikki);
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QCOMPARE(tulos.value(QStringLiteral("injektio")).toInt(), 0);
    QVERIFY(tulos.value(QStringLiteral("kaikki")).toInt() >= 1);
}

void DbParityTest::route_ostolaskutPaivamaaraEiTulkitseLainausmerkkiaSqliksi()
{
    const auto toiminto = [this]() -> QVariant {
        const int kumppaniId = db_.kysy(QStringLiteral("/kumppanit"), KpKysely::POST,
                                      QVariantMap { { QStringLiteral("nimi"), QStringLiteral("Toimittaja Oy") } })
                                   .toMap()
                                   .value(QStringLiteral("id"))
                                   .toInt();
        QVariantList viennit;
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 7, 1) },
            { QStringLiteral("tili"), 2960 },
            { QStringLiteral("kredit"), 124.0 },
            { QStringLiteral("tyyppi"), TositeVienti::OSTO + TositeVienti::VASTAKIRJAUS },
            { QStringLiteral("kumppani"), kumppaniId },
            { QStringLiteral("era"), QVariantMap { { QStringLiteral("id"), -1 } } },
        });
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 7, 1) },
            { QStringLiteral("tili"), 4000 },
            { QStringLiteral("debet"), 124.0 },
            { QStringLiteral("tyyppi"), TositeVienti::OSTO + TositeVienti::KIRJAUS },
            { QStringLiteral("kumppani"), kumppaniId },
        });
        QVariantMap tosite;
        tosite.insert(QStringLiteral("pvm"), QDate(2019, 7, 1));
        tosite.insert(QStringLiteral("laskupvm"), QDate(2019, 7, 1));
        tosite.insert(QStringLiteral("tyyppi"), TositeTyyppi::MENO);
        tosite.insert(QStringLiteral("tila"), Tosite::KIRJANPIDOSSA);
        tosite.insert(QStringLiteral("otsikko"), QStringLiteral("Lasku"));
        tosite.insert(QStringLiteral("kumppani"), kumppaniId);
        tosite.insert(QStringLiteral("viennit"), viennit);
        db_.kysy(QStringLiteral("/tositteet"), KpKysely::POST, tosite);

        QUrlQuery q;
        q.addQueryItem(QStringLiteral("alkupvm"), QStringLiteral("2019-01-01' OR '1'='1"));
        const QVariantList injektio = db_.kysy(
                                             QStringLiteral("/ostolaskut?") + q.query(QUrl::FullyEncoded))
                                          .toList();
        const auto kaikki = db_.kysy(QStringLiteral("/ostolaskut")).toList().count();

        QVariantMap tulos;
        tulos.insert(QStringLiteral("injektio"), injektio.count());
        tulos.insert(QStringLiteral("kaikki"), kaikki);
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QCOMPARE(tulos.value(QStringLiteral("injektio")).toInt(), 0);
    QVERIFY(tulos.value(QStringLiteral("kaikki")).toInt() >= 1);
}

void DbParityTest::route_tositeLogic()
{
    const auto toiminto = [this]() -> QVariant {
        QVariantMap asiakas { { QStringLiteral("nimi"), QStringLiteral("Asiakas Ab") } };
        const int kumppaniId = db_.kysy(QStringLiteral("/kumppanit"), KpKysely::POST, asiakas)
                                   .toMap()
                                   .value(QStringLiteral("id"))
                                   .toInt();

        QVariantList viennit;
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 5, 2) },
            { QStringLiteral("tili"), 1700 },
            { QStringLiteral("debet"), 124.0 },
            { QStringLiteral("tyyppi"), TositeVienti::MYYNTI + TositeVienti::VASTAKIRJAUS },
            { QStringLiteral("kumppani"), kumppaniId },
            { QStringLiteral("era"), QVariantMap { { QStringLiteral("id"), -1 } } },
        });
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 5, 2) },
            { QStringLiteral("tili"), 3000 },
            { QStringLiteral("kredit"), 100.0 },
            { QStringLiteral("tyyppi"), TositeVienti::MYYNTI + TositeVienti::KIRJAUS },
            { QStringLiteral("kumppani"), kumppaniId },
        });
        QVariantMap tosite;
        tosite.insert(QStringLiteral("pvm"), QDate(2019, 5, 2));
        tosite.insert(QStringLiteral("laskupvm"), QDate(2019, 5, 2));
        tosite.insert(QStringLiteral("tyyppi"), TositeTyyppi::MYYNTILASKU);
        tosite.insert(QStringLiteral("tila"), Tosite::KIRJANPIDOSSA);
        tosite.insert(QStringLiteral("otsikko"), QStringLiteral("Lasku 1"));
        tosite.insert(QStringLiteral("kumppani"), kumppaniId);
        tosite.insert(QStringLiteral("viennit"), viennit);
        db_.kysy(QStringLiteral("/tositteet"), KpKysely::POST, tosite);

        QVariantMap map;
        map.insert(QStringLiteral("tositteet"), db_.kysy(QStringLiteral("/tositteet")));
        map.insert(QStringLiteral("viennit"), db_.kysy(QStringLiteral("/viennit?alkupvm=2019-01-01&loppupvm=2019-12-31")));
        map.insert(QStringLiteral("asiakkaat"), db_.kysy(QStringLiteral("/asiakkaat")));
        map.insert(QStringLiteral("myyntilaskut"), db_.kysy(QStringLiteral("/myyntilaskut")));
        map.insert(QStringLiteral("alv"), db_.kysy(QStringLiteral("/alv")));
        return map;
    };
    suoritaMolemmissa(toiminto);
}

void DbParityTest::route_asiakkaatToimittajatLaskutAlv()
{
    const auto toiminto = [this]() -> QVariant {
        QVariantMap toimittaja { { QStringLiteral("nimi"), QStringLiteral("Toimittaja Oy") } };
        const int kumppaniId = db_.kysy(QStringLiteral("/kumppanit"), KpKysely::POST, toimittaja)
                                   .toMap()
                                   .value(QStringLiteral("id"))
                                   .toInt();
        QVariantList viennit;
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 7, 1) },
            { QStringLiteral("tili"), 2960 },
            { QStringLiteral("kredit"), 124.0 },
            { QStringLiteral("tyyppi"), TositeVienti::OSTO + TositeVienti::VASTAKIRJAUS },
            { QStringLiteral("kumppani"), kumppaniId },
            { QStringLiteral("era"), QVariantMap { { QStringLiteral("id"), -1 } } },
        });
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 7, 1) },
            { QStringLiteral("tili"), 4000 },
            { QStringLiteral("debet"), 124.0 },
            { QStringLiteral("tyyppi"), TositeVienti::OSTO + TositeVienti::KIRJAUS },
            { QStringLiteral("kumppani"), kumppaniId },
        });
        QVariantMap tosite;
        tosite.insert(QStringLiteral("pvm"), QDate(2019, 7, 1));
        tosite.insert(QStringLiteral("laskupvm"), QDate(2019, 7, 1));
        tosite.insert(QStringLiteral("tyyppi"), TositeTyyppi::MENO);
        tosite.insert(QStringLiteral("tila"), Tosite::KIRJANPIDOSSA);
        tosite.insert(QStringLiteral("otsikko"), QStringLiteral("Lasku"));
        tosite.insert(QStringLiteral("kumppani"), kumppaniId);
        tosite.insert(QStringLiteral("viennit"), viennit);
        db_.kysy(QStringLiteral("/tositteet"), KpKysely::POST, tosite);

        QVariantMap map;
        map.insert(QStringLiteral("toimittajat"), db_.kysy(QStringLiteral("/toimittajat")));
        map.insert(QStringLiteral("ostolaskut"), db_.kysy(QStringLiteral("/ostolaskut")));
        map.insert(QStringLiteral("kumppani"),
            db_.kysy(QStringLiteral("/kumppanit/%1").arg(kumppaniId)));
        return map;
    };
    suoritaMolemmissa(toiminto);
}

void DbParityTest::route_saldotSisaltaaViisinumeroisenVelkatilin()
{
    // Regressiotesti: käyttäjä voi luoda oman alatilin vakiotilikartan tilin alle,
    // esim. tili 29412 tilin 2941 (Siirtovelat) alle. SaldotRoute::get() rajaa taseen
    // tilit lausekkeella "tili < 3000" (ks. MIGRATION_NOTES.md kohta "Balance/saldo
    // calculations regressed by a wrong fix") - numeerinen raja pätee vain nelinumeroisiin
    // tileihin, joten viisinumeroinen 29412 (29412 >= 3000) suljetaan väärin pois taseen
    // saldoista eikä näy raportilla missään tilikartan otsikon alla ("Muut velat" ym.
    // otsikot kohdistavat tilit merkkijonovertailulla eivätkä sinänsä ole ongelma, ks.
    // kitsas/tilikartat/yritys/raportit.json "L": "292..294 *").
    const auto toiminto = [this]() -> QVariant {
        QVariantMap tili;
        tili.insert(QStringLiteral("numero"), 29412);
        tili.insert(QStringLiteral("tyyppi"), QStringLiteral("BJ"));
        tili.insert(QStringLiteral("nimi"), QStringLiteral("Siirtovelka - asiakaskohtainen"));
        db_.kysy(QStringLiteral("/tilit"), KpKysely::PUT, tili);

        QVariantList viennit;
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 6, 1) },
            { QStringLiteral("tili"), 1910 },
            { QStringLiteral("debet"), 50.0 },
        });
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 6, 1) },
            { QStringLiteral("tili"), 29412 },
            { QStringLiteral("kredit"), 50.0 },
        });
        lisaaTosite(QStringLiteral("Viisinumeroinen velkatili"), TositeTyyppi::TULO, viennit);

        return db_.kysy(QStringLiteral("/saldot?tase&pvm=2019-12-31"));
    };
    const QVariantMap saldot = suoritaMolemmissa(toiminto).toMap();
    QVERIFY2(saldot.contains(QStringLiteral("29412")),
        "Viisinumeroinen velkatili 29412 puuttuu taseen saldoista molemmilla "
        "tietokannoilla - SaldotRoute::get() jättää sen ulos numeerisella "
        "'tili < 3000' -rajauksella, vaikka kyseessä on tavallinen alle 3000-tilin "
        "sisällä oleva alatili.");
}

void DbParityTest::route_saldotYhdellaKyselyllaTulostiliJaKustannuspaikat()
{
    // /saldot laskee tasetilit sekä edellisten ja nykyisen kauden tuloksen yhdellä kyselyllä.
    // Yksittäisen tulostilin saldo (?tili=) oli virheellistä SQL:ää eikä toiminut kummassakaan
    // kannassa; ?kustannuspaikat ryhmitteli ilman kuuluu-saraketta, minkä Postgres hylkää.
    const auto toiminto = [this]() -> QVariant {
        // Tulostilit lisätään tähän kirjanpitoon, jotta kauden tuloksen tili on olemassa.
        // Ilman sitä tiliTyypilla palauttaa numeron 0, joka ei ole tili.
        for (const auto& tili : { qMakePair(2251, QStringLiteral("BE")), qMakePair(2371, QStringLiteral("T")) }) {
            db_.kysy(QStringLiteral("/tilit"), KpKysely::PUT, QVariantMap {
                                                                  { QStringLiteral("numero"), tili.first },
                                                                  { QStringLiteral("tyyppi"), tili.second },
                                                                  { QStringLiteral("nimi"), QStringLiteral("Tulos") },
                                                              });
        }
        kp()->tilit()->lataa(db_.kysy(QStringLiteral("/init")).toMap().value(QStringLiteral("tilit")).toList());

        for (const auto& pari : { qMakePair(QDate(2019, 3, 1), 40.0), qMakePair(QDate(2019, 6, 1), 100.0) }) {
            QVariantList viennit;
            viennit.append(QVariantMap {
                { QStringLiteral("pvm"), pari.first },
                { QStringLiteral("tili"), 1910 },
                { QStringLiteral("debet"), pari.second },
            });
            viennit.append(QVariantMap {
                { QStringLiteral("pvm"), pari.first },
                { QStringLiteral("tili"), 3000 },
                { QStringLiteral("kredit"), pari.second },
            });
            lisaaTosite(QStringLiteral("Saldo"), TositeTyyppi::TULO, viennit);
        }
        const QString tulostili = QString::number(kp()->tilit()->tiliTyypilla(TiliLaji::KAUDENTULOS).numero());
        const QVariantMap kaikki = db_.kysy(QStringLiteral("/saldot?pvm=2019-12-31")).toMap();
        const QVariantMap alussa = db_.kysy(QStringLiteral("/saldot?pvm=2019-04-01&alkusaldot&tase")).toMap();
        const QVariantMap yksi = db_.kysy(QStringLiteral("/saldot?pvm=2019-12-31&tili=3000")).toMap();
        const QVariantMap kohdennukset = db_.kysy(QStringLiteral("/saldot?pvm=2019-12-31&kustannuspaikat")).toMap();

        double kohdennettu = 0;
        for (const QVariant& k : kohdennukset)
            kohdennettu += k.toMap().value(QStringLiteral("3000")).toDouble();

        QVariantMap tulos;
        tulos.insert(QStringLiteral("pankki"), kaikki.value(QStringLiteral("1910")).toDouble());
        tulos.insert(QStringLiteral("tulos"), kaikki.value(tulostili).toDouble());
        tulos.insert(QStringLiteral("myynti"), kaikki.value(QStringLiteral("3000")).toDouble());
        tulos.insert(QStringLiteral("pankkiAlussa"), alussa.value(QStringLiteral("1910")).toDouble());
        tulos.insert(QStringLiteral("eiTulostiliaAlussa"), !alussa.contains(tulostili));
        tulos.insert(QStringLiteral("yksi"), yksi.value(QStringLiteral("3000")).toDouble());
        tulos.insert(QStringLiteral("kohdennettu"), kohdennettu);
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QCOMPARE(tulos.value(QStringLiteral("pankki")).toDouble(), 140.0);
    QCOMPARE(tulos.value(QStringLiteral("tulos")).toDouble(), 140.0);
    QCOMPARE(tulos.value(QStringLiteral("myynti")).toDouble(), 140.0);
    QCOMPARE(tulos.value(QStringLiteral("pankkiAlussa")).toDouble(), 40.0);
    QVERIFY(tulos.value(QStringLiteral("eiTulostiliaAlussa")).toBool());
    QCOMPARE(tulos.value(QStringLiteral("yksi")).toDouble(), 140.0);
    QCOMPARE(tulos.value(QStringLiteral("kohdennettu")).toDouble(), 140.0);
}

void DbParityTest::route_tilikaudetLuvutJaNumerointi()
{
    // GET /tilikaudet laskee kausien luvut ryhmitellyillä kyselyillä; tase ja täsmäys ovat
    // kertymiä, joihin kuuluvat myös tilikausien ulkopuoliset viennit.
    // POST /tilikaudet/numerointi päivittää tunnisteet erissä.
    const auto toiminto = [this]() -> QVariant {
        const auto lisaa = [this](const QDate& pvm, double euro) {
            QVariantList viennit;
            viennit.append(QVariantMap {
                { QStringLiteral("pvm"), pvm },
                { QStringLiteral("tili"), 1910 },
                { QStringLiteral("debet"), euro },
            });
            viennit.append(QVariantMap {
                { QStringLiteral("pvm"), pvm },
                { QStringLiteral("tili"), 3000 },
                { QStringLiteral("kredit"), euro },
            });
            QVariantMap map;
            map.insert(QStringLiteral("pvm"), pvm);
            map.insert(QStringLiteral("tyyppi"), TositeTyyppi::TULO);
            map.insert(QStringLiteral("tila"), Tosite::KIRJANPIDOSSA);
            map.insert(QStringLiteral("otsikko"), pvm.toString(Qt::ISODate));
            map.insert(QStringLiteral("viennit"), viennit);
            return db_.kysy(QStringLiteral("/tositteet"), KpKysely::POST, map).toMap().value(QStringLiteral("id")).toInt();
        };
        lisaa(QDate(2018, 12, 31), 7.0);
        const int kesa = lisaa(QDate(2019, 6, 1), 100.0);
        const int maalis = lisaa(QDate(2019, 3, 1), 40.0);
        lisaa(QDate(2020, 2, 1), 5.0);

        QVariantMap tulos;
        for (const QVariant& v : db_.kysy(QStringLiteral("/tilikaudet")).toList()) {
            const QVariantMap kausi = v.toMap();
            if (kausi.value(QStringLiteral("alkaa")).toDate() != QDate(2019, 1, 1))
                continue;
            tulos.insert(QStringLiteral("tase"), kausi.value(QStringLiteral("tase")).toString());
            tulos.insert(QStringLiteral("tulos"), kausi.value(QStringLiteral("tulos")).toString());
            tulos.insert(QStringLiteral("liikevaihto"), kausi.value(QStringLiteral("liikevaihto")).toString());
            tulos.insert(QStringLiteral("virhe"), kausi.value(QStringLiteral("virhe")).toBool());
            tulos.insert(QStringLiteral("viimeinen"), kausi.value(QStringLiteral("viimeinen")).toDate());
        }

        db_.kysy(QStringLiteral("/tilikaudet/numerointi"), KpKysely::POST,
            QVariantMap { { QStringLiteral("alkaa"), QDate(2019, 1, 1) }, { QStringLiteral("loppuu"), QDate(2019, 12, 31) } });
        tulos.insert(QStringLiteral("maalisTunniste"),
            db_.kysy(QStringLiteral("/tositteet/%1").arg(maalis)).toMap().value(QStringLiteral("tunniste")).toInt());
        tulos.insert(QStringLiteral("kesaTunniste"),
            db_.kysy(QStringLiteral("/tositteet/%1").arg(kesa)).toMap().value(QStringLiteral("tunniste")).toInt());
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QCOMPARE(tulos.value(QStringLiteral("tase")).toString(), QStringLiteral("147.00"));
    QCOMPARE(tulos.value(QStringLiteral("tulos")).toString(), QStringLiteral("140.00"));
    QCOMPARE(tulos.value(QStringLiteral("liikevaihto")).toString(), QStringLiteral("0.00"));
    QVERIFY(!tulos.value(QStringLiteral("virhe")).toBool());
    QCOMPARE(tulos.value(QStringLiteral("viimeinen")).toDate(), QDate(2019, 6, 1));
    QCOMPARE(tulos.value(QStringLiteral("maalisTunniste")).toInt(), 1);
    QCOMPARE(tulos.value(QStringLiteral("kesaTunniste")).toInt(), 2);
}

void DbParityTest::route_tositeLokiTilannekuvaHaetaanErikseen()
{
    // GET /tositteet/<id> palauttaa lokista JSON-tilannekuvan vain uusimmalta
    // riviltä; vanhempien rivien tilannekuva haetaan polulla /tositteet/loki/<id>.
    const auto toiminto = [this]() -> QVariant {
        QVariantList viennit;
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 3, 1) },
            { QStringLiteral("tili"), 1910 },
            { QStringLiteral("debet"), 10.0 },
        });
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 3, 1) },
            { QStringLiteral("tili"), 3000 },
            { QStringLiteral("kredit"), 10.0 },
        });
        const int id = lisaaTosite(QStringLiteral("Ensimmäinen"), TositeTyyppi::TULO, viennit);
        if (!QTest::qVerify(id > 0, "id > 0", "", __FILE__, __LINE__))
            return {};

        QVariantMap muokattu = db_.kysy(QStringLiteral("/tositteet/%1").arg(id)).toMap();
        muokattu.remove(QStringLiteral("loki"));
        muokattu.remove(QStringLiteral("liitteet"));
        muokattu.insert(QStringLiteral("otsikko"), QStringLiteral("Toinen"));
        db_.kysy(QStringLiteral("/tositteet/%1").arg(id), KpKysely::PUT, muokattu);

        const QVariantList loki = db_.kysy(QStringLiteral("/tositteet/%1").arg(id))
                                      .toMap()
                                      .value(QStringLiteral("loki"))
                                      .toList();
        if (!QTest::qVerify(loki.count() == 2, "loki.count() == 2", "", __FILE__, __LINE__))
            return {};
        const QVariantMap uusin = loki.value(0).toMap();
        const QVariantMap vanhempi = loki.value(1).toMap();

        QVariantMap tulos;
        tulos.insert(QStringLiteral("uusinOtsikko"),
            uusin.value(QStringLiteral("data")).toMap().value(QStringLiteral("otsikko")));
        tulos.insert(QStringLiteral("vanhemmallaData"), vanhempi.contains(QStringLiteral("data")));
        tulos.insert(QStringLiteral("vanhemmallaId"), vanhempi.value(QStringLiteral("id")).toInt() > 0);
        tulos.insert(QStringLiteral("vanhempiHaettuna"),
            db_.kysy(QStringLiteral("/tositteet/loki/%1").arg(vanhempi.value(QStringLiteral("id")).toInt()))
                .toMap()
                .value(QStringLiteral("otsikko")));
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QCOMPARE(tulos.value(QStringLiteral("uusinOtsikko")).toString(), QStringLiteral("Toinen"));
    QCOMPARE(tulos.value(QStringLiteral("vanhemmallaData")).toBool(), false);
    QCOMPARE(tulos.value(QStringLiteral("vanhemmallaId")).toBool(), true);
    QCOMPARE(tulos.value(QStringLiteral("vanhempiHaettuna")).toString(), QStringLiteral("Ensimmäinen"));
}

void DbParityTest::route_tositeVainViennit()
{
    const auto toiminto = [this]() -> QVariant {
        QVariantList viennit;
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 4, 1) },
            { QStringLiteral("tili"), 1910 },
            { QStringLiteral("debet"), 20.0 },
        });
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 4, 1) },
            { QStringLiteral("tili"), 3000 },
            { QStringLiteral("kredit"), 20.0 },
        });
        const int id = lisaaTosite(QStringLiteral("Viennit"), TositeTyyppi::TULO, viennit);
        const QVariantMap koko = db_.kysy(QStringLiteral("/tositteet/%1").arg(id)).toMap();
        const int vientiId = koko.value(QStringLiteral("viennit")).toList().value(0).toMap().value(QStringLiteral("id")).toInt();

        const QVariantMap kevyt = db_.kysy(QStringLiteral("/tositteet?vienti=%1&vainviennit").arg(vientiId)).toMap();
        QVariantMap tulos;
        tulos.insert(QStringLiteral("samatViennit"),
            kevyt.value(QStringLiteral("viennit")) == koko.value(QStringLiteral("viennit")));
        tulos.insert(QStringLiteral("id"), kevyt.value(QStringLiteral("id")).toInt() == id);
        tulos.insert(QStringLiteral("liitteet"), kevyt.contains(QStringLiteral("liitteet")));
        tulos.insert(QStringLiteral("loki"), kevyt.contains(QStringLiteral("loki")));
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QVERIFY(tulos.value(QStringLiteral("samatViennit")).toBool());
    QVERIFY(tulos.value(QStringLiteral("id")).toBool());
    QVERIFY(!tulos.value(QStringLiteral("liitteet")).toBool());
    QVERIFY(!tulos.value(QStringLiteral("loki")).toBool());
}

void DbParityTest::route_tositeTallennusPalauttaaTunnisteetTaiKokoTositteen()
{
    // POST/PUT /tositteet palauttaa oletuksena vain {id, tunniste, sarja} (Tosite::tallennusValmis);
    // ?palauta=tosite palauttaa koko tositteen (laskuliitteen tallennus, jaksottaja).
    const auto toiminto = [this]() -> QVariant {
        QVariantList viennit;
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 5, 1) },
            { QStringLiteral("tili"), 1910 },
            { QStringLiteral("debet"), 30.0 },
        });
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 5, 1) },
            { QStringLiteral("tili"), 3000 },
            { QStringLiteral("kredit"), 30.0 },
        });
        QVariantMap tosite;
        tosite.insert(QStringLiteral("pvm"), QDate(2019, 5, 1));
        tosite.insert(QStringLiteral("tyyppi"), TositeTyyppi::TULO);
        tosite.insert(QStringLiteral("tila"), Tosite::KIRJANPIDOSSA);
        tosite.insert(QStringLiteral("otsikko"), QStringLiteral("Kevyt vastaus"));
        tosite.insert(QStringLiteral("viennit"), viennit);

        const QVariantMap kevyt = db_.kysy(QStringLiteral("/tositteet"), KpKysely::POST, tosite).toMap();
        const int id = kevyt.value(QStringLiteral("id")).toInt();
        const QVariantMap koko = db_.kysy(QStringLiteral("/tositteet/%1?palauta=tosite").arg(id), KpKysely::PUT, tosite).toMap();
        const QVariantMap kevytPut = db_.kysy(QStringLiteral("/tositteet/%1").arg(id), KpKysely::PUT, tosite).toMap();

        QVariantMap tulos;
        tulos.insert(QStringLiteral("kevytAvaimet"), QStringList(kevyt.keys()));
        tulos.insert(QStringLiteral("kevytTunniste"), kevyt.value(QStringLiteral("tunniste")));
        tulos.insert(QStringLiteral("kevytPutAvaimet"), QStringList(kevytPut.keys()));
        tulos.insert(QStringLiteral("kokoOtsikko"), koko.value(QStringLiteral("otsikko")));
        tulos.insert(QStringLiteral("kokoVienteja"), koko.value(QStringLiteral("viennit")).toList().count());
        tulos.insert(QStringLiteral("samaId"), koko.value(QStringLiteral("id")).toInt() == id && kevytPut.value(QStringLiteral("id")).toInt() == id);
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    for (const QString& avain : tulos.value(QStringLiteral("kevytAvaimet")).toStringList())
        QVERIFY2(QStringList({ QStringLiteral("id"), QStringLiteral("tunniste"), QStringLiteral("sarja") }).contains(avain),
            qPrintable(avain));
    QVERIFY(tulos.value(QStringLiteral("kevytAvaimet")).toStringList().contains(QStringLiteral("id")));
    QVERIFY(tulos.value(QStringLiteral("kevytTunniste")).toInt() > 0);
    QCOMPARE(tulos.value(QStringLiteral("kevytPutAvaimet")).toStringList(), tulos.value(QStringLiteral("kevytAvaimet")).toStringList());
    QCOMPARE(tulos.value(QStringLiteral("kokoOtsikko")).toString(), QStringLiteral("Kevyt vastaus"));
    QCOMPARE(tulos.value(QStringLiteral("kokoVienteja")).toInt(), 2);
    QVERIFY(tulos.value(QStringLiteral("samaId")).toBool());
}

void DbParityTest::route_tositeListaLiitteetJaSumma()
{
    // /tositteet-listan liitteitä ja summaa ei lasketa koko taulusta vaan rajauksen tositteille
    const auto toiminto = [this]() -> QVariant {
        QVariantList viennit;
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 3, 1) },
            { QStringLiteral("tili"), 1910 },
            { QStringLiteral("debet"), 12.5 },
        });
        viennit.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 3, 1) },
            { QStringLiteral("tili"), 3000 },
            { QStringLiteral("kredit"), 12.5 },
        });
        const int summallinen = lisaaTosite(QStringLiteral("Summa"), TositeTyyppi::TULO, viennit);
        lisaaTosite(QStringLiteral("Tyhja"));
        QMap<QString, QString> meta;
        meta.insert(QStringLiteral("Filename"), QStringLiteral("kuitti.pdf"));
        meta.insert(QStringLiteral("Content-type"), QStringLiteral("application/pdf"));
        db_.lahetaTiedosto(QStringLiteral("/liitteet/%1").arg(summallinen), QByteArray("%PDF-1.4 a"), meta);
        db_.lahetaTiedosto(QStringLiteral("/liitteet/%1").arg(summallinen), QByteArray("%PDF-1.4 b"), meta);

        QVariantList tulos;
        const QVariantList lista = db_.kysy(QStringLiteral("/tositteet?alkupvm=2019-01-01&loppupvm=2019-12-31&jarjestys=tosite")).toList();
        for (const QVariant& v : lista) {
            const QVariantMap m = v.toMap();
            tulos.append(QVariantMap {
                { QStringLiteral("otsikko"), m.value(QStringLiteral("otsikko")) },
                { QStringLiteral("liitteita"), m.value(QStringLiteral("liitteita")).toInt() },
                { QStringLiteral("summa"), m.value(QStringLiteral("summa")).toDouble() },
                { QStringLiteral("summaPuuttuu"), !m.contains(QStringLiteral("summa")) },
            });
        }
        return tulos;
    };
    const QVariantList tulos = suoritaMolemmissa(toiminto).toList();
    if (tulos.isEmpty())
        return;
    QCOMPARE(tulos.count(), 2);
    const QVariantMap summa = tulos.value(0).toMap();
    const QVariantMap tyhja = tulos.value(1).toMap();
    QCOMPARE(summa.value(QStringLiteral("otsikko")).toString(), QStringLiteral("Summa"));
    QCOMPARE(summa.value(QStringLiteral("liitteita")).toInt(), 2);
    QCOMPARE(summa.value(QStringLiteral("summa")).toDouble(), 12.5);
    QCOMPARE(tyhja.value(QStringLiteral("liitteita")).toInt(), 0);
    QVERIFY(tyhja.value(QStringLiteral("summaPuuttuu")).toBool());
}

void DbParityTest::selaus_sqliteRivitVastaavatViennitReittia()
{
    // SelausModel::lataaSqlite hakee merkkaukset ja erät koko selaukselle kerralla;
    // rivien tekstien on oltava samat kuin /viennit-reitin kautta muodostetuilla riveillä
    QVERIFY(db_.avaaSqlite());

    QVariantList laskuViennit;
    laskuViennit.append(QVariantMap {
        { QStringLiteral("pvm"), QDate(2019, 3, 1) },
        { QStringLiteral("tili"), 1910 },
        { QStringLiteral("debet"), 50.0 },
        { QStringLiteral("era"), QVariantMap { { QStringLiteral("id"), Kitsas::UUSI_ERA } } },
    });
    laskuViennit.append(QVariantMap {
        { QStringLiteral("pvm"), QDate(2019, 3, 1) },
        { QStringLiteral("tili"), 3000 },
        { QStringLiteral("kredit"), 50.0 },
    });
    const int lasku = lisaaTosite(QStringLiteral("Lasku"), TositeTyyppi::TULO, laskuViennit);
    int eraId = 0;
    for (const QVariant& v : db_.kysy(QStringLiteral("/tositteet/%1").arg(lasku)).toMap().value(QStringLiteral("viennit")).toList()) {
        if (v.toMap().value(QStringLiteral("tili")).toInt() == 1910)
            eraId = v.toMap().value(QStringLiteral("id")).toInt();
    }
    QVERIFY(eraId > 0);

    QVariantList maksuViennit;
    maksuViennit.append(QVariantMap {
        { QStringLiteral("pvm"), QDate(2019, 3, 1) },
        { QStringLiteral("tili"), 3000 },
        { QStringLiteral("debet"), 20.0 },
    });
    maksuViennit.append(QVariantMap {
        { QStringLiteral("pvm"), QDate(2019, 3, 1) },
        { QStringLiteral("tili"), 1910 },
        { QStringLiteral("kredit"), 20.0 },
        { QStringLiteral("era"), QVariantMap { { QStringLiteral("id"), eraId } } },
    });
    lisaaTosite(QStringLiteral("Maksu"), TositeTyyppi::TULO, maksuViennit);

    const auto rivit = [](const SelausModel& malli) {
        QStringList lista;
        for (int i = 0; i < malli.rowCount(QModelIndex()); i++) {
            QStringList sarakkeet;
            for (int s : { SelausModel::TOSITE, SelausModel::TILI, SelausModel::DEBET,
                     SelausModel::KREDIT, SelausModel::KOHDENNUS }) {
                sarakkeet << malli.data(malli.index(i, s), Qt::DisplayRole).toString();
            }
            sarakkeet << malli.data(malli.index(i, SelausModel::PVM), Qt::EditRole).toString();
            lista << sarakkeet.join('|');
        }
        lista.sort();
        return lista;
    };

    SelausModel sqlMalli;
    sqlMalli.lataaSqlite(kp()->sqlite(), QDate(2019, 1, 1), QDate(2019, 12, 31));

    SelausModel reittiMalli;
    QVariant viennit = db_.kysy(QStringLiteral("/viennit?alkupvm=2019-01-01&loppupvm=2019-12-31"));
    reittiMalli.tietoSaapuu(&viennit);

    const QStringList sqlRivit = rivit(sqlMalli);
    QCOMPARE(sqlRivit.count(), 4);
    QCOMPARE(sqlRivit, rivit(reittiMalli));

    // Maksun erärivillä näkyy laskun tositetunnus
    int eranViittaukset = 0;
    for (int i = 0; i < sqlMalli.rowCount(QModelIndex()); i++) {
        if (!sqlMalli.data(sqlMalli.index(i, SelausModel::KOHDENNUS), Qt::DisplayRole).toString().isEmpty())
            eranViittaukset++;
    }
    QCOMPARE(eranViittaukset, 1);

    db_.sulje();
}

void DbParityTest::selaus_sqlitePaivamaaraEiTulkitseLainausmerkkiaSqliksi()
{
    // lataaSqlite sitoo päivämäärät; epäkelpo alku-päivä ei saa palauttaa kaikkia rivejä.
    QVERIFY(db_.avaaSqlite());
    QVariantList viennit;
    viennit.append(QVariantMap {
        { QStringLiteral("pvm"), QDate(2019, 3, 15) },
        { QStringLiteral("tili"), 1910 },
        { QStringLiteral("debet"), 11.0 },
    });
    viennit.append(QVariantMap {
        { QStringLiteral("pvm"), QDate(2019, 3, 15) },
        { QStringLiteral("tili"), 3000 },
        { QStringLiteral("kredit"), 11.0 },
    });
    lisaaTosite(QStringLiteral("Maalis"), TositeTyyppi::TULO, viennit);

    SelausModel ok;
    ok.lataaSqlite(kp()->sqlite(), QDate(2019, 1, 1), QDate(2019, 12, 31));
    QCOMPARE(ok.rowCount(QModelIndex()), 2);

    // Epäkelpo ISO-päivä (QDate invalid) → BETWEEN null → tyhjä tulos molemmissa ajureissa
    SelausModel huono;
    huono.lataaSqlite(kp()->sqlite(), QDate(), QDate(2019, 12, 31));
    QCOMPARE(huono.rowCount(QModelIndex()), 0);

    db_.sulje();
}

void DbParityTest::route_tuontitulkkiLoytaaKumppaninIbanilla()
{
    // Menorivi hakee kumppanin ensisijaisesti ibanilla (kumppaniIbanilla).
    // Väärällä ibanilla ei saa tarttua toiseen kumppaniin; nimellä löytyy tarvittaessa.
    const auto toiminto = [this]() -> QVariant {
        const int oikea = db_.kysy(QStringLiteral("/kumppanit"), KpKysely::POST, QVariantMap {
                                                                                     { QStringLiteral("nimi"), QStringLiteral("Iban Oikea") },
                                                                                     { QStringLiteral("iban"), QVariantList { QStringLiteral("FI2112345600000785") } },
                                                                                 })
                              .toMap()
                              .value(QStringLiteral("id"))
                              .toInt();
        db_.kysy(QStringLiteral("/kumppanit"), KpKysely::POST, QVariantMap {
                                                                   { QStringLiteral("nimi"), QStringLiteral("Iban Vaara") },
                                                                   { QStringLiteral("iban"), QVariantList { QStringLiteral("FI5542345670000081") } },
                                                               });

        QVariantList tapahtumat;
        tapahtumat.append(QVariantMap {
            { QStringLiteral("euro"), -15.0 },
            { QStringLiteral("pvm"), QDate(2019, 3, 10) },
            { QStringLiteral("iban"), QStringLiteral("FI2112345600000785") },
            { QStringLiteral("saajamaksaja"), QStringLiteral("Iban Vaara") },
        });
        tapahtumat.append(QVariantMap {
            { QStringLiteral("euro"), -15.0 },
            { QStringLiteral("pvm"), QDate(2019, 3, 10) },
            { QStringLiteral("iban"), QStringLiteral("FI0000000000000000") },
            { QStringLiteral("saajamaksaja"), QStringLiteral("Iban Vaara") },
        });
        const QVariantList tulkitut = db_.kysy(QStringLiteral("/tuontitulkki"), KpKysely::POST,
                                             QVariantMap { { QStringLiteral("tyyppi"), TositeTyyppi::TILIOTE },
                                                 { QStringLiteral("tapahtumat"), tapahtumat } })
                                          .toMap()
                                          .value(QStringLiteral("tapahtumat"))
                                          .toList();

        QVariantMap tulos;
        tulos.insert(QStringLiteral("oikeaId"), oikea);
        tulos.insert(QStringLiteral("ibanillaId"),
            tulkitut.value(0).toMap().value(QStringLiteral("saajamaksajaid")).toInt());
        tulos.insert(QStringLiteral("ibanillaNimi"),
            tulkitut.value(0).toMap().value(QStringLiteral("saajamaksaja")).toString());
        tulos.insert(QStringLiteral("vaaraIbanNimella"),
            tulkitut.value(1).toMap().value(QStringLiteral("saajamaksaja")).toString());
        tulos.insert(QStringLiteral("vaaraIbanId"),
            tulkitut.value(1).toMap().value(QStringLiteral("saajamaksajaid")).toInt());
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QCOMPARE(tulos.value(QStringLiteral("ibanillaId")).toInt(), tulos.value(QStringLiteral("oikeaId")).toInt());
    QCOMPARE(tulos.value(QStringLiteral("ibanillaNimi")).toString(), QStringLiteral("Iban Oikea"));
    QCOMPARE(tulos.value(QStringLiteral("vaaraIbanNimella")).toString(), QStringLiteral("Iban Vaara"));
    QVERIFY(tulos.value(QStringLiteral("vaaraIbanId")).toInt() > 0);
    QVERIFY(tulos.value(QStringLiteral("vaaraIbanId")).toInt() != tulos.value(QStringLiteral("oikeaId")).toInt());
}

void DbParityTest::route_tuontitulkkiIbanEiTulkitseLainausmerkkiaSqliksi()
{
    // kumppaniIbanilla sitoo ibanin. Injektioeihto ei saa osua olemassa olevaan
    // kumppaniin; nimiton saaja jää tunnistamatta.
    const auto toiminto = [this]() -> QVariant {
        db_.kysy(QStringLiteral("/kumppanit"), KpKysely::POST, QVariantMap {
                                                                   { QStringLiteral("nimi"), QStringLiteral("Iban Oikea") },
                                                                   { QStringLiteral("iban"), QVariantList { QStringLiteral("FI2112345600000785") } },
                                                               });

        QVariantList tapahtumat;
        tapahtumat.append(QVariantMap {
            { QStringLiteral("euro"), -15.0 },
            { QStringLiteral("pvm"), QDate(2019, 3, 10) },
            { QStringLiteral("iban"), QStringLiteral("FI' OR '1'='1") },
            { QStringLiteral("saajamaksaja"), QStringLiteral("Tuntematon") },
        });
        const QVariantList tulkitut = db_.kysy(QStringLiteral("/tuontitulkki"), KpKysely::POST,
                                             QVariantMap { { QStringLiteral("tyyppi"), TositeTyyppi::TILIOTE },
                                                 { QStringLiteral("tapahtumat"), tapahtumat } })
                                          .toMap()
                                          .value(QStringLiteral("tapahtumat"))
                                          .toList();

        QVariantMap tulos;
        tulos.insert(QStringLiteral("id"),
            tulkitut.value(0).toMap().value(QStringLiteral("saajamaksajaid")).toInt());
        tulos.insert(QStringLiteral("nimi"),
            tulkitut.value(0).toMap().value(QStringLiteral("saajamaksaja")).toString());
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QCOMPARE(tulos.value(QStringLiteral("id")).toInt(), 0);
    QCOMPARE(tulos.value(QStringLiteral("nimi")).toString(), QStringLiteral("Tuntematon"));
}

void DbParityTest::route_tuontitulkkiNimiJossaLainausmerkkiLoytyy()
{
    // kumppaniNimella LIKE ? — nimi, jossa on ', löytyy eikä tulkita SQL:ksi.
    const auto toiminto = [this]() -> QVariant {
        const QString nimi = QStringLiteral("O'Brien Oy");
        const int odotettu = db_.kysy(QStringLiteral("/kumppanit"), KpKysely::POST, QVariantMap {
                                                                                        { QStringLiteral("nimi"), nimi },
                                                                                    })
                                 .toMap()
                                 .value(QStringLiteral("id"))
                                 .toInt();

        QVariantList tapahtumat;
        tapahtumat.append(QVariantMap {
            { QStringLiteral("euro"), 20.0 },
            { QStringLiteral("pvm"), QDate(2019, 3, 10) },
            { QStringLiteral("saajamaksaja"), nimi },
        });
        const QVariantList tulkitut = db_.kysy(QStringLiteral("/tuontitulkki"), KpKysely::POST,
                                             QVariantMap { { QStringLiteral("tyyppi"), TositeTyyppi::TILIOTE },
                                                 { QStringLiteral("tapahtumat"), tapahtumat } })
                                          .toMap()
                                          .value(QStringLiteral("tapahtumat"))
                                          .toList();

        QVariantMap tulos;
        tulos.insert(QStringLiteral("odotettu"), odotettu);
        tulos.insert(QStringLiteral("loytyi"),
            tulkitut.value(0).toMap().value(QStringLiteral("saajamaksajaid")).toInt());
        tulos.insert(QStringLiteral("nimi"),
            tulkitut.value(0).toMap().value(QStringLiteral("saajamaksaja")).toString());
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QCOMPARE(tulos.value(QStringLiteral("loytyi")).toInt(), tulos.value(QStringLiteral("odotettu")).toInt());
    QCOMPARE(tulos.value(QStringLiteral("nimi")).toString(), QStringLiteral("O'Brien Oy"));
}

void DbParityTest::route_tuontitulkkiLoytaaViitteettomanEran()
{
    // Tiliotteen tulkinta löytää kumppanin avoimen, oikean suuruisen erän ilman viitettä.
    // Kyselyt olivat aiemmin moniselitteisiä (pvm, kumppani, id sekä Viennissä että Tositteella)
    // eivätkä toimineet kummassakaan kannassa.
    const auto toiminto = [this]() -> QVariant {
        const int kumppani = db_.kysy(QStringLiteral("/kumppanit"), KpKysely::POST,
                                    QVariantMap { { QStringLiteral("nimi"), QStringLiteral("Tulkki Oy") } })
                                 .toMap()
                                 .value(QStringLiteral("id"))
                                 .toInt();
        const QVariantMap kumppaniMap { { QStringLiteral("id"), kumppani } };

        const auto eranAloitus = [&](int tyyppi, const QString& puoli, double euro) {
            QVariantList viennit;
            viennit.append(QVariantMap {
                { QStringLiteral("pvm"), QDate(2019, 3, 1) },
                { QStringLiteral("tili"), 1910 },
                { QStringLiteral("tyyppi"), tyyppi },
                { puoli, euro },
                { QStringLiteral("kumppani"), kumppaniMap },
                { QStringLiteral("era"), QVariantMap { { QStringLiteral("id"), Kitsas::UUSI_ERA } } },
            });
            viennit.append(QVariantMap {
                { QStringLiteral("pvm"), QDate(2019, 3, 1) },
                { QStringLiteral("tili"), 3000 },
                { puoli == QLatin1String("debet") ? QStringLiteral("kredit") : QStringLiteral("debet"), euro },
            });
            const int id = lisaaTosite(QStringLiteral("Erä"), TositeTyyppi::TULO, viennit);
            for (const QVariant& v : db_.kysy(QStringLiteral("/tositteet/%1").arg(id)).toMap().value(QStringLiteral("viennit")).toList()) {
                if (v.toMap().value(QStringLiteral("tili")).toInt() == 1910)
                    return v.toMap().value(QStringLiteral("id")).toInt();
            }
            return 0;
        };
        const int myyntiEra = eranAloitus(TositeVienti::MYYNTI + TositeVienti::VASTAKIRJAUS, QStringLiteral("debet"), 100.0);
        const int ostoEra = eranAloitus(TositeVienti::OSTO + TositeVienti::VASTAKIRJAUS, QStringLiteral("kredit"), 40.0);

        QVariantList tapahtumat;
        tapahtumat.append(QVariantMap {
            { QStringLiteral("euro"), 100.0 },
            { QStringLiteral("pvm"), QDate(2019, 3, 10) },
            { QStringLiteral("saajamaksaja"), QStringLiteral("Tulkki Oy") },
        });
        tapahtumat.append(QVariantMap {
            { QStringLiteral("euro"), -40.0 },
            { QStringLiteral("pvm"), QDate(2019, 3, 10) },
            { QStringLiteral("saajamaksaja"), QStringLiteral("Tulkki Oy") },
        });
        const QVariantList tulkitut = db_.kysy(QStringLiteral("/tuontitulkki"), KpKysely::POST,
                                             QVariantMap { { QStringLiteral("tyyppi"), TositeTyyppi::TILIOTE },
                                                 { QStringLiteral("tapahtumat"), tapahtumat } })
                                          .toMap()
                                          .value(QStringLiteral("tapahtumat"))
                                          .toList();
        QVariantMap tulos;
        tulos.insert(QStringLiteral("tuloEraOikein"),
            tulkitut.value(0).toMap().value(QStringLiteral("era")).toMap().value(QStringLiteral("id")).toInt() == myyntiEra);
        tulos.insert(QStringLiteral("tuloTili"), tulkitut.value(0).toMap().value(QStringLiteral("tili")).toInt());
        tulos.insert(QStringLiteral("menoEraOikein"),
            tulkitut.value(1).toMap().value(QStringLiteral("era")).toMap().value(QStringLiteral("id")).toInt() == ostoEra);
        tulos.insert(QStringLiteral("menoTili"), tulkitut.value(1).toMap().value(QStringLiteral("tili")).toInt());
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return;
    QVERIFY(tulos.value(QStringLiteral("tuloEraOikein")).toBool());
    QCOMPARE(tulos.value(QStringLiteral("tuloTili")).toInt(), 1910);
    QVERIFY(tulos.value(QStringLiteral("menoEraOikein")).toBool());
    QCOMPARE(tulos.value(QStringLiteral("menoTili")).toInt(), 1910);
}

void DbParityTest::route_taseErittelyEratJaMuutokset()
{
    // EraRoute::taysiErittely hakee erien alkusaldot ja kauden muutokset kaikille tilin erille kerralla
    const auto toiminto = [this]() -> QVariant {
        QVariantList aloitus;
        aloitus.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 2, 1) },
            { QStringLiteral("tili"), 1910 },
            { QStringLiteral("debet"), 80.0 },
            { QStringLiteral("selite"), QStringLiteral("Aloitus") },
            { QStringLiteral("era"), QVariantMap { { QStringLiteral("id"), Kitsas::UUSI_ERA } } },
        });
        aloitus.append(QVariantMap {
            { QStringLiteral("pvm"), QDate(2019, 2, 1) },
            { QStringLiteral("tili"), 3000 },
            { QStringLiteral("kredit"), 80.0 },
        });
        const int aloitusId = lisaaTosite(QStringLiteral("Aloitus"), TositeTyyppi::TULO, aloitus);
        int eraId = 0;
        for (const QVariant& v : db_.kysy(QStringLiteral("/tositteet/%1").arg(aloitusId)).toMap().value(QStringLiteral("viennit")).toList()) {
            if (v.toMap().value(QStringLiteral("tili")).toInt() == 1910)
                eraId = v.toMap().value(QStringLiteral("id")).toInt();
        }

        for (double euro : { 30.0, 15.0 }) {
            QVariantList maksu;
            maksu.append(QVariantMap {
                { QStringLiteral("pvm"), QDate(2019, 6, 1) },
                { QStringLiteral("tili"), 3000 },
                { QStringLiteral("debet"), euro },
            });
            maksu.append(QVariantMap {
                { QStringLiteral("pvm"), QDate(2019, 6, 1) },
                { QStringLiteral("tili"), 1910 },
                { QStringLiteral("kredit"), euro },
                { QStringLiteral("selite"), QStringLiteral("Maksu") },
                { QStringLiteral("era"), QVariantMap { { QStringLiteral("id"), eraId } } },
            });
            lisaaTosite(QStringLiteral("Maksu"), TositeTyyppi::TULO, maksu);
        }

        Tili* tili = kp()->tilit()->tili(1910);
        if (!QTest::qVerify(tili != nullptr, "tili", "", __FILE__, __LINE__))
            return {};
        const int vanhaTapa = tili->luku(QStringLiteral("erittely"));
        tili->set(QStringLiteral("erittely"), static_cast<int>(Tili::TASEERITTELY_TAYSI));
        const QVariantMap erittely = db_.kysy(QStringLiteral("/erat/erittely?alkaa=2019-04-01&loppuu=2019-12-31")).toMap();
        tili->set(QStringLiteral("erittely"), vanhaTapa);

        QVariantList tulos;
        for (const QVariant& v : erittely.value(QStringLiteral("1910T")).toList()) {
            const QVariantMap emap = v.toMap();
            QVariantList kausi;
            for (const QVariant& m : emap.value(QStringLiteral("kausi")).toList())
                kausi.append(m.toMap().value(QStringLiteral("eur")).toString());
            tulos.append(QVariantMap {
                { QStringLiteral("era"), emap.value(QStringLiteral("era")).toMap().value(QStringLiteral("eur")).toString() },
                { QStringLiteral("ennen"), emap.value(QStringLiteral("ennen")).toString() },
                { QStringLiteral("kausi"), kausi },
                { QStringLiteral("saldo"), emap.value(QStringLiteral("saldo")).toString() },
            });
        }
        return tulos;
    };
    const QVariantList tulos = suoritaMolemmissa(toiminto).toList();
    if (tulos.isEmpty())
        return;
    const QVariantMap era = tulos.value(0).toMap();
    QCOMPARE(era.value(QStringLiteral("ennen")).toString(), Euro::fromCents(8000).toString());
    QCOMPARE(era.value(QStringLiteral("kausi")).toList().count(), 2);
    QCOMPARE(era.value(QStringLiteral("saldo")).toString(), Euro::fromCents(3500).toString());
}

void DbParityTest::route_kumppaniValimuistiTyhjeneeKirjanpidonVaihtuessa()
{
    // TositeRoute muistaa nimellä luodut kumppanit; toisessa kirjanpidossa sama id on eri kumppani
    const auto lisaaNimella = [this](const QString& nimi) {
        QVariantMap map;
        map.insert(QStringLiteral("pvm"), QDate(2019, 3, 1));
        map.insert(QStringLiteral("tyyppi"), TositeTyyppi::TULO);
        map.insert(QStringLiteral("tila"), Tosite::KIRJANPIDOSSA);
        map.insert(QStringLiteral("otsikko"), nimi);
        map.insert(QStringLiteral("kumppani"), QVariantMap { { QStringLiteral("nimi"), nimi } });
        const int id = db_.kysy(QStringLiteral("/tositteet"), KpKysely::POST, map).toMap().value(QStringLiteral("id")).toInt();
        return db_.kysy(QStringLiteral("/tositteet/%1").arg(id)).toMap().value(QStringLiteral("kumppani")).toMap().value(QStringLiteral("nimi")).toString();
    };

    QVERIFY(db_.avaaSqlite());
    QCOMPARE(lisaaNimella(QStringLiteral("Muistettu Oy")), QStringLiteral("Muistettu Oy"));

    QVERIFY(db_.avaaSqlite());
    db_.kysy(QStringLiteral("/kumppanit"), KpKysely::POST, QVariantMap { { QStringLiteral("nimi"), QStringLiteral("Toinen Oy") } });
    QCOMPARE(lisaaNimella(QStringLiteral("Muistettu Oy")), QStringLiteral("Muistettu Oy"));
    db_.sulje();
}

void DbParityTest::route_alvIlmoituksenMuokkausTunnistetaan()
{
    // Uuteen alv-ilmoitukseen tallennetaan kauden alv-kirjausten sormenjälki (TositeRoute),
    // ja GET /alv vertaa sitä kauden nykyisiin kirjauksiin: alv-kirjausten muutos merkitsee
    // ilmoituksen muokatuksi, alvittomat muutokset, muut kaudet, poistetut tositteet ja
    // alv-ilmoitustositteen omat viennit eivät. Vanhat sormenjäljettömät ilmoitukset
    // tarkistetaan kertaalleen PUT /alv/<id> -kutsulla.
    const auto toiminto = [this]() -> QVariant {
        const auto vienti = [](const QDate& pvm, int tili, double debet, double kredit,
                                int alvkoodi = 0, double alvprosentti = 0.0) {
            QVariantMap map {
                { QStringLiteral("pvm"), pvm },
                { QStringLiteral("tili"), tili },
            };
            if (debet != 0.0)
                map.insert(QStringLiteral("debet"), debet);
            if (kredit != 0.0)
                map.insert(QStringLiteral("kredit"), kredit);
            if (alvkoodi) {
                map.insert(QStringLiteral("alvkoodi"), alvkoodi);
                map.insert(QStringLiteral("alvprosentti"), alvprosentti);
            }
            return QVariant(map);
        };
        const auto tosite = [](const QDate& pvm, int tyyppi, const QVariantList& viennit) {
            QVariantMap map;
            map.insert(QStringLiteral("pvm"), pvm);
            map.insert(QStringLiteral("tyyppi"), tyyppi);
            map.insert(QStringLiteral("tila"), Tosite::KIRJANPIDOSSA);
            map.insert(QStringLiteral("otsikko"), QStringLiteral("Alv-testi"));
            map.insert(QStringLiteral("viennit"), viennit);
            return map;
        };
        const auto myynti = [&](const QDate& pvm, double netto) {
            return tosite(pvm, TositeTyyppi::TULO, {
                                                       vienti(pvm, 1910, netto * 1.255, 0),
                                                       vienti(pvm, 3000, 0, netto, AlvKoodi::MYYNNIT_NETTO, 25.5),
                                                   });
        };
        const auto alvIlmoitus = [&](const QDate& alkaa, const QDate& paattyy) {
            // Ilmoitustositteen omalla alv-koodillisella viennillä ei saa olla vaikutusta
            QVariantMap map = tosite(paattyy, TositeTyyppi::ALVLASKELMA,
                { vienti(paattyy, 1910, 0, 25.5, AlvKoodi::MYYNNIT_NETTO + AlvKoodi::ALVKIRJAUS, 25.5) });
            map.insert(QStringLiteral("alv"), QVariantMap {
                                                  { QStringLiteral("kausialkaa"), alkaa },
                                                  { QStringLiteral("kausipaattyy"), paattyy },
                                                  { QStringLiteral("maksettava"), QStringLiteral("25.50") },
                                                  { QStringLiteral("koodit"), QVariantMap { { QStringLiteral("301"), 2550 } } },
                                              });
            return map;
        };
        const auto lisaa = [this](const QVariantMap& map) {
            return db_.kysy(QStringLiteral("/tositteet"), KpKysely::POST, map)
                .toMap()
                .value(QStringLiteral("id"))
                .toInt();
        };
        const auto tila = [this](int alvId) -> QString {
            // Sormenjälki vertaillaan vain ?tarkista-kutsulla (alv-sivu). Pelkkä /alv
            // palauttaa tallennetun tilan tekemättä koosteita.
            const QVariantList lista = db_.kysy(QStringLiteral("/alv?tarkista")).toList();
            for (const QVariant& item : lista) {
                const QVariantMap map = item.toMap();
                if (map.value(QStringLiteral("id")).toInt() != alvId)
                    continue;
                if (!map.value(QStringLiteral("tarkistettu")).toBool())
                    return QStringLiteral("tarkistamaton");
                return map.value(QStringLiteral("muokattu")).toBool() ? QStringLiteral("muokattu")
                                                                      : QStringLiteral("ok");
            }
            return QStringLiteral("puuttuu");
        };

        const QDate maalis(2019, 3, 1);
        const QDate maalisLoppu(2019, 3, 31);
        const int myyntiId = lisaa(myynti(QDate(2019, 3, 5), 100.0));
        const int alvId = lisaa(alvIlmoitus(maalis, maalisLoppu));

        QVariantMap tulos;
        tulos.insert(QStringLiteral("1_uusi"), tila(alvId));

        lisaa(tosite(QDate(2019, 3, 10), TositeTyyppi::MENO,
            { vienti(QDate(2019, 3, 10), 4000, 10.0, 0), vienti(QDate(2019, 3, 10), 1910, 0, 10.0) }));
        tulos.insert(QStringLiteral("2_alvitonMuutos"), tila(alvId));

        lisaa(myynti(QDate(2019, 4, 2), 50.0));
        tulos.insert(QStringLiteral("3_toinenKausi"), tila(alvId));

        const int poistettava = lisaa(myynti(QDate(2019, 3, 20), 70.0));
        tulos.insert(QStringLiteral("4_lisatty"), tila(alvId));
        db_.kysy(QStringLiteral("/tositteet/%1").arg(poistettava), KpKysely::DELETE);
        tulos.insert(QStringLiteral("5_poistettu"), tila(alvId));

        db_.kysy(QStringLiteral("/tositteet/%1").arg(myyntiId), KpKysely::PUT, myynti(QDate(2019, 3, 5), 200.0));
        tulos.insert(QStringLiteral("6_summaMuutettu"), tila(alvId));
        db_.kysy(QStringLiteral("/tositteet/%1").arg(myyntiId), KpKysely::PUT, myynti(QDate(2019, 3, 5), 100.0));
        tulos.insert(QStringLiteral("7_palautettu"), tila(alvId));

        // Vanha ilmoitus ilman sormenjälkeä: poistetaan tallennettu sormenjälki suoraan kannasta
        const int vanhaId = lisaa(alvIlmoitus(QDate(2019, 5, 1), QDate(2019, 5, 31)));
        QSqlQuery kysely(db_.sql());
        kysely.exec(QStringLiteral("SELECT json FROM Tosite WHERE id=%1").arg(vanhaId));
        kysely.next();
        QVariantMap json = QJsonDocument::fromJson(kysely.value(0).toString().toUtf8()).toVariant().toMap();
        QVariantMap alv = json.value(QStringLiteral("alv")).toMap();
        if (!alv.remove(QStringLiteral("sormenjalki")))
            return QStringLiteral("uudella ilmoituksella ei ollut sormenjälkeä");
        json.insert(QStringLiteral("alv"), alv);
        kysely.prepare(QStringLiteral("UPDATE Tosite SET json=? WHERE id=?"));
        kysely.addBindValue(QString::fromUtf8(QJsonDocument::fromVariant(json).toJson(QJsonDocument::Compact)));
        kysely.addBindValue(vanhaId);
        if (!kysely.exec())
            return kysely.lastError().text();

        tulos.insert(QStringLiteral("8_vanha"), tila(vanhaId));
        for (const QVariant& item : db_.kysy(QStringLiteral("/alv")).toList()) {
            if (item.toMap().value(QStringLiteral("id")).toInt() == vanhaId)
                tulos.insert(QStringLiteral("8_vanhanKoodit"), item.toMap().value(QStringLiteral("koodit")));
        }
        db_.kysy(QStringLiteral("/alv/%1").arg(vanhaId), KpKysely::PUT,
            QVariantMap { { QStringLiteral("tarkistus"), QStringLiteral("ok") } });
        tulos.insert(QStringLiteral("9_vanhaTarkistettu"), tila(vanhaId));
        lisaa(myynti(QDate(2019, 5, 15), 10.0));
        tulos.insert(QStringLiteral("10_vanhaMuutettu"), tila(vanhaId));
        db_.kysy(QStringLiteral("/alv/%1").arg(vanhaId), KpKysely::PUT,
            QVariantMap { { QStringLiteral("tarkistus"), QStringLiteral("muokattu") } });
        tulos.insert(QStringLiteral("11_merkittyMuokatuksi"), tila(vanhaId));

        return tulos;
    };
    const QVariant tulos = suoritaMolemmissa(toiminto);
    if (!db_.postgresKaytossa())
        return;
    const QVariantMap odotettu {
        { QStringLiteral("1_uusi"), QStringLiteral("ok") },
        { QStringLiteral("2_alvitonMuutos"), QStringLiteral("ok") },
        { QStringLiteral("3_toinenKausi"), QStringLiteral("ok") },
        { QStringLiteral("4_lisatty"), QStringLiteral("muokattu") },
        { QStringLiteral("5_poistettu"), QStringLiteral("ok") },
        { QStringLiteral("6_summaMuutettu"), QStringLiteral("muokattu") },
        { QStringLiteral("7_palautettu"), QStringLiteral("ok") },
        { QStringLiteral("8_vanha"), QStringLiteral("tarkistamaton") },
        { QStringLiteral("8_vanhanKoodit"), QVariantMap { { QStringLiteral("301"), 2550 } } },
        { QStringLiteral("9_vanhaTarkistettu"), QStringLiteral("ok") },
        { QStringLiteral("10_vanhaMuutettu"), QStringLiteral("muokattu") },
        { QStringLiteral("11_merkittyMuokatuksi"), QStringLiteral("muokattu") },
    };
    vertaa(tulos, odotettu, QStringLiteral("Alv-ilmoituksen tila"));
}

void DbParityTest::route_eratListaaAvoimetTaseEratMolemmissa()
{
    // Regressiotesti: "Valitse tase-erä" -dialogin lista (/erat) oli tyhjä Postgresilla,
    // koska kysely valitsi ei-koostettuja sarakkeita (a.selite, tosite.pvm...) ilman että ne
    // olivat GROUP BY:ssä. SQLite sallii tämän, PostgreSQL palauttaa virheen ja reitti
    // palautti tyhjän listan. Ks. MIGRATION_NOTES.md.
    const auto toiminto = [this]() -> QVariant {
        const auto rivi = [](const QString& tunniste, int tili, double debet, double kredit, int eraId) {
            QVariantMap vienti {
                { QStringLiteral("pvm"), QDate(2019, 3, 1) },
                { QStringLiteral("tili"), tili },
                { QStringLiteral("selite"), tunniste },
            };
            if (debet > 0)
                vienti.insert(QStringLiteral("debet"), debet);
            if (kredit > 0)
                vienti.insert(QStringLiteral("kredit"), kredit);
            if (eraId)
                vienti.insert(QStringLiteral("era"), QVariantMap { { QStringLiteral("id"), eraId } });
            return vienti;
        };

        // Uusi erä: 100 € myyntisaamista (era.id -1 = UUSI_ERA)
        lisaaTosite(QStringLiteral("Lasku"), TositeTyyppi::TULO,
            { rivi(QStringLiteral("Myyntilasku"), 1700, 100.0, 0.0, -1),
                rivi(QStringLiteral("Myynti"), 3000, 0.0, 100.0, 0) });

        const QVariantList avoimet = db_.kysy(QStringLiteral("/erat?tili=1700")).toList();
        if (!QTest::qVerify(avoimet.count() == 1, "avoimet.count() == 1",
                "Avoin tase-erä puuttuu /erat-listalta", __FILE__, __LINE__))
            return {};
        const int eraId = avoimet.first().toMap().value(QStringLiteral("id")).toInt();
        if (!QTest::qVerify(eraId > 0, "eraId > 0", "", __FILE__, __LINE__))
            return {};

        // Osasuoritus 40 € samalle erälle
        lisaaTosite(QStringLiteral("Maksu"), TositeTyyppi::TULO,
            { rivi(QStringLiteral("Osasuoritus"), 1910, 40.0, 0.0, 0),
                rivi(QStringLiteral("Osasuoritus"), 1700, 0.0, 40.0, eraId) });

        QVariantMap ulos;
        ulos.insert(QStringLiteral("avoimet"), db_.kysy(QStringLiteral("/erat?tili=1700")));
        ulos.insert(QStringLiteral("kaikki"), db_.kysy(QStringLiteral("/erat?tili=1700&kaikki")));
        return ulos;
    };
    const QVariantMap ulos = suoritaMolemmissa(toiminto).toMap();
    if (ulos.isEmpty())
        return; // Postgres ei käytettävissä, tapaus ohitettu

    const QVariantList avoimet = ulos.value(QStringLiteral("avoimet")).toList();
    QCOMPARE(avoimet.count(), 1);
    QCOMPARE(avoimet.first().toMap().value(QStringLiteral("avoin")).toDouble(), 60.0);
    QCOMPARE(avoimet.first().toMap().value(QStringLiteral("selite")).toString(), QStringLiteral("Myyntilasku"));
}

bool DbParityTest::avaaKaannetynOstonKirjanpito()
{
    // Alv-velvollinen kirjanpito, jossa käännetyn verovelvollisuuden ostotili
    // kuten robotx:n 7661 (alvlaji 25 = palveluiden yhteisöhankinnat, 25,5 %)
    QVariantMap alustus = TestDb::initials();
    QVariantMap init = alustus.value(QStringLiteral("init")).toMap();
    QVariantMap asetukset = init.value(QStringLiteral("asetukset")).toMap();
    asetukset.insert(QStringLiteral("AlvVelvollinen"), QStringLiteral("ON"));
    init.insert(QStringLiteral("asetukset"), asetukset);
    QVariantList tilit = init.value(QStringLiteral("tilit")).toList();
    tilit.append(QVariantMap { { QStringLiteral("numero"), 1763 }, { QStringLiteral("tyyppi"), QStringLiteral("AL") },
        { QStringLiteral("nimi"), QVariantMap { { QStringLiteral("fi"), QStringLiteral("Alv-saatava") } } } });
    tilit.append(QVariantMap { { QStringLiteral("numero"), 2939 }, { QStringLiteral("tyyppi"), QStringLiteral("BL") },
        { QStringLiteral("nimi"), QVariantMap { { QStringLiteral("fi"), QStringLiteral("Alv-velka") } } } });
    tilit.append(QVariantMap { { QStringLiteral("numero"), 7661 }, { QStringLiteral("tyyppi"), QStringLiteral("D") },
        { QStringLiteral("alvlaji"), AlvKoodi::YHTEISOHANKINNAT_PALVELUT },
        { QStringLiteral("alvprosentti"), 25.5 },
        { QStringLiteral("nimi"), QVariantMap { { QStringLiteral("fi"), QStringLiteral("Ohjelmistot EU") } } } });
    init.insert(QStringLiteral("tilit"), tilit);
    alustus.insert(QStringLiteral("init"), init);
    return db_.avaaSqlite(alustus) && kp()->onkoAlvVelvollinen(QDate(2019, 3, 1));
}

void DbParityTest::route_veroTositeViiteJaJsonKulkevatMolemmissa()
{
    // Vero-sanomat tallennetaan muistiotositteina: sanoman tunniste on Tosite.viite ja tiedot
    // json-sarakkeen "vero"-avaimen alla (ei skeeman muutoksia). Viitteellä haku, json-rakenne
    // sekä liitteen tallennus ja päivitys ilman kaksoiskappaleita pitää toimia samoin SQLitellä
    // ja Postgresillä.
    const auto toiminto = [this]() -> QVariant {
        const QString viite = QStringLiteral("FVR20190630");
        const QByteArray pyynto = "{\"BusinessId\":\"1234567-1\"}";

        QVariantMap vero {
            { QStringLiteral("suunta"), QStringLiteral("lahetetty") },
            { QStringLiteral("tyyppi"), QStringLiteral("alv") },
            { QStringLiteral("tila"), QStringLiteral("kasittelyssa") },
            { QStringLiteral("lahetykset"), QVariantList { QVariantMap { { QStringLiteral("aika"), QStringLiteral("2019-07-01T10:00:00") }, { QStringLiteral("http"), 200 } } } },
        };

        QVariantMap tosite;
        tosite.insert(QStringLiteral("pvm"), QDate(2019, 7, 1));
        tosite.insert(QStringLiteral("tyyppi"), TositeTyyppi::MUISTIO);
        tosite.insert(QStringLiteral("tila"), Tosite::KIRJANPIDOSSA);
        tosite.insert(QStringLiteral("otsikko"), QStringLiteral("Alv-ilmoitus Verohallintoon"));
        tosite.insert(QStringLiteral("viite"), viite);
        tosite.insert(QStringLiteral("vero"), vero);
        const int id = db_.kysy(QStringLiteral("/tositteet"), KpKysely::POST, tosite)
                           .toMap()
                           .value(QStringLiteral("id"))
                           .toInt();
        if (!QTest::qVerify(id > 0, "id > 0", "", __FILE__, __LINE__))
            return {};

        db_.lahetaTiedosto(QStringLiteral("/liitteet/%1").arg(id), pyynto,
            { { QStringLiteral("Filename"), QStringLiteral("FileVATReturn.json") },
                { QStringLiteral("Content-type"), QStringLiteral("text/plain") } });

        // Haku viitteellä löytää tositteen, tuntematon viite ei löydä mitään
        const QVariantList loydetyt = db_.kysy(QStringLiteral("/tositteet?viite=") + viite).toList();
        if (!QTest::qVerify(loydetyt.count() == 1, "loydetyt.count() == 1", "", __FILE__, __LINE__))
            return {};
        const QVariantList tuntematon = db_.kysy(QStringLiteral("/tositteet?viite=FVR20190731")).toList();
        if (!QTest::qVerify(tuntematon.isEmpty(), "tuntematon.isEmpty()", "", __FILE__, __LINE__))
            return {};

        // Vero-tiedot palautuvat sellaisenaan tositteen mukana, samoin liite
        const QVariantMap luettu = db_.kysy(QStringLiteral("/tositteet/%1").arg(id)).toMap();
        if (!QTest::qVerify(luettu.value(QStringLiteral("liitteet")).toList().count() == 1, "liite tallentui", "", __FILE__, __LINE__))
            return {};
        if (!QTest::qVerify(luettu.value(QStringLiteral("vero")).toMap() == vero, "vero roundtrip", "", __FILE__, __LINE__))
            return {};

        // Päivitys (uusi lähetys / käsitelty-tila) korvaa json:n eikä tee uutta tositetta
        QVariantMap paivitetty = tosite;
        QVariantMap uusiVero = vero;
        uusiVero.insert(QStringLiteral("tila"), QStringLiteral("kasitelty"));
        paivitetty.insert(QStringLiteral("vero"), uusiVero);
        db_.kysy(QStringLiteral("/tositteet/%1").arg(id), KpKysely::PUT, paivitetty);

        const QVariantList paivityksenJalkeen = db_.kysy(QStringLiteral("/tositteet?viite=") + viite).toList();
        if (!QTest::qVerify(paivityksenJalkeen.count() == 1, "paivityksenJalkeen.count() == 1", "", __FILE__, __LINE__))
            return {};
        const QVariantMap uusiLuettu = db_.kysy(QStringLiteral("/tositteet/%1").arg(id)).toMap();
        if (!QTest::qVerify(uusiLuettu.value(QStringLiteral("vero")).toMap().value(QStringLiteral("tila")).toString()
                    == QStringLiteral("kasitelty"),
                "tila paivittyi", "", __FILE__, __LINE__))
            return {};

        // Tositteen loki (aikaleimat, järjestys samalla sekunnilla) vaihtelee ajosta toiseen,
        // joten vertailuun otetaan vain Vero-sanoman kannalta olennaiset kentät
        QVariantMap map;
        map.insert(QStringLiteral("haku"), loydetyt);
        map.insert(QStringLiteral("viite"), uusiLuettu.value(QStringLiteral("viite")));
        map.insert(QStringLiteral("tila"), uusiLuettu.value(QStringLiteral("tila")));
        map.insert(QStringLiteral("tyyppi"), uusiLuettu.value(QStringLiteral("tyyppi")));
        map.insert(QStringLiteral("vero"), uusiLuettu.value(QStringLiteral("vero")));
        QStringList liitteet;
        for (const QVariant& liite : uusiLuettu.value(QStringLiteral("liitteet")).toList())
            liitteet << liite.toMap().value(QStringLiteral("nimi")).toString();
        map.insert(QStringLiteral("liitteet"), liitteet);
        return map;
    };
    suoritaMolemmissa(toiminto);
}

void DbParityTest::route_veroLahetysvarausEstaaRinnakkaisen()
{
    // Saman kauden alv-lähetys varataan Asetus-rivin pääavaimella. Toinen varaus
    // epäonnistuu niin kauan kuin ensimmäinen on tuore, vanhentuneen saa ottaa,
    // ja vapautus onnistuu vain varauksen tunnuksella. Käyttäytyminen on sama
    // molemmilla tietokannoilla, vaikka iän laskeva SQL on eri.
    const auto toiminto = [this]() -> QVariant {
        const QString viite = QStringLiteral("FVR20190630");
        const auto varaa = [this, viite](const QString& tunnus, bool korvaa) {
            return db_.kysy(QStringLiteral("/asetukset/verovaraus"), KpKysely::POST,
                          QVariantMap { { QStringLiteral("viite"), viite },
                              { QStringLiteral("tunnus"), tunnus },
                              { QStringLiteral("korvaa"), korvaa } })
                .toMap();
        };

        const QVariantMap eka = varaa(QStringLiteral("aaa"), false);
        const QVariantMap toka = varaa(QStringLiteral("bbb"), true);
        const QVariantMap uudistus = varaa(QStringLiteral("aaa"), true);
        const int ika = toka.value(QStringLiteral("ika")).toInt();
        const bool tuore = ika >= 0 && ika < 120;

        // GET ei palauta tunnusta; ?tunnus= kertoo vain onko pyytäjä omistaja.
        // Yleinen asetusten GET ei vuodä VeroLahetys-rivejä.
        const QVariantMap haku = db_.kysy(QStringLiteral("/asetukset/verovaraus/%1?tunnus=aaa").arg(viite)).toMap();
        const QVariantMap asetukset = db_.kysy(QStringLiteral("/asetukset")).toMap();

        QSqlQuery vanhenna(db_.sql());
        const bool postgres = db_.sql().driverName().contains(QLatin1String("PSQL"), Qt::CaseInsensitive);
        const bool vanheni = postgres
            ? vanhenna.exec(QStringLiteral("UPDATE Asetus SET muokattu = CURRENT_TIMESTAMP - INTERVAL '1 hour' "
                                           "WHERE avain='VeroLahetys/FVR20190630'"))
            : vanhenna.exec(QStringLiteral("UPDATE Asetus SET muokattu = datetime('now', '-1 hour') "
                                           "WHERE avain='VeroLahetys/FVR20190630'"));
        if (!QTest::qVerify(vanheni, "vanheni", "", __FILE__, __LINE__))
            return {};

        // Atominen vanhenemisraja: omistaja uudistaa vanhennetun rivin ennen varastamista
        // (TOCTOU: erillinen ikäluku olisi nähnyt rivin vanhana, UPDATE näkee tuoreen).
        if (!QTest::qVerify(varaa(QStringLiteral("aaa"), true).value(QStringLiteral("varattu")).toBool(),
                "uudistaVanhennettu", "", __FILE__, __LINE__))
            return {};
        const QVariantMap estetty = varaa(QStringLiteral("bbb"), true);

        const bool vanheni2 = postgres
            ? vanhenna.exec(QStringLiteral("UPDATE Asetus SET muokattu = CURRENT_TIMESTAMP - INTERVAL '1 hour' "
                                           "WHERE avain='VeroLahetys/FVR20190630'"))
            : vanhenna.exec(QStringLiteral("UPDATE Asetus SET muokattu = datetime('now', '-1 hour') "
                                           "WHERE avain='VeroLahetys/FVR20190630'"));
        if (!QTest::qVerify(vanheni2, "vanheni2", "", __FILE__, __LINE__))
            return {};

        const QVariantMap vanha = varaa(QStringLiteral("ccc"), true);
        const QVariantMap vaara = db_.kysy(QStringLiteral("/asetukset/verovaraus/%1/aaa").arg(viite), KpKysely::DELETE).toMap();
        const QVariantMap oikea = db_.kysy(QStringLiteral("/asetukset/verovaraus/%1/ccc").arg(viite), KpKysely::DELETE).toMap();
        const QVariantMap jalkeen = varaa(QStringLiteral("ddd"), false);

        QVariantMap tulos;
        tulos.insert(QStringLiteral("eka"), eka.value(QStringLiteral("varattu")).toBool());
        tulos.insert(QStringLiteral("toka"), toka.value(QStringLiteral("varattu")).toBool());
        tulos.insert(QStringLiteral("uudistus"), uudistus.value(QStringLiteral("varattu")).toBool());
        tulos.insert(QStringLiteral("tuore"), tuore);
        tulos.insert(QStringLiteral("hakuOma"), haku.value(QStringLiteral("oma")).toBool());
        tulos.insert(QStringLiteral("hakuTunnus"), haku.contains(QStringLiteral("tunnus")));
        tulos.insert(QStringLiteral("asetuksissa"), asetukset.contains(QStringLiteral("VeroLahetys/FVR20190630")));
        tulos.insert(QStringLiteral("estetty"), estetty.value(QStringLiteral("varattu")).toBool());
        tulos.insert(QStringLiteral("vanha"), vanha.value(QStringLiteral("varattu")).toBool());
        tulos.insert(QStringLiteral("vaara"), vaara.value(QStringLiteral("vapautettu")).toBool());
        tulos.insert(QStringLiteral("oikea"), oikea.value(QStringLiteral("vapautettu")).toBool());
        tulos.insert(QStringLiteral("jalkeen"), jalkeen.value(QStringLiteral("varattu")).toBool());
        return tulos;
    };
    const QVariantMap tulos = suoritaMolemmissa(toiminto).toMap();
    if (tulos.isEmpty())
        return; // suoritaMolemmissa QSKIP:n jälkeen (ei Postgresia)
    QVERIFY(tulos.value(QStringLiteral("eka")).toBool());
    QVERIFY(!tulos.value(QStringLiteral("toka")).toBool());
    QVERIFY(tulos.value(QStringLiteral("uudistus")).toBool());
    QVERIFY(tulos.value(QStringLiteral("tuore")).toBool());
    QVERIFY(tulos.value(QStringLiteral("hakuOma")).toBool());
    QVERIFY(!tulos.value(QStringLiteral("hakuTunnus")).toBool());
    QVERIFY(!tulos.value(QStringLiteral("asetuksissa")).toBool());
    QVERIFY(!tulos.value(QStringLiteral("estetty")).toBool());
    QVERIFY(tulos.value(QStringLiteral("vanha")).toBool());
    QVERIFY(!tulos.value(QStringLiteral("vaara")).toBool());
    QVERIFY(tulos.value(QStringLiteral("oikea")).toBool());
    QVERIFY(tulos.value(QStringLiteral("jalkeen")).toBool());
}

void DbParityTest::tositeViennit_kaannettyOstoKirjaaVeronJaVahennyksenTilinValinnassa()
{
    // Kirjausruudukossa: pankkirivi, sitten uusi rivi (tabulointi), jolle syötetään
    // käännetyn alv:n tili. Vero- ja vähennysrivien pitää syntyä heti tilin valinnasta,
    // ei vasta "Muokkaa vientiä" -dialogin OK:sta (aiemmin paivitaAalv() luki vielä
    // tallentamattoman rivin, jolla oli edellisen tilin alv-koodi).
    QVERIFY(avaaKaannetynOstonKirjanpito());
    {
        Tosite tosite;
        tosite.setData(Tosite::PVM, QDate(2019, 3, 1));
        TositeViennit* viennit = tosite.viennit();

        viennit->lisaaVienti(0);
        viennit->setData(viennit->index(0, TositeViennit::TILI), 1910);
        viennit->setData(viennit->index(0, TositeViennit::KREDIT), 24.72);

        viennit->lisaaVienti(viennit->rowCount());
        viennit->setData(viennit->index(1, TositeViennit::TILI), 7661);

        QCOMPARE(viennit->rowCount(), 4);
        const TositeVienti vero = viennit->vienti(2);
        QCOMPARE(vero.tyyppi(), int(TositeVienti::ALVKIRJAUS));
        QCOMPARE(vero.tili(), 2939);
        QCOMPARE(vero.alvKoodi(), AlvKoodi::YHTEISOHANKINNAT_PALVELUT + AlvKoodi::ALVKIRJAUS);
        QCOMPARE(qRound64(vero.kredit() * 100), 630LL);
        const TositeVienti vahennys = viennit->vienti(3);
        QCOMPARE(vahennys.tyyppi(), int(TositeVienti::ALVKIRJAUS));
        QCOMPARE(vahennys.tili(), 1763);
        QCOMPARE(vahennys.alvKoodi(), AlvKoodi::YHTEISOHANKINNAT_PALVELUT + AlvKoodi::ALVVAHENNYS);
        QCOMPARE(qRound64(vahennys.debet() * 100), 630LL);
        QVERIFY(viennit->debetKreditTasmaa());

        // Rivi ilman AALV-tietoa (esim. csv-tuonnista) saa sen, kun tiliksi valitaan
        // käännetyn alv:n tili ruudukossa
        TositeVienti tuotu;
        tuotu.setPvm(QDate(2019, 3, 1));
        tuotu.setTili(4000);
        tuotu.setDebet(10.0);
        viennit->lisaa(tuotu);
        const int rivi = viennit->rowCount() - 1;
        QVERIFY(viennit->vienti(rivi).data(TositeVienti::AALV).toString().isEmpty());
        viennit->setData(viennit->index(rivi, TositeViennit::TILI), 7661);
        QCOMPARE(viennit->vienti(rivi).data(TositeVienti::AALV).toString(), QStringLiteral("+-"));
        QCOMPARE(viennit->rowCount(), rivi + 3);
        QCOMPARE(viennit->vienti(rivi + 1).tili(), 2939);
        QCOMPARE(viennit->vienti(rivi + 2).tili(), 1763);
    }
    db_.sulje();
}

void DbParityTest::tositeViennit_kaannetynOstonPoistettuVeroEiPalaa()
{
    // Jos käyttäjä on poistanut molemmat ruksit "Muokkaa vientiä" -dialogissa (AALV_EI),
    // tilin valinta ei saa palauttaa vero- ja vähennysrivejä.
    QVERIFY(avaaKaannetynOstonKirjanpito());
    {
        Tosite tosite;
        tosite.setData(Tosite::PVM, QDate(2019, 3, 1));
        TositeViennit* viennit = tosite.viennit();

        TositeVienti rivi;
        rivi.setPvm(QDate(2019, 3, 1));
        rivi.setTili(4000);
        rivi.setDebet(24.72);
        rivi.set(TositeVienti::AALV, TositeViennit::AALV_EI);
        viennit->lisaa(rivi);

        viennit->setData(viennit->index(0, TositeViennit::TILI), 7661);
        QCOMPARE(viennit->rowCount(), 1);
        QCOMPARE(viennit->vienti(0).alvKoodi(), int(AlvKoodi::YHTEISOHANKINNAT_PALVELUT));
        QCOMPARE(viennit->vienti(0).data(TositeVienti::AALV).toString(), TositeViennit::AALV_EI);

        // Ruksien palautus (dialogi tallentaa "+-") tuo rivit takaisin
        TositeVienti muokattu = viennit->vienti(0);
        muokattu.set(TositeVienti::AALV, QStringLiteral("+-"));
        viennit->asetaVienti(0, muokattu);
        QCOMPARE(viennit->rowCount(), 3);
    }
    db_.sulje();
}

void DbParityTest::perusvalinnat_eiMuokattuHetiAvattaessa_data()
{
    QTest::addColumn<QString>("alvVelvollinen");
    QTest::addColumn<QString>("alvAlkaa");
    QTest::addColumn<QString>("alvLoppuu");
    QTest::newRow("ei alv-velvollinen") << QString() << QString() << QString();
    QTest::newRow("alv-velvollinen, ei paattymista") << QStringLiteral("ON") << QStringLiteral("2019-01-01") << QString();
    QTest::newRow("alv-velvollisuus paattynyt") << QStringLiteral("ON") << QStringLiteral("2019-01-01") << QStringLiteral("2019-06-30");
}

void DbParityTest::perusvalinnat_eiMuokattuHetiAvattaessa()
{
    // Asetukset > Perusvalinnat näytti Tallenna-napin aktiivisena heti avattaessa,
    // jolloin sivulta poistuminen kysyi "Asetuksia on muutettu...". Syy:
    // TallentavaMaaritysWidget::onkoMuokattu() piti tyhjää KpDateEdit-kenttää
    // muokattuna juuri silloin, kun asetusta ei ole (esim. AlvLoppuu).
    QFETCH(QString, alvVelvollinen);
    QFETCH(QString, alvAlkaa);
    QFETCH(QString, alvLoppuu);

    QVariantMap alustus = TestDb::initials();
    QVariantMap init = alustus.value(QStringLiteral("init")).toMap();
    QVariantMap asetukset = init.value(QStringLiteral("asetukset")).toMap();
    if (!alvVelvollinen.isEmpty())
        asetukset.insert(QStringLiteral("AlvVelvollinen"), alvVelvollinen);
    if (!alvAlkaa.isEmpty())
        asetukset.insert(QStringLiteral("AlvAlkaa"), alvAlkaa);
    if (!alvLoppuu.isEmpty())
        asetukset.insert(QStringLiteral("AlvLoppuu"), alvLoppuu);
    init.insert(QStringLiteral("asetukset"), asetukset);
    alustus.insert(QStringLiteral("init"), init);
    QVERIFY(db_.avaaSqlite(alustus));
    {
        Perusvalinnat sivu;
        QVERIFY(sivu.nollaa());
        QVERIFY2(!sivu.onkoMuokattu(), "Perusvalinnat on muokattu heti avattaessa");

        // Todellinen muutos tunnistetaan edelleen
        KpDateEdit* loppuu = sivu.findChild<KpDateEdit*>(QStringLiteral("alvPaattyyEdit"));
        QVERIFY(loppuu);
        loppuu->setDate(QDate(2030, 12, 31));
        QVERIFY(sivu.onkoMuokattu());
    }
    db_.sulje();
}

void DbParityTest::sqliteTuoja_kopioiKaikkiTaulut()
{
    if (!db_.postgresKaytossa())
        QSKIP("PostgreSQL is not available (start docker compose or set KITSAS_PG_* )");

    // 1. Rakennetaan pieni mutta edustava lähde-SQLite-tiedosto: kumppani,
    // merkkaus-tyyppinen kohdennus, kaksirivinen tosite jolla toisella
    // viennillä on merkkaus, tavallinen tositteeseen liittyvä liite sekä
    // tilinpäätöstekstin kaltainen "tosite=0" -liite (ks. TilinpaatosEditori).
    QVERIFY(db_.avaaSqlite());

    QVariantMap asiakas { { QStringLiteral("nimi"), QStringLiteral("Tuonti Oy") } };
    const int kumppaniId = db_.kysy(QStringLiteral("/kumppanit"), KpKysely::POST, asiakas)
                               .toMap()
                               .value(QStringLiteral("id"))
                               .toInt();
    QVERIFY(kumppaniId > 0);

    QVariantMap merkkausMap { { QStringLiteral("tyyppi"), Kohdennus::MERKKAUS },
        { QStringLiteral("nimi"), QStringLiteral("Auto") } };
    const int merkkausId = db_.kysy(QStringLiteral("/kohdennukset"), KpKysely::POST, merkkausMap)
                               .toMap()
                               .value(QStringLiteral("id"))
                               .toInt();
    QVERIFY(merkkausId > 0);

    QVariantList viennit;
    viennit.append(QVariantMap {
        { QStringLiteral("pvm"), QDate(2019, 3, 1) },
        { QStringLiteral("tili"), 1910 },
        { QStringLiteral("debet"), 100.0 },
    });
    viennit.append(QVariantMap {
        { QStringLiteral("pvm"), QDate(2019, 3, 1) },
        { QStringLiteral("tili"), 3000 },
        { QStringLiteral("kredit"), 100.0 },
        { QStringLiteral("kumppani"), kumppaniId },
        { QStringLiteral("merkkaukset"), QVariantList { merkkausId } },
    });
    QVariantMap tosite;
    tosite.insert(QStringLiteral("pvm"), QDate(2019, 3, 1));
    tosite.insert(QStringLiteral("tyyppi"), TositeTyyppi::TULO);
    tosite.insert(QStringLiteral("tila"), Tosite::KIRJANPIDOSSA);
    tosite.insert(QStringLiteral("otsikko"), QStringLiteral("Tuontitesti"));
    tosite.insert(QStringLiteral("kumppani"), kumppaniId);
    tosite.insert(QStringLiteral("viennit"), viennit);
    const int tositeId = db_.kysy(QStringLiteral("/tositteet"), KpKysely::POST, tosite)
                             .toMap()
                             .value(QStringLiteral("id"))
                             .toInt();
    QVERIFY(tositeId > 0);

    const QByteArray liiteData("%PDF-1.4 tuontitesti sisalto");
    QMap<QString, QString> meta;
    meta.insert(QStringLiteral("Filename"), QStringLiteral("kuitti.pdf"));
    meta.insert(QStringLiteral("Content-type"), QStringLiteral("application/pdf"));
    db_.lahetaTiedosto(QStringLiteral("/liitteet/%1").arg(tositeId), liiteData, meta);

    // Toinen kumppani ja sitä käyttävä tosite/vienti, joiden kumppani poistetaan
    // suoraan SQL:llä ennen tuontia - simuloi tuotannossa havaittua tilannetta,
    // jossa SQLite on päästänyt kumppanin poiston läpi vaikka siihen viitattiin
    // vielä tositteelta/vienniltä (SQLite ei valvo FK-rajoitteita oletuksena).
    QVariantMap poistettavaAsiakas { { QStringLiteral("nimi"), QStringLiteral("Poistettava Oy") } };
    const int poistettavaKumppaniId = db_.kysy(QStringLiteral("/kumppanit"), KpKysely::POST, poistettavaAsiakas)
                                          .toMap()
                                          .value(QStringLiteral("id"))
                                          .toInt();
    QVERIFY(poistettavaKumppaniId > kumppaniId);

    QVariantList roikkuvatViennit;
    roikkuvatViennit.append(QVariantMap {
        { QStringLiteral("pvm"), QDate(2019, 4, 1) },
        { QStringLiteral("tili"), 1910 },
        { QStringLiteral("debet"), 50.0 },
    });
    roikkuvatViennit.append(QVariantMap {
        { QStringLiteral("pvm"), QDate(2019, 4, 1) },
        { QStringLiteral("tili"), 3000 },
        { QStringLiteral("kredit"), 50.0 },
        { QStringLiteral("kumppani"), poistettavaKumppaniId },
    });
    QVariantMap roikkuvaTosite;
    roikkuvaTosite.insert(QStringLiteral("pvm"), QDate(2019, 4, 1));
    roikkuvaTosite.insert(QStringLiteral("tyyppi"), TositeTyyppi::TULO);
    roikkuvaTosite.insert(QStringLiteral("tila"), Tosite::KIRJANPIDOSSA);
    roikkuvaTosite.insert(QStringLiteral("otsikko"), QStringLiteral("Roikkuva kumppani"));
    roikkuvaTosite.insert(QStringLiteral("kumppani"), poistettavaKumppaniId);
    roikkuvaTosite.insert(QStringLiteral("viennit"), roikkuvatViennit);
    const int roikkuvaTositeId = db_.kysy(QStringLiteral("/tositteet"), KpKysely::POST, roikkuvaTosite)
                                     .toMap()
                                     .value(QStringLiteral("id"))
                                     .toInt();
    QVERIFY(roikkuvaTositeId > 0);

    const QString sqlitePolku = db_.sqlitePolku();
    db_.sulje();

    // Testiavustin TestDb::lahetaTiedosto tukee vain POSTia, ei PUT-reittiä jota
    // TilinpaatosEditori oikeasti käyttää tilinpäätöstekstin liitteelle, joten
    // tosite=0 + roolinimi-tapaus lisätään suoraan SQL:llä. Samalla simuloidaan
    // vanha, jo korjattu bugi: sha tallennettu QByteArray-sidonnalla eli SQLiten
    // BLOB-tallennusluokkana TEXT-sarakkeen sijaan (ks. LiitteetRoute::hash():n ja
    // SqliteTuoja::kopioiTaulu:n kommentit), jotta suojaava normalisointi testataan.
    const QByteArray tpTekstiData("Tilinpaatosteksti");
    {
        QSqlDatabase korjaus = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("TUONTITESTI_KORJAUS"));
        korjaus.setDatabaseName(sqlitePolku);
        QVERIFY(korjaus.open());
        QSqlQuery q(korjaus);

        q.prepare(QStringLiteral("UPDATE Liite SET sha=? WHERE roolinimi IS NULL"));
        q.addBindValue(QByteArray("deadbeef0123456789"));
        QVERIFY(q.exec());

        q.prepare(QStringLiteral("INSERT INTO Liite(tosite,nimi,data,tyyppi,sha,roolinimi) VALUES (0,?,?,?,?,?)"));
        q.addBindValue(QStringLiteral("tpteksti.txt"));
        q.addBindValue(tpTekstiData);
        q.addBindValue(QStringLiteral("text/plain"));
        q.addBindValue(QStringLiteral("aaaa1111"));
        q.addBindValue(QStringLiteral("TPTEKSTI_2019-12-31"));
        QVERIFY(q.exec());

        q.prepare(QStringLiteral("DELETE FROM Kumppani WHERE id=?"));
        q.addBindValue(poistettavaKumppaniId);
        QVERIFY(q.exec());

        // Simuloi tuotannossa havaittu tili=0-tilanne: luonnostilaisen viennin
        // "tiliä ei ole vielä valittu" -merkintä (ks. Tosite::TILIPUUTTUU), jota
        // SQLite ei ole koskaan estänyt tallentumasta.
        q.prepare(QStringLiteral("UPDATE Vienti SET tili=0 WHERE tosite=? AND tili=1910"));
        q.addBindValue(roikkuvaTositeId);
        QVERIFY(q.exec());

        // Simuloi tuotannossa havaittu, vuosien takainen tiliotteen tuonnin
        // koodausbugi: Vienti.arkistotunnus tallentui BLOB-muodossa upotettuine
        // NUL-tavuineen (sama QByteArray-sidonta-vika kuin sha-kentässä yllä).
        // Postgresin text-pohjaiset tyypit eivät voi koskaan sisältää tavua 0x00.
        const QByteArray viallinenArkistotunnus = QByteArrayLiteral("REF") + QByteArray(3, '\0') + QByteArrayLiteral("TAIL");
        q.prepare(QStringLiteral("UPDATE Vienti SET arkistotunnus=? WHERE tosite=? AND tili=3000"));
        q.addBindValue(viallinenArkistotunnus);
        q.addBindValue(roikkuvaTositeId);
        QVERIFY(q.exec());

        // Sama vika näkyy myös Tositeloki.data-lokissa, mutta oikein JSON-koodattuna:
        // kunnollinen JSON-kirjoittaja on paennut upotetun NUL-merkin syntaktisesti
        // pätevällä Unicode-pakotuksella. QJsonDocument::fromJson hyväksyy tämän
        // (JSON-spesifikaatio sallii sen), mutta Postgresin jsonb-jäsennin ei silti
        // pysty muodostamaan siitä text-arvoa (ks. SqliteTuoja::siivoaJsonb).
        const QString takakeno = QStringLiteral("\\");
        const QString unicodeNolla = takakeno + QStringLiteral("u0000");
        const QString vikaData = QStringLiteral("{\"arkistotunnus\":\"REF") + unicodeNolla
            + unicodeNolla + unicodeNolla + QStringLiteral("TAIL\"}");
        q.prepare(QStringLiteral("INSERT INTO Tositeloki(tosite,aika,data,tila) VALUES (?,?,?,?)"));
        q.addBindValue(roikkuvaTositeId);
        q.addBindValue(QStringLiteral("2019-04-01 12:00:00"));
        q.addBindValue(vikaData);
        q.addBindValue(Tosite::KIRJANPIDOSSA);
        QVERIFY(q.exec());

        korjaus.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("TUONTITESTI_KORJAUS"));

    // 2. Kohdetietokanta: tyhjä, vain kaaviolla alustettu Postgres-kanta - vastaa
    // sitä mitä PostgresModel::tuoSqlitesta valmistelee ennen SqliteTuoja:n kutsumista.
    const PostgresYhteys palvelin = TestDb::postgresYhteys();
    const QString tuontiKanta = palvelin.database + QStringLiteral("_tuonti");
    const PostgresYhteys tuontiYhteys = palvelin.asiakasYhteys(tuontiKanta);

    auto poistaKohdeKanta = [&]() {
        QSqlDatabase hallinta = QSqlDatabase::addDatabase(QStringLiteral("QPSQL"), QStringLiteral("TUONTITESTI_HALLINTA"));
        hallinta.setHostName(palvelin.host);
        hallinta.setPort(palvelin.port);
        hallinta.setDatabaseName(QStringLiteral("postgres"));
        hallinta.setUserName(palvelin.username);
        hallinta.setPassword(palvelin.password);
        if (hallinta.open()) {
            QSqlQuery q(hallinta);
            q.exec(QStringLiteral("DROP DATABASE IF EXISTS %1 WITH (FORCE)").arg(tuontiKanta));
            hallinta.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("TUONTITESTI_HALLINTA"));
    };

    poistaKohdeKanta();
    {
        QSqlDatabase hallinta = QSqlDatabase::addDatabase(QStringLiteral("QPSQL"), QStringLiteral("TUONTITESTI_LUONTI"));
        hallinta.setHostName(palvelin.host);
        hallinta.setPort(palvelin.port);
        hallinta.setDatabaseName(QStringLiteral("postgres"));
        hallinta.setUserName(palvelin.username);
        hallinta.setPassword(palvelin.password);
        QVERIFY(hallinta.open());
        QSqlQuery q(hallinta);
        QVERIFY(q.exec(QStringLiteral("CREATE DATABASE %1 ENCODING 'UTF8'").arg(tuontiKanta)));
        hallinta.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("TUONTITESTI_LUONTI"));

    QSqlDatabase kohde = QSqlDatabase::addDatabase(QStringLiteral("QPSQL"), QStringLiteral("TUONTITESTI_KOHDE"));
    kohde.setHostName(tuontiYhteys.host);
    kohde.setPort(tuontiYhteys.port);
    kohde.setDatabaseName(tuontiYhteys.database);
    kohde.setUserName(tuontiYhteys.username);
    kohde.setPassword(tuontiYhteys.password);
    QVERIFY(kohde.open());
    QVERIFY(SqlAlustaja::suoritaSqlResurssi(kohde, TestDb::postgresLuoSqlPolku()));

    // 3. Itse tuonti.
    const bool tuontiOk = SqliteTuoja::tuo(kohde, sqlitePolku, false);

    if (!tuontiOk) {
        kohde.close();
        QSqlDatabase::removeDatabase(QStringLiteral("TUONTITESTI_KOHDE"));
        poistaKohdeKanta();
        QFAIL("SqliteTuoja::tuo epäonnistui");
    }

    // 4. Tarkistukset.
    QSqlQuery q(kohde);

    q.exec(QStringLiteral("SELECT COUNT(*) FROM Tosite"));
    q.next();
    QCOMPARE(q.value(0).toInt(), 2);

    q.exec(QStringLiteral("SELECT COUNT(*) FROM Vienti"));
    q.next();
    QCOMPARE(q.value(0).toInt(), 4);

    q.exec(QStringLiteral("SELECT COUNT(*) FROM Merkkaus"));
    q.next();
    QCOMPARE(q.value(0).toInt(), 1);

    q.exec(QStringLiteral("SELECT COUNT(*) FROM Liite"));
    q.next();
    QCOMPARE(q.value(0).toInt(), 2);

    // sha-normalisointi: QByteArray-sidonnalla kirjoitettu arvo on tullut takaisin
    // puhtaana tekstinä, ei bytea-heksana.
    QVERIFY(q.exec(QStringLiteral("SELECT sha FROM Liite WHERE roolinimi IS NULL")));
    QVERIFY(q.next());
    QCOMPARE(q.value(0).toString(), QStringLiteral("deadbeef0123456789"));

    // Liitteen sisältö säilyy sellaisenaan (bytea, ei muunneta).
    QVERIFY(q.exec(QStringLiteral("SELECT data FROM Liite WHERE roolinimi IS NULL")));
    QVERIFY(q.next());
    QCOMPARE(q.value(0).toByteArray(), liiteData);

    // Vanha tosite=0 -merkintä on tulkittu NULL:ksi, koska Postgres valvoo FK:ta.
    QVERIFY(q.exec(QStringLiteral("SELECT tosite FROM Liite WHERE roolinimi='TPTEKSTI_2019-12-31'")));
    QVERIFY(q.next());
    QVERIFY(q.value(0).isNull());

    // Poistettuun kumppaniin viittaava tosite/vienti: tuonti ei kaadu FK-rikkeeseen,
    // vaan roikkuva kumppani-viittaus on tulkittu NULL:ksi.
    QVERIFY(q.exec(QStringLiteral("SELECT kumppani FROM Tosite WHERE otsikko='Roikkuva kumppani'")));
    QVERIFY(q.next());
    QVERIFY(q.value(0).isNull());

    QVERIFY(q.exec(QStringLiteral(
        "SELECT kumppani FROM Vienti WHERE tosite=(SELECT id FROM Tosite WHERE otsikko='Roikkuva kumppani') AND tili=3000")));
    QVERIFY(q.next());
    QVERIFY(q.value(0).isNull());

    // Luonnostilaisen viennin tili=0 ("tiliä ei vielä valittu"): tuonti ei kaadu
    // vienti_tili_fkey-rikkeeseen, vaan puuttuva tili on tulkittu NULL:ksi.
    QVERIFY(q.exec(QStringLiteral(
        "SELECT tili FROM Vienti WHERE tosite=(SELECT id FROM Tosite WHERE otsikko='Roikkuva kumppani') AND debetsnt>0")));
    QVERIFY(q.next());
    QVERIFY(q.value(0).isNull());

    // Vienti.arkistotunnus: BLOB-muodossa tallentuneet upotetut NUL-tavut on siivottu
    // pois, muu sisältö säilyy - rivi ei kaadu vaikka Postgres ei voisi tallentaa
    // alkuperäistä arvoa sellaisenaan.
    QVERIFY(q.exec(QStringLiteral(
        "SELECT arkistotunnus FROM Vienti WHERE tosite=(SELECT id FROM Tosite WHERE otsikko='Roikkuva kumppani') AND tili=3000")));
    QVERIFY(q.next());
    QCOMPARE(q.value(0).toString(), QStringLiteral("REFTAIL"));

    // Tositeloki.data: syntaktisesti pätevä mutta Postgresille kelpaamaton
    // Unicode-pakotus nollamerkille on siivottu JSON-rakenteen sisältä, eikä koko riviä ole
    // hylätty NULL:ksi niin kuin aidosti virheelliselle JSONille tehdään.
    QVERIFY(q.exec(QStringLiteral(
        "SELECT data->>'arkistotunnus' FROM Tositeloki WHERE tosite=%1 AND jsonb_exists(data, 'arkistotunnus')")
                       .arg(roikkuvaTositeId)));
    QVERIFY(q.next());
    QCOMPARE(q.value(0).toString(), QStringLiteral("REFTAIL"));

    // Tunnistesarjat on synkronoitu tuodun aineiston yli - seuraava luonti ei törmää.
    QVERIFY(q.exec(QStringLiteral("INSERT INTO Kumppani(nimi) VALUES ('Seuraava') RETURNING id")));
    QVERIFY(q.next());
    QVERIFY(q.value(0).toInt() > kumppaniId);

    kohde.close();
    QSqlDatabase::removeDatabase(QStringLiteral("TUONTITESTI_KOHDE"));
    poistaKohdeKanta();
}

void DbParityTest::sqliteTuoja_hylkaaVaarinVersioidunTiedoston()
{
    // Väärää skeemaversiota olevan tiedoston pitää hylätä ennen kuin Postgresia
    // edes kosketaan - kelvoton/oletusarvoinen QSqlDatabase riittää kohteeksi.
    QVERIFY(db_.avaaSqlite());
    const QString sqlitePolku = db_.sqlitePolku();
    db_.sulje();

    {
        QSqlDatabase korjaus = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("TUONTITESTI_VANHA"));
        korjaus.setDatabaseName(sqlitePolku);
        QVERIFY(korjaus.open());
        QSqlQuery q(korjaus);
        QVERIFY(q.exec(QStringLiteral("UPDATE Asetus SET arvo='1' WHERE avain='KpVersio'")));
        korjaus.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("TUONTITESTI_VANHA"));

    QVERIFY2(!SqliteTuoja::tuo(QSqlDatabase(), sqlitePolku, false),
        "Vanhaa skeemaversiota olevan tiedoston pitäisi hylätä tuonti ilman Postgres-yhteyttä");
}

void DbParityTest::postgresLuoTietokanta_paallekkainenNimiAntaaTunnistettavanVirhekoodin()
{
    if (!db_.postgresKaytossa())
        QSKIP("PostgreSQL is not available (start docker compose or set KITSAS_PG_* )");

    // Regressiotesti PostgresModel::luoTietokanta():n "jäänne edellisestä
    // keskeytyneestä tuonnista" -tunnistukselle: jos SqliteTuoja::tuo() kaatuu tai
    // sen oma pudotaTietokanta()-siivous epäonnistuu, samannimisen asiakkaan
    // uudelleenluonti törmää CREATE DATABASE:n "already exists" -virheeseen.
    // luoTietokanta() erottaa tämän tilanteen oikeasta nimikonfliktista lukemalla
    // QSqlError::nativeErrorCode():n - testataan tässä suoraan palvelimelta, ettei
    // Qt:n QPSQL-ajuri ole muuttanut SQLSTATE-koodia, josta koko tunnistus riippuu.
    const PostgresYhteys palvelin = TestDb::postgresYhteys();
    const QString testiKanta = palvelin.database + QStringLiteral("_luotesti");

    auto avaaHallinta = [&]() {
        QSqlDatabase hallinta = QSqlDatabase::addDatabase(QStringLiteral("QPSQL"), QStringLiteral("LUOTESTI_HALLINTA"));
        hallinta.setHostName(palvelin.host);
        hallinta.setPort(palvelin.port);
        hallinta.setDatabaseName(QStringLiteral("postgres"));
        hallinta.setUserName(palvelin.username);
        hallinta.setPassword(palvelin.password);
        hallinta.open();
        return hallinta;
    };
    auto poistaTestiKanta = [&]() {
        QSqlDatabase hallinta = avaaHallinta();
        if (hallinta.isOpen()) {
            QSqlQuery q(hallinta);
            q.exec(QStringLiteral("DROP DATABASE IF EXISTS %1 WITH (FORCE)").arg(testiKanta));
            hallinta.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("LUOTESTI_HALLINTA"));
    };

    poistaTestiKanta();

    // 1. Simuloidaan "haamukanta": skeema on luotu (kuten tuoSqlitesta tekee ennen
    // SqliteTuoja::tuo():n kutsumista), mutta mitään dataa ei ole tuotu - Asetuksessa
    // ei siis ole KpVersio-riviä, aivan kuten kesken kaatuneen tuonnin jäljiltä.
    {
        QSqlDatabase hallinta = avaaHallinta();
        QVERIFY(hallinta.isOpen());
        QSqlQuery q(hallinta);
        QVERIFY(q.exec(QStringLiteral("CREATE DATABASE %1 ENCODING 'UTF8'").arg(testiKanta)));
        hallinta.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("LUOTESTI_HALLINTA"));

    QSqlDatabase haamu = QSqlDatabase::addDatabase(QStringLiteral("QPSQL"), QStringLiteral("LUOTESTI_HAAMU"));
    haamu.setHostName(palvelin.host);
    haamu.setPort(palvelin.port);
    haamu.setDatabaseName(testiKanta);
    haamu.setUserName(palvelin.username);
    haamu.setPassword(palvelin.password);
    QVERIFY(haamu.open());
    QVERIFY(SqlAlustaja::suoritaSqlResurssi(haamu, TestDb::postgresLuoSqlPolku()));

    QSqlQuery tarkistus(haamu);
    QVERIFY(tarkistus.exec(QStringLiteral("SELECT arvo FROM Asetus WHERE avain='KpVersio'")));
    QVERIFY2(!tarkistus.next(),
        "Haamukannassa ei pitäisi olla KpVersio-riviä - juuri tämä puuttuminen "
        "on merkki siitä, ettei tuonti koskaan ehtinyt valmiiksi.");
    haamu.close();
    QSqlDatabase::removeDatabase(QStringLiteral("LUOTESTI_HAAMU"));

    // 2. Sama nimi uudelleen: CREATE DATABASE epäonnistuu, ja virhekoodin pitää olla
    // juuri 42P04 (duplicate_database) - tähän luoTietokanta() nojaa erotellakseen
    // "jäänne" tapauksen muista virheistä.
    {
        QSqlDatabase hallinta = avaaHallinta();
        QVERIFY(hallinta.isOpen());
        QSqlQuery q(hallinta);
        QVERIFY(!q.exec(QStringLiteral("CREATE DATABASE %1 ENCODING 'UTF8'").arg(testiKanta)));
        QCOMPARE(q.lastError().nativeErrorCode(), QStringLiteral("42P04"));
        hallinta.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("LUOTESTI_HALLINTA"));

    // 3. Siivous onnistuu ja nimi vapautuu uudelleen käyttöön, kuten luoTietokanta()
    // tekee käyttäjän hyväksynnän jälkeen.
    poistaTestiKanta();
    {
        QSqlDatabase hallinta = avaaHallinta();
        QVERIFY(hallinta.isOpen());
        QSqlQuery q(hallinta);
        QVERIFY(q.exec(QStringLiteral("CREATE DATABASE %1 ENCODING 'UTF8'").arg(testiKanta)));
        hallinta.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("LUOTESTI_HALLINTA"));

    poistaTestiKanta();
}

void DbParityTest::postgresTietokantaOlemassa_tunnistaaOlemassaOlevanKannan()
{
    if (!db_.postgresKaytossa())
        QSKIP("PostgreSQL is not available (start docker compose or set KITSAS_PG_* )");

    // Regressiotesti PostgresModel::tietokantaOlemassa():lle - "uusi asiakas" -velho
    // kutsuu tätä ennen velhon käynnistämistä, jotta olemassa olevaa (Kitsas- tai
    // muuta) tietokantaa ei koskaan yritetä luoda uudelleen eikä sen jäänteenpoisto-
    // varmistus (luoTietokanta():n 42P04-haara) pääse edes käyntiin oikean kannan
    // kohdalla. Testataan tässä suoraan PostgresModelin julkista rajapintaa.
    const PostgresYhteys palvelin = TestDb::postgresYhteys();
    const QString testiKanta = palvelin.database + QStringLiteral("_olemassatesti");

    auto avaaHallinta = [&]() {
        QSqlDatabase hallinta = QSqlDatabase::addDatabase(QStringLiteral("QPSQL"), QStringLiteral("OLEMASSATESTI_HALLINTA"));
        hallinta.setHostName(palvelin.host);
        hallinta.setPort(palvelin.port);
        hallinta.setDatabaseName(QStringLiteral("postgres"));
        hallinta.setUserName(palvelin.username);
        hallinta.setPassword(palvelin.password);
        hallinta.open();
        return hallinta;
    };
    auto poistaTestiKanta = [&]() {
        QSqlDatabase hallinta = avaaHallinta();
        if (hallinta.isOpen()) {
            QSqlQuery q(hallinta);
            q.exec(QStringLiteral("DROP DATABASE IF EXISTS %1 WITH (FORCE)").arg(testiKanta));
            hallinta.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("OLEMASSATESTI_HALLINTA"));
    };

    poistaTestiKanta();

    PostgresModel malli;
    QVERIFY2(!malli.tietokantaOlemassa(palvelin, testiKanta, false),
        "Tietokantaa ei pitäisi vielä olla olemassa");

    {
        QSqlDatabase hallinta = avaaHallinta();
        QVERIFY(hallinta.isOpen());
        QSqlQuery q(hallinta);
        QVERIFY(q.exec(QStringLiteral("CREATE DATABASE %1 ENCODING 'UTF8'").arg(testiKanta)));
        hallinta.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("OLEMASSATESTI_HALLINTA"));

    QVERIFY2(malli.tietokantaOlemassa(palvelin, testiKanta, false),
        "Juuri luotu tietokanta pitäisi löytyä - myös ilman Kitsaan kaaviota");

    poistaTestiKanta();
}

void DbParityTest::postgresLuoTietokanta_olemassaOlevaaKitsasKantaaEiPoisteta()
{
    if (!db_.postgresKaytossa())
        QSKIP("PostgreSQL is not available (start docker compose or set KITSAS_PG_* )");

    // Varmistetaan, ettei luoTietokanta() koskaan poista tai koske olemassa olevaan
    // valmiiseen Kitsas-asiakaskantaan, vaikka CREATE DATABASE törmäisi 42P04:ään -
    // eli että probaaTietokanta()-tuloksen OnKitsasTietokanta-haara todella vain
    // ilmoittaa virheen eikä koskaan tarjoa poistoa (poistoa tarjotaan vain
    // yksiselitteiselle EiKitsasTietokanta-tulokselle).
    const PostgresYhteys palvelin = TestDb::postgresYhteys();
    const QString testiKanta = palvelin.database + QStringLiteral("_kitsastesti");

    auto avaaHallinta = [&]() {
        QSqlDatabase hallinta = QSqlDatabase::addDatabase(QStringLiteral("QPSQL"), QStringLiteral("KITSASTESTI_HALLINTA"));
        hallinta.setHostName(palvelin.host);
        hallinta.setPort(palvelin.port);
        hallinta.setDatabaseName(QStringLiteral("postgres"));
        hallinta.setUserName(palvelin.username);
        hallinta.setPassword(palvelin.password);
        hallinta.open();
        return hallinta;
    };
    auto poistaTestiKanta = [&]() {
        QSqlDatabase hallinta = avaaHallinta();
        if (hallinta.isOpen()) {
            QSqlQuery q(hallinta);
            q.exec(QStringLiteral("DROP DATABASE IF EXISTS %1 WITH (FORCE)").arg(testiKanta));
            hallinta.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("KITSASTESTI_HALLINTA"));
    };

    poistaTestiKanta();

    {
        QSqlDatabase hallinta = avaaHallinta();
        QVERIFY(hallinta.isOpen());
        QSqlQuery q(hallinta);
        QVERIFY(q.exec(QStringLiteral("CREATE DATABASE %1 ENCODING 'UTF8'").arg(testiKanta)));
        hallinta.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("KITSASTESTI_HALLINTA"));

    // Rakennetaan "valmis" Kitsas-asiakaskanta: kaavio plus KpVersio-rivi, aivan kuten
    // uusiKirjanpito()/uusivelho tekee oikean asiakkaan luonnissa - toisin kuin
    // edellisen testin "haamukanta", tämä EI saa koskaan tulla poistetuksi.
    QSqlDatabase kanta = QSqlDatabase::addDatabase(QStringLiteral("QPSQL"), QStringLiteral("KITSASTESTI_KANTA"));
    kanta.setHostName(palvelin.host);
    kanta.setPort(palvelin.port);
    kanta.setDatabaseName(testiKanta);
    kanta.setUserName(palvelin.username);
    kanta.setPassword(palvelin.password);
    QVERIFY(kanta.open());
    QVERIFY(SqlAlustaja::suoritaSqlResurssi(kanta, TestDb::postgresLuoSqlPolku()));
    {
        QSqlQuery q(kanta);
        QVERIFY(q.exec(QStringLiteral("INSERT INTO Asetus (avain, arvo) VALUES ('KpVersio', '1')")));
    }
    kanta.close();
    QSqlDatabase::removeDatabase(QStringLiteral("KITSASTESTI_KANTA"));

    PostgresModel malli;
    QVERIFY2(!malli.luoTietokanta(palvelin, testiKanta, false),
        "Olemassa olevan Kitsas-kannan uudelleenluonti pitäisi hylätä");

    // Kanta ja sen KpVersio-rivi pitää löytyä muuttumattomana - luoTietokanta() ei
    // saa pudottaa sitä ilmoitaVirheesta=false -tilassakaan.
    QVERIFY2(malli.tietokantaOlemassa(palvelin, testiKanta, false),
        "Olemassa olevaa Kitsas-kantaa ei saa poistaa nimikonfliktin yhteydessä");

    QSqlDatabase tarkistus = QSqlDatabase::addDatabase(QStringLiteral("QPSQL"), QStringLiteral("KITSASTESTI_TARKISTUS"));
    tarkistus.setHostName(palvelin.host);
    tarkistus.setPort(palvelin.port);
    tarkistus.setDatabaseName(testiKanta);
    tarkistus.setUserName(palvelin.username);
    tarkistus.setPassword(palvelin.password);
    QVERIFY(tarkistus.open());
    {
        QSqlQuery q(tarkistus);
        QVERIFY(q.exec(QStringLiteral("SELECT arvo FROM Asetus WHERE avain='KpVersio'")));
        QVERIFY2(q.next(), "KpVersio-rivin pitäisi olla yhä tallella");
        QCOMPARE(q.value(0).toString(), QStringLiteral("1"));
    }
    tarkistus.close();
    QSqlDatabase::removeDatabase(QStringLiteral("KITSASTESTI_TARKISTUS"));

    poistaTestiKanta();
}

void DbParityTest::postgresTuoSqlitesta_siivoaaEpaonnistuneenTuonninJaljet()
{
    if (!db_.postgresKaytossa())
        QSKIP("PostgreSQL is not available (start docker compose or set KITSAS_PG_* )");

    // Regressiotesti: PostgresModel::tuoSqlitesta() pudottaa epäonnistuneen tuonnin
    // luoman tyhjän kaavion aina pudotaTietokanta()-kutsulla, jolle annetaan asiakkaan
    // OMA yhteys (jonka .database on jo asetettu kohdekannaksi), ei palvelintason
    // yhteyttä. pudotaTietokanta() ei kuitenkaan saa yhdistää suoraan pudotettavaan
    // kantaan, koska Postgres kieltäytyy DROP DATABASE:sta yhteydeltä joka on itse
    // kiinni siinä kannassa ("cannot drop the currently open database") - minkä vuoksi
    // siivous jäi tuotannossa täysin hiljaisesti suorittamatta juuri tässä polussa
    // (ks. postgresmodel.cpp:n pudotaTietokanta() ja MIGRATION_NOTES.md).
    const PostgresYhteys palvelin = TestDb::postgresYhteys();
    const QString testiKanta = palvelin.database + QStringLiteral("_tuoepaonn");
    const PostgresYhteys asiakasYhteys = palvelin.asiakasYhteys(testiKanta);

    auto avaaHallinta = [&]() {
        QSqlDatabase hallinta = QSqlDatabase::addDatabase(QStringLiteral("QPSQL"), QStringLiteral("TUOEPAONN_HALLINTA"));
        hallinta.setHostName(palvelin.host);
        hallinta.setPort(palvelin.port);
        hallinta.setDatabaseName(QStringLiteral("postgres"));
        hallinta.setUserName(palvelin.username);
        hallinta.setPassword(palvelin.password);
        hallinta.open();
        return hallinta;
    };
    auto poistaTestiKanta = [&]() {
        QSqlDatabase hallinta = avaaHallinta();
        if (hallinta.isOpen()) {
            QSqlQuery q(hallinta);
            q.exec(QStringLiteral("DROP DATABASE IF EXISTS %1 WITH (FORCE)").arg(testiKanta));
            hallinta.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("TUOEPAONN_HALLINTA"));
    };
    auto onkoOlemassa = [&]() {
        QSqlDatabase hallinta = avaaHallinta();
        bool loytyi = false;
        if (hallinta.isOpen()) {
            QSqlQuery q(hallinta);
            q.prepare(QStringLiteral("SELECT 1 FROM pg_database WHERE datname = ?"));
            q.addBindValue(testiKanta);
            q.exec();
            loytyi = q.next();
            hallinta.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("TUOEPAONN_HALLINTA"));
        return loytyi;
    };

    poistaTestiKanta();

    // Lähdetiedosto, jonka skeemaversio ei täsmää - SqliteTuoja::tuo() hylkää sen
    // heti, mutta vasta SEN JÄLKEEN kun tuoSqlitesta() on jo luonut tyhjän kaavion
    // kohteeseen (aivan kuten mikä tahansa muukin SqliteTuoja::tuo():n virhe tekisi).
    QVERIFY(db_.avaaSqlite());
    const QString sqlitePolku = db_.sqlitePolku();
    db_.sulje();
    {
        QSqlDatabase korjaus = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("TUOEPAONN_VANHA"));
        korjaus.setDatabaseName(sqlitePolku);
        QVERIFY(korjaus.open());
        QSqlQuery q(korjaus);
        QVERIFY(q.exec(QStringLiteral("UPDATE Asetus SET arvo='1' WHERE avain='KpVersio'")));
        korjaus.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("TUOEPAONN_VANHA"));

    PostgresModel malli;
    QVERIFY2(!malli.tuoSqlitesta(asiakasYhteys, sqlitePolku, false),
        "Väärän skeemaversion tiedoston tuonnin pitäisi epäonnistua");

    QVERIFY2(!onkoOlemassa(),
        "tuoSqlitesta():n pitäisi pudottaa epäonnistuneen tuonnin luoma tyhjä kanta - "
        "jos tämä jää olemassa, pudotaTietokanta() yhdisti virheellisesti suoraan "
        "pudotettavaan kantaan palvelimen hallintakannan sijaan.");

    poistaTestiKanta();
}

QTEST_APPLESS_MAIN(DbParityTest)
#include "clang_moc_diag_push.h"
#include "tst_dbparity.moc"
#include "clang_moc_diag_pop.h"
