/*
   Copyright (C) 2026 Alexei Danilov

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
*/

#include <QtTest>
#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QHeaderView>
#include <QScrollBar>
#include <QSettings>
#include <QTabBar>
#include <QTableView>
#include <QTabWidget>
#include <QTemporaryDir>

#include "db/kirjanpito.h"
#include "kieli/kielet.h"
#include "kirjaus/kirjaussivu.h"
#include "kirjaus/kirjauswg.h"
#include "kirjaus/viennitview.h"
#include "model/tositeviennit.h"
#include "selaus/selausmodel.h"
#include "selaus/selauswg.h"
#include "selaus/tositeselausmodel.h"
#include "sqlite/sqlitemodel.h"

/**
 * @brief Taulukoiden sovittaminen ikkunan leveyteen (issue #58)
 */
class LeveysTesti : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void selaus_mahtuuIkkunaan_data();
    void selaus_mahtuuIkkunaan();
    void selaus_suhteetSailyvat();
    void selaus_sarakkeitaVoiMuuttaaKasin();
    void viennit_mahtuuIkkunaan();
    void viennit_suhteetSailyvat();
    void viennit_nayttamatonTauluEiTallennu();

private:
    static int yhteensa(const QTableView* taulu);

    QTemporaryDir kansio_;
};

void LeveysTesti::initTestCase()
{
    static int argc = 1;
    static char arg0[] = "leveystesti";
    static char* argv[] = { arg0, nullptr };

    QVERIFY(kansio_.isValid());
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, kansio_.path());

    auto* app = new QApplication(argc, argv);
    app->setOrganizationName(QStringLiteral("Kiswas leveystesti"));
    app->setApplicationName(QStringLiteral("leveystesti"));
    Kielet::alustaKielet(QStringLiteral(":/tr/tulkki.json"));
    kp()->asetaInstanssi(new Kirjanpito());
}

void LeveysTesti::init()
{
    kp()->settings()->clear();
    const QString tiedosto = kansio_.filePath(QStringLiteral("leveys.kitsas"));
    QVERIFY(QFile::copy(QStringLiteral(":/testidata/oy.kitsas"), tiedosto));
    QVERIFY(QFile::setPermissions(tiedosto, QFileDevice::WriteUser | QFileDevice::ReadUser));
    QVERIFY(kp()->avaaTietokanta(tiedosto));
}

void LeveysTesti::cleanup()
{
    kp()->sqlite()->sulje();
    QVERIFY(QFile::remove(kansio_.filePath(QStringLiteral("leveys.kitsas"))));
}

int LeveysTesti::yhteensa(const QTableView* taulu)
{
    int summa = 0;
    for (int i = 0; i < taulu->horizontalHeader()->count(); i++)
        summa += taulu->horizontalHeader()->sectionSize(i);
    return summa;
}

void LeveysTesti::selaus_mahtuuIkkunaan_data()
{
    QTest::addColumn<int>("valilehti");
    QTest::addColumn<int>("leveys");
    for (int leveys : { 700, 1000, 1600 }) {
        QTest::addRow("tositteet %d", leveys) << int(SelausWg::TOSITTEET) << leveys;
        QTest::addRow("luonnokset %d", leveys) << int(SelausWg::LUONNOKSET) << leveys;
        QTest::addRow("viennit %d", leveys) << int(SelausWg::VIENNIT) << leveys;
        QTest::addRow("huomio %d", leveys) << int(SelausWg::HUOMIO) << leveys;
        QTest::addRow("poistetut %d", leveys) << int(SelausWg::POISTETUT) << leveys;
        QTest::addRow("saapuneet %d", leveys) << int(SelausWg::SAAPUNEET) << leveys;
    }
}

void LeveysTesti::selaus_mahtuuIkkunaan()
{
    QFETCH(int, valilehti);
    QFETCH(int, leveys);

    SelausWg sivu;
    auto* taulu = sivu.findChild<QTableView*>(QStringLiteral("selausView"));
    auto* tabit = sivu.findChild<QTabBar*>(QStringLiteral("valintaTab"));
    QVERIFY(taulu && tabit);
    // Sivun yläpalkki estää kaventamisen, mutta taulukko on mitattava kapeanakin
    sivu.findChild<QLayout*>(QStringLiteral("verticalLayout"))->setSizeConstraint(QLayout::SetNoConstraint);
    sivu.setMinimumSize(1, 1);
    sivu.resize(leveys, 500);
    sivu.alusta();
    sivu.show();
    tabit->setCurrentIndex(valilehti);
    sivu.siirrySivulle();
    QTest::qWait(50);

    QCOMPARE(yhteensa(taulu), taulu->viewport()->width());
    QCOMPARE(taulu->horizontalScrollBar()->maximum(), 0);
}

