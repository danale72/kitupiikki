/*
   Copyright (C) 2026 Kitsas contributors

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
*/
#include <QApplication>
#include <QComboBox>
#include <QLineEdit>
#include <QPointer>
#include <QSignalSpy>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QVBoxLayout>
#include <QtTest>

#include "apuri/tiliote/tilioteapuri.h"
#include "apuri/tiliote/tiliotekirjaaja.h"
#include "db/kirjanpito.h"
#include "kieli/kielet.h"
#include "model/tosite.h"
#include "rekisteri/asiakastoimittajadlg.h"
#include "rekisteri/asiakastoimittajavalinta.h"

class AsiakasToimittajaValintaTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();

    void kohdistettuValintaTuhoutuuTurvallisesti_data();
    void kohdistettuValintaTuhoutuuTurvallisesti();
    void avoinKumppaniDialogiTuhoutuuTurvallisesti();
    void avoinTilioteKirjaajaTuhoutuuTurvallisesti();
    void kirjoitettuNimiValittyy();

private:
    QTemporaryDir hakemisto_;
};

void AsiakasToimittajaValintaTest::initTestCase()
{
    QVERIFY(hakemisto_.isValid());
    Kielet::alustaKielet(QStringLiteral(":/tr/tulkki.json"));
    Kirjanpito::asetaInstanssi(new Kirjanpito(hakemisto_.path()));
}

void AsiakasToimittajaValintaTest::kohdistettuValintaTuhoutuuTurvallisesti_data()
{
    QTest::addColumn<bool>("vanhempiTuhotaan");

    QTest::newRow("deleteLater") << false;
    QTest::newRow("vanhempi tuhotaan") << true;
}

// Issue #50: Qt poistaa kohdistuksen vasta kantaluokan purkajassa. Kohdistettu
// kenttä lähettää silloin signaalin, ja jos yhteys on yhä voimassa, slottia
// kutsutaan oliolle, jonka oma purkaja on jo ajettu.
// Debug-käännöksessä Qt keskeyttää silloin ohjelman (assertObjectType).
// Release-käännöksessä (QT_NO_DEBUG) tarkistusta ei ole, joten testi kysyy
// signaalin aikana itse, onko yhteys purettavaan olioon vielä olemassa.
struct Havainto {
    int signaaleja = 0;
    bool yhteysVoimassa = false;
};

template <typename Signaali>
static void tarkkaile(QLineEdit* rivi, Signaali signaali, const QObject* vastaanottaja, Havainto* havainto)
{
    QObject::connect(rivi, signaali, rivi, [rivi, signaali, vastaanottaja, havainto] {
        ++havainto->signaaleja;
        // disconnect palauttaa true vain, jos purettava yhteys löytyi
        if (QObject::disconnect(rivi, signaali, vastaanottaja, nullptr))
            havainto->yhteysVoimassa = true;
    });
}

// Avaa kentän mahdollisen välilehden, kohdistaa kentän ja kirjoittaa siihen
static bool kirjoitaKenttaan(QWidget* ikkuna, QLineEdit* rivi, const QString& teksti)
{
    for (QWidget* w = rivi; w; w = w->parentWidget()) {
        QTabWidget* valilehdet = w->parentWidget() ? qobject_cast<QTabWidget*>(w->parentWidget()->parentWidget()) : nullptr;
        if (valilehdet)
            valilehdet->setCurrentWidget(w);
    }
    ikkuna->show();
    ikkuna->activateWindow();
    if (!QTest::qWaitForWindowActive(ikkuna))
        return false;
    rivi->setFocus();
    if (QApplication::focusWidget() != rivi && QApplication::focusWidget() != rivi->focusProxy())
        return false;
    QTest::keyClicks(rivi, teksti);
    return true;
}

void AsiakasToimittajaValintaTest::kohdistettuValintaTuhoutuuTurvallisesti()
{
    QFETCH(bool, vanhempiTuhotaan);

    QWidget ikkuna;
    QVBoxLayout asettelu(&ikkuna);
    QPointer<QWidget> vanhempi = new QWidget(&ikkuna);
    asettelu.addWidget(vanhempi);

    QVBoxLayout* sisaAsettelu = new QVBoxLayout(vanhempi);
    QPointer<AsiakasToimittajaValinta> valinta = new AsiakasToimittajaValinta(vanhempi);
    sisaAsettelu->addWidget(valinta);

    QComboBox* combo = valinta->findChild<QComboBox*>(QString(), Qt::FindDirectChildrenOnly);
    QVERIFY(combo);
    QVERIFY(kirjoitaKenttaan(&ikkuna, combo->lineEdit(), QStringLiteral("Uusi Asiakas")));
    QCOMPARE(valinta->nimi(), QStringLiteral("Uusi Asiakas"));

    Havainto havainto;
    tarkkaile(combo->lineEdit(), &QLineEdit::editingFinished, valinta, &havainto);

    if (vanhempiTuhotaan)
        delete vanhempi.data();
    else
        valinta->deleteLater();
    QTRY_VERIFY(valinta.isNull());

    // Varmistaa, että testi todella kulki vaarallisen polun kautta
    QCOMPARE(havainto.signaaleja, 1);
    QVERIFY(!havainto.yhteysVoimassa);
}

