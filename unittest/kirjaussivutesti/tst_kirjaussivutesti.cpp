/*
   Copyright (C) 2026 Alexei Danilov

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
*/

#include <QtTest>
#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QFile>
#include <QMimeData>
#include <QSettings>
#include <QSplitter>
#include <QTemporaryDir>

#include "db/kirjanpito.h"
#include "kieli/kielet.h"
#include "kirjaus/kirjaussivu.h"
#include "kirjaus/kirjauswg.h"
#include "liite/naytaliitewidget.h"
#include "lisaikkuna.h"
#include "sqlite/sqlitemodel.h"

/**
 * @brief Liitteen esikatselun taittaminen ja paikka kirjaussivulla (issue #57)
 */
class KirjausSivuTesti : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void osanVoiTaittaaPiiloon_data();
    void osanVoiTaittaaPiiloon();
    void esikatselunVoiSiirtaaOikealle();
    void asentojenJakajatMuistetaanErikseen();
    void vanhaAsetusToimii();
    void lisaikkunaKayttaaSamaaAsettelua();

private:
    static QSplitter* jakaja(const QWidget& sivu);
    static QAction* oikealle(const QWidget& sivu);
    static void raahaa(QSplitter* jakaja, int paikkaan);
    static void nayta(KirjausSivu& sivu);

    QTemporaryDir kansio_;
};

void KirjausSivuTesti::initTestCase()
{
    static int argc = 1;
    static char arg0[] = "kirjaussivutesti";
    static char* argv[] = { arg0, nullptr };

    QVERIFY(kansio_.isValid());
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, kansio_.path());

    auto* app = new QApplication(argc, argv);
    app->setOrganizationName(QStringLiteral("Kiswas kirjaussivutesti"));
    app->setApplicationName(QStringLiteral("kirjaussivutesti"));
    Kielet::alustaKielet(QStringLiteral(":/tr/tulkki.json"));
    kp()->asetaInstanssi(new Kirjanpito());
}

void KirjausSivuTesti::init()
{
    // Offscreen-alustan tyhjä leikepöytä palauttaa nullptr:n, jota liitesivu ei odota
    if (!QApplication::clipboard()->mimeData())
        QApplication::clipboard()->setText(QStringLiteral("testi"));

    kp()->settings()->clear();
    const QString tiedosto = kansio_.filePath(QStringLiteral("sivu.kitsas"));
    QVERIFY(QFile::copy(QStringLiteral(":/testidata/oy.kitsas"), tiedosto));
    QVERIFY(QFile::setPermissions(tiedosto, QFileDevice::WriteUser | QFileDevice::ReadUser));
    QVERIFY(kp()->avaaTietokanta(tiedosto));
}

void KirjausSivuTesti::cleanup()
{
    kp()->sqlite()->sulje();
    QVERIFY(QFile::remove(kansio_.filePath(QStringLiteral("sivu.kitsas"))));
}

QSplitter* KirjausSivuTesti::jakaja(const QWidget& sivu)
{
    return qobject_cast<QSplitter*>(sivu.findChild<NaytaLiiteWidget*>()->parentWidget());
}

QAction* KirjausSivuTesti::oikealle(const QWidget& sivu)
{
    return sivu.findChild<QAction*>(QStringLiteral("esikatseluOikealla"));
}

void KirjausSivuTesti::nayta(KirjausSivu& sivu)
{
    sivu.resize(1600, 1000);
    sivu.show();
    QTest::qWait(50);
}