void LeveysTesti::selaus_suhteetSailyvat()
{
    QByteArray tila;
    {
        SelausWg sivu;
        auto* taulu = sivu.findChild<QTableView*>(QStringLiteral("selausView"));
        sivu.resize(1800, 500);
        sivu.alusta();
        sivu.show();
        sivu.siirrySivulle();
        QTest::qWait(50);
        taulu->setColumnWidth(TositeSelausModel::TUNNISTE, 200);
        taulu->setColumnWidth(TositeSelausModel::PVM, 100);
        taulu->setColumnWidth(TositeSelausModel::TOSITETYYPPI, 300);
        taulu->setColumnWidth(TositeSelausModel::SUMMA, 200);
        taulu->setColumnWidth(TositeSelausModel::ASIAKASTOIMITTAJA, 400);
        taulu->horizontalHeader()->moveSection(0, 1);
    }

    SelausWg sivu;
    auto* taulu = sivu.findChild<QTableView*>(QStringLiteral("selausView"));
    sivu.findChild<QLayout*>(QStringLiteral("verticalLayout"))->setSizeConstraint(QLayout::SetNoConstraint);
    sivu.setMinimumSize(1, 1);
    sivu.resize(900, 500);
    sivu.alusta();
    sivu.show();
    sivu.siirrySivulle();
    QTest::qWait(50);

    QCOMPARE(yhteensa(taulu), taulu->viewport()->width());
    // Leveys puolittui, joten sarakkeetkin
    QVERIFY(qAbs(taulu->columnWidth(TositeSelausModel::TUNNISTE) - 100) <= 3);
    QVERIFY(qAbs(taulu->columnWidth(TositeSelausModel::PVM) - 50) <= 3);
    QVERIFY(qAbs(taulu->columnWidth(TositeSelausModel::TOSITETYYPPI) - 150) <= 3);
    QVERIFY(qAbs(taulu->columnWidth(TositeSelausModel::ASIAKASTOIMITTAJA) - 200) <= 3);
    // Käsin muutettu järjestys säilyy
    QCOMPARE(taulu->horizontalHeader()->logicalIndex(0), int(TositeSelausModel::PVM));
}

void LeveysTesti::selaus_sarakkeitaVoiMuuttaaKasin()
{
    SelausWg sivu;
    auto* taulu = sivu.findChild<QTableView*>(QStringLiteral("selausView"));
    sivu.resize(1400, 500);
    sivu.alusta();
    sivu.show();
    sivu.siirrySivulle();
    QTest::qWait(50);

    QCOMPARE(taulu->horizontalHeader()->sectionResizeMode(TositeSelausModel::PVM), QHeaderView::Interactive);
    QVERIFY(taulu->horizontalHeader()->sectionsMovable());
    taulu->setColumnWidth(TositeSelausModel::PVM, 333);
    QTest::qWait(50);
    QCOMPARE(taulu->columnWidth(TositeSelausModel::PVM), 333);
}

void LeveysTesti::viennit_mahtuuIkkunaan()
{
    // Offscreen-leikepöydällä ei muuten ole sisältöä, jota liitenäkymä tutkii
    qApp->clipboard()->setText(QStringLiteral("leveystesti"));
    KirjausSivu sivu(nullptr);
    auto* taulu = sivu.findChild<ViennitView*>();
    auto* tabit = sivu.findChild<QTabWidget*>(QStringLiteral("tabWidget"));
    QVERIFY(taulu && tabit);
    sivu.resize(850, 700);
    sivu.show();
    sivu.siirrySivulle();
    QTest::qWait(50);
    tabit->setCurrentWidget(taulu->parentWidget());
    QTest::qWait(50);
    QVERIFY(taulu->isVisible());

    QCOMPARE(yhteensa(taulu), taulu->viewport()->width());
    QCOMPARE(taulu->horizontalScrollBar()->maximum(), 0);
}

void LeveysTesti::viennit_suhteetSailyvat()
{
    TositeViennit malli;
    {
        ViennitView taulu;
        taulu.setModel(&malli);
        taulu.resize(1800, 300);
        taulu.show();
        QTest::qWait(50);
        for (int i = 0; i < TositeViennit::SELITE; i++)
            taulu.setColumnWidth(i, i == TositeViennit::TILI ? 400 : 160);
    }

    ViennitView taulu;
    taulu.setModel(&malli);
    taulu.resize(900, 300);
    taulu.show();
    QTest::qWait(50);
    QCOMPARE(yhteensa(&taulu), taulu.viewport()->width());
    QVERIFY(qAbs(taulu.columnWidth(TositeViennit::TILI) - 200) <= 5);
    QVERIFY(qAbs(taulu.columnWidth(TositeViennit::PVM) - 80) <= 5);

    // Piilossa kavennettu ikkuna sovitetaan, kun taulukko taas näytetään
    taulu.hide();
    taulu.resize(600, 300);
    taulu.show();
    QTest::qWait(50);
    QCOMPARE(yhteensa(&taulu), taulu.viewport()->width());
}

void LeveysTesti::viennit_nayttamatonTauluEiTallennu()
{
    TositeViennit malli;
    {
        ViennitView taulu;
        taulu.setModel(&malli);
        QTest::qWait(50);
    }
    QVERIFY(!kp()->settings()->contains(QStringLiteral("ViennitRuudukko")));
}

QTEST_APPLESS_MAIN(LeveysTesti)

#include "clang_moc_diag_push.h"
#include "tst_leveystesti.moc"
#include "clang_moc_diag_pop.h"