// Sama vaara ilman focusProxya: ~QDialog() piilottaa yhä näkyvän ikkunan.
// Dialogi avataan show()-kutsulla ja tuhotaan omistajansa mukana.
void AsiakasToimittajaValintaTest::avoinKumppaniDialogiTuhoutuuTurvallisesti()
{
    QWidget omistaja;
    AsiakasToimittajaDlg* dialogi = new AsiakasToimittajaDlg(&omistaja);
    QLineEdit* rivi = dialogi->findChild<QLineEdit*>(QStringLiteral("ovtEdit"));
    QVERIFY(rivi);
    // Verkkolaskukentät ovat käytössä vain, kun Y-tunnus on kelvollinen
    dialogi->tauluun({ { QStringLiteral("nimi"), QStringLiteral("Asiakas Oy") },
        { QStringLiteral("alvtunnus"), QStringLiteral("FI01120389") },
        { QStringLiteral("ovt"), QStringLiteral("003701120389") },
        { QStringLiteral("operaattori"), QStringLiteral("003721291126") } });
    QVERIFY(rivi->isEnabled());
    QVERIFY(kirjoitaKenttaan(dialogi, rivi, QStringLiteral("1")));

    Havainto havainto;
    tarkkaile(rivi, &QLineEdit::editingFinished, dialogi, &havainto);
    delete dialogi;

    QCOMPARE(havainto.signaaleja, 1);
    QVERIFY(!havainto.yhteysVoimassa);
}

// Tilikenttä kirjoittaa tekstinsä uudelleen menettäessään kohdistuksen, joten
// tässä vaarallinen signaali on textChanged.
void AsiakasToimittajaValintaTest::avoinTilioteKirjaajaTuhoutuuTurvallisesti()
{
    Tosite tosite;
    TilioteApuri* apuri = new TilioteApuri(nullptr, &tosite);
    TilioteKirjaaja* kirjaaja = apuri->findChild<TilioteKirjaaja*>();
    QVERIFY(kirjaaja);
    kirjaaja->kirjaaUusia(QDate(2026, 1, 1));

    QLineEdit* rivi = kirjaaja->findChild<QLineEdit*>(QStringLiteral("tiliEdit"));
    QVERIFY(rivi);
    rivi->show();
    QVERIFY(kirjoitaKenttaan(kirjaaja, rivi, QStringLiteral("1910")));

    Havainto havainto;
    tarkkaile(rivi, &QLineEdit::textChanged, kirjaaja, &havainto);
    delete apuri;

    QCOMPARE(havainto.signaaleja, 1);
    QVERIFY(!havainto.yhteysVoimassa);
}

void AsiakasToimittajaValintaTest::kirjoitettuNimiValittyy()
{
    AsiakasToimittajaValinta valinta;
    QComboBox* combo = valinta.findChild<QComboBox*>(QString(), Qt::FindDirectChildrenOnly);
    QVERIFY(combo);

    QSignalSpy muuttui(&valinta, &AsiakasToimittajaValinta::muuttui);
    QVERIFY(muuttui.isValid());

    QTest::keyClicks(combo->lineEdit(), QStringLiteral("Oy"));

    QCOMPARE(muuttui.count(), 2);
    QCOMPARE(muuttui.last().first().toMap().value(QStringLiteral("nimi")).toString(), QStringLiteral("Oy"));
    QCOMPARE(valinta.nimi(), QStringLiteral("Oy"));
}

// Ei QTEST_MAIN: macOS:n framework-Qt:lla se loisi QCoreApplicationin
// (ks. liitecachetest), ja tämä testi tarvitsee widgetit.
int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setAttribute(Qt::AA_Use96Dpi, true);
    AsiakasToimittajaValintaTest testi;
    QTEST_SET_MAIN_SOURCE_PATH
    return QTest::qExec(&testi, argc, argv);
}

#include "clang_moc_diag_push.h"
#include "tst_asiakastoimittajavalinta.moc"
#include "clang_moc_diag_pop.h"
