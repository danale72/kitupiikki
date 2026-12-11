/*
   Copyright (C) 2026 Kitsas contributors

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
*/
#include <QtTest>

#include "model/euro.h"
#include "raportti/eranselvittaja/eranselvityseramodel.h"
#include "tools/eranvalintamodel.h"

// Injects /erat/selvittely-shaped rows without Kirjanpito / network.
class TestattavaEraModel : public EranSelvitysEraModel {
public:
    void lataa(const QVariantList& erat)
    {
        QVariant data = erat;
        eratSaapuu(&data);
    }
};

class EranSelvitysEraModelTest : public QObject {
    Q_OBJECT

private slots:
    void displayJaEditRoolitPalauttavatSarakkeet();
    void pvmMuotoEriRoolille();
    void erittelemattomatKunIdNolla();
    void kayttajaroolitJaOtsikot();
    void vaaraRooliTaiIndeksi();
};

static QVariantMap eraRivi(int id, const QDate& pvm, const QString& nimi,
    const QString& selite, const QString& saldo, const QString& kausi)
{
    return QVariantMap {
        { QStringLiteral("id"), id },
        { QStringLiteral("pvm"), pvm },
        { QStringLiteral("nimi"), nimi },
        { QStringLiteral("selite"), selite },
        { QStringLiteral("saldo"), saldo },
        { QStringLiteral("kausi"), kausi },
        { QStringLiteral("tunniste"), 7 },
        { QStringLiteral("sarja"), QStringLiteral("A") },
        { QStringLiteral("eraok"), true },
        { QStringLiteral("kumppaniid"), 3 },
    };
}

void EranSelvitysEraModelTest::displayJaEditRoolitPalauttavatSarakkeet()
{
    // Guard against role == DisplayRole | EditRole regressions: both roles
    // must enter the column switch (EditRole is used by delegates / editors).
    TestattavaEraModel model;
    model.lataa({ eraRivi(42, QDate(2019, 3, 15), QStringLiteral("Firma Oy"),
        QStringLiteral("Lasku 1"), QStringLiteral("12.50"), QStringLiteral("1.00")) });

    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(model.columnCount(), 5);

    const QModelIndex kumppani = model.index(0, EranSelvitysEraModel::KUMPPANI);
    const QModelIndex selite = model.index(0, EranSelvitysEraModel::SELITE);
    const QModelIndex saldo = model.index(0, EranSelvitysEraModel::SALDO);
    const QModelIndex kausi = model.index(0, EranSelvitysEraModel::KAUSI);

    QCOMPARE(model.data(kumppani, Qt::DisplayRole).toString(), QStringLiteral("Firma Oy"));
    QCOMPARE(model.data(kumppani, Qt::EditRole).toString(), QStringLiteral("Firma Oy"));
    QCOMPARE(model.data(selite, Qt::DisplayRole).toString(), QStringLiteral("Lasku 1"));
    QCOMPARE(model.data(selite, Qt::EditRole).toString(), QStringLiteral("Lasku 1"));
    QCOMPARE(model.data(saldo, Qt::DisplayRole).toString(), Euro::fromString("12.50").display(true));
    QCOMPARE(model.data(saldo, Qt::EditRole).toString(), Euro::fromString("12.50").display(true));
    QCOMPARE(model.data(kausi, Qt::DisplayRole).toString(), Euro::fromString("1.00").display(true));
    QCOMPARE(model.data(kausi, Qt::EditRole).toString(), Euro::fromString("1.00").display(true));
}

void EranSelvitysEraModelTest::pvmMuotoEriRoolille()
{
    TestattavaEraModel model;
    model.lataa({ eraRivi(42, QDate(2019, 3, 15), QStringLiteral("Firma Oy"),
        QStringLiteral("Lasku 1"), QStringLiteral("12.50"), QStringLiteral("1.00")) });

    const QModelIndex pvm = model.index(0, EranSelvitysEraModel::PVM);
    QCOMPARE(model.data(pvm, Qt::DisplayRole).toString(), QStringLiteral("15.03.2019"));
    QCOMPARE(model.data(pvm, Qt::EditRole).toString(), QStringLiteral("2019-03-15"));
}

void EranSelvitysEraModelTest::erittelemattomatKunIdNolla()
{
    TestattavaEraModel model;
    model.lataa({ eraRivi(0, QDate(), QString(), QStringLiteral("x"),
        QStringLiteral("0.00"), QStringLiteral("0.00")) });

    const QModelIndex selite = model.index(0, EranSelvitysEraModel::SELITE);
    QCOMPARE(model.data(selite, Qt::DisplayRole).toString(),
        EranSelvitysEraModel::tr("Erittelemättömät"));
    QCOMPARE(model.data(selite, Qt::EditRole).toString(),
        EranSelvitysEraModel::tr("Erittelemättömät"));
}

void EranSelvitysEraModelTest::kayttajaroolitJaOtsikot()
{
    TestattavaEraModel model;
    const QDate pvm(2020, 1, 2);
    model.lataa({ eraRivi(99, pvm, QStringLiteral("Asiakas"), QStringLiteral("Selite"),
        QStringLiteral("3.00"), QStringLiteral("0.50")) });

    const QModelIndex idx = model.index(0, EranSelvitysEraModel::SELITE);
    QCOMPARE(model.data(idx, EranSelvitysEraModel::IdRooli).toInt(), 99);
    QCOMPARE(model.data(idx, EranValintaModel::IdRooli).toInt(), 99);
    QCOMPARE(model.data(idx, EranValintaModel::PvmRooli).toDate(), pvm);
    QCOMPARE(model.data(idx, EranValintaModel::TekstiRooli).toString(), QStringLiteral("Selite"));

    const QVariantMap eraMap = model.data(idx, EranSelvitysEraModel::EraMapRooli).toMap();
    QCOMPARE(eraMap.value(QStringLiteral("id")).toInt(), 99);
    QCOMPARE(eraMap.value(QStringLiteral("selite")).toString(), QStringLiteral("Selite"));

    QCOMPARE(model.headerData(EranSelvitysEraModel::PVM, Qt::Horizontal, Qt::DisplayRole).toString(),
        EranSelvitysEraModel::tr("Pvm"));
    QCOMPARE(model.headerData(EranSelvitysEraModel::SALDO, Qt::Horizontal, Qt::DisplayRole).toString(),
        EranSelvitysEraModel::tr("Saldo"));
}

void EranSelvitysEraModelTest::vaaraRooliTaiIndeksi()
{
    TestattavaEraModel model;
    model.lataa({ eraRivi(1, QDate(2021, 6, 1), QStringLiteral("N"), QStringLiteral("S"),
        QStringLiteral("1.00"), QStringLiteral("0.00")) });

    QVERIFY(!model.data(QModelIndex(), Qt::DisplayRole).isValid());
    QVERIFY(!model.data(model.index(0, EranSelvitysEraModel::PVM), Qt::UserRole + 50).isValid());
    QCOMPARE(model.data(model.index(0, EranSelvitysEraModel::SALDO), Qt::TextAlignmentRole).toInt(),
        int(Qt::AlignRight) | int(Qt::AlignVCenter));
}

QTEST_APPLESS_MAIN(EranSelvitysEraModelTest)

#include "clang_moc_diag_push.h"
#include "tst_eranselvityseramodel.moc"
#include "clang_moc_diag_pop.h"