/** Raahaa jakajan hiirellä annettuun kohtaan */
void KirjausSivuTesti::raahaa(QSplitter* jakaja, int paikkaan)
{
    QWidget* kahva = jakaja->handle(1);
    const QPoint alku = kahva->rect().center();
    const bool vaaka = jakaja->orientation() == Qt::Horizontal;
    const QPoint kohde = kahva->mapFrom(jakaja, vaaka ? QPoint(paikkaan, 10) : QPoint(10, paikkaan));
    QTest::mousePress(kahva, Qt::LeftButton, {}, alku);
    QMouseEvent siirto(QEvent::MouseMove, kohde, kahva->mapToGlobal(kohde), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(kahva, &siirto);
    QTest::mouseRelease(kahva, Qt::LeftButton, {}, kahva->mapFromGlobal(siirto.globalPosition().toPoint()));
}

void KirjausSivuTesti::osanVoiTaittaaPiiloon_data()
{
    QTest::addColumn<bool>("oikealla");
    QTest::addColumn<int>("osa");
    QTest::newRow("ylhaalla, esikatselu") << false << 0;
    QTest::newRow("ylhaalla, tosite") << false << 1;
    QTest::newRow("oikealla, tosite") << true << 0;
    QTest::newRow("oikealla, esikatselu") << true << 1;
}

void KirjausSivuTesti::osanVoiTaittaaPiiloon()
{
    QFETCH(bool, oikealla);
    QFETCH(int, osa);
    {
        KirjausSivu sivu(nullptr);
        nayta(sivu);
        if (oikealla) {
            QVERIFY(oikealle(sivu));
            oikealle(sivu)->trigger();
        }
        QSplitter* splitter = jakaja(sivu);
        QVERIFY(splitter->sizes().at(osa) > 0);
        raahaa(splitter, osa == 0 ? 0 : (oikealla ? splitter->width() : splitter->height()));
        QCOMPARE(splitter->sizes().at(osa), 0);
        QVERIFY(splitter->sizes().at(1 - osa) > 0);
        QVERIFY(splitter->handle(1)->isVisible());
    }

    // Taitto muistetaan, ja osan saa raahattua takaisin
    KirjausSivu sivu(nullptr);
    nayta(sivu);
    QSplitter* splitter = jakaja(sivu);
    QCOMPARE(splitter->sizes().at(osa), 0);
    raahaa(splitter, (oikealla ? splitter->width() : splitter->height()) / 2);
    QVERIFY(splitter->sizes().at(0) > 0);
    QVERIFY(splitter->sizes().at(1) > 0);
}

void KirjausSivuTesti::esikatselunVoiSiirtaaOikealle()
{
    {
        KirjausSivu sivu(nullptr);
        nayta(sivu);
        QSplitter* splitter = jakaja(sivu);
        QCOMPARE(splitter->orientation(), Qt::Vertical);
        QVERIFY(oikealle(sivu));
        QVERIFY(!oikealle(sivu)->isChecked());

        oikealle(sivu)->trigger();
        QCOMPARE(splitter->orientation(), Qt::Horizontal);
        QCOMPARE(splitter->indexOf(sivu.kirjausWg()), 0);
        QCOMPARE(splitter->indexOf(sivu.findChild<NaytaLiiteWidget*>()), 1);
        QVERIFY(splitter->sizes().at(0) > 0);
        QVERIFY(splitter->sizes().at(1) > 0);
        // Esikatselu ei levennä sivua oman sisältönsä verran, jotta ikkuna mahtuu näytölle
        const int tositteenLeveys = sivu.kirjausWg()->minimumSizeHint().width();
        QVERIFY(sivu.minimumSizeHint().width() <= tositteenLeveys + 250);
    }
    {
        KirjausSivu sivu(nullptr);
        nayta(sivu);
        QCOMPARE(jakaja(sivu)->orientation(), Qt::Horizontal);
        QCOMPARE(jakaja(sivu)->indexOf(sivu.kirjausWg()), 0);
        QVERIFY(oikealle(sivu)->isChecked());

        oikealle(sivu)->trigger();
        QCOMPARE(jakaja(sivu)->orientation(), Qt::Vertical);
        QCOMPARE(jakaja(sivu)->indexOf(sivu.kirjausWg()), 1);
    }
    KirjausSivu sivu(nullptr);
    QCOMPARE(jakaja(sivu)->orientation(), Qt::Vertical);
}

void KirjausSivuTesti::asentojenJakajatMuistetaanErikseen()
{
    KirjausSivu sivu(nullptr);
    nayta(sivu);
    QSplitter* splitter = jakaja(sivu);
    QVERIFY(oikealle(sivu));

    raahaa(splitter, 400);
    const QList<int> ylhaalla = splitter->sizes();
    oikealle(sivu)->trigger();
    raahaa(splitter, splitter->width());
    QCOMPARE(splitter->sizes().at(1), 0);

    oikealle(sivu)->trigger();
    QCOMPARE(splitter->sizes(), ylhaalla);
    oikealle(sivu)->trigger();
    QCOMPARE(splitter->sizes().at(1), 0);
}

void KirjausSivuTesti::vanhaAsetusToimii()
{
    // Ennen esikatselun siirtämistä tallennettu asetus
    QSplitter vanha(Qt::Vertical);
    vanha.addWidget(new QWidget);
    vanha.addWidget(new QWidget);
    vanha.resize(1600, 1000);
    vanha.setSizes({ 300, 700 });
    kp()->settings()->setValue(QStringLiteral("KirjausSplitter"), vanha.saveState());

    KirjausSivu sivu(nullptr);
    nayta(sivu);
    QCOMPARE(jakaja(sivu)->orientation(), Qt::Vertical);
    QVERIFY(jakaja(sivu)->sizes().at(0) < jakaja(sivu)->sizes().at(1));
}

void KirjausSivuTesti::lisaikkunaKayttaaSamaaAsettelua()
{
    {
        KirjausSivu sivu(nullptr);
        nayta(sivu);
        QVERIFY(oikealle(sivu));
        oikealle(sivu)->trigger();
    }
    auto* ikkuna = new LisaIkkuna;
    KirjausSivu* sivu = ikkuna->kirjaa();
    QTest::qWait(50);
    QCOMPARE(jakaja(*sivu)->orientation(), Qt::Horizontal);
    delete ikkuna;
}

QTEST_APPLESS_MAIN(KirjausSivuTesti)

#include "clang_moc_diag_push.h"
#include "tst_kirjaussivutesti.moc"
#include "clang_moc_diag_pop.h"
