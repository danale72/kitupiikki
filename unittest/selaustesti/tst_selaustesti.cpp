/*
   Copyright (C) 2026 Alexei Danilov

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
*/

#include <QtTest>
#include <QApplication>
#include <QComboBox>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QSqlError>
#include <QSqlQuery>
#include <QTabBar>
#include <QTableView>
#include <QTemporaryDir>

#include "db/kirjanpito.h"
#include "kieli/kielet.h"
#include "selaus/selauswg.h"
#include "sqlite/sqlitemodel.h"
#include "tools/kpdateedit.h"

/**
 * @brief Selaa-sivun yläpalkki ja suodattimet (issuet #54, #55 ja #56)
 */
class SelausTesti : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void ylapalkki_valilehdetOmallaRivillaan();
    void ylapalkki_pysyyPaikallaan();
    void ylapalkki_mahtuuKapeaanIkkunaan();

private:
    template <class T>
    T* osa(const char* nimi) const { return sivu_->findChild<T*>(QString::fromLatin1(nimi)); }
    QTabBar* tabit() const { return osa<QTabBar>("valintaTab"); }
    QRect alue(const char* nimi) const;
    QMap<QByteArray, QRect> paikat() const;
    void valitse(int valilehti);
    void jakso(const QDate& alku, const QDate& loppu);

    QTemporaryDir kansio_;
    std::unique_ptr<SelausWg> sivu_;
};

static const QList<const char*> OSAT = { "edellinenNappi", "kuukausiNappi", "tilikausiButton", "alkuEdit", "loppuEdit",
    "seuraavaNappi", "tiliCombo", "etsiEdit", "summaLabel", "poistaNappi", "paivitaNappi" };

void SelausTesti::initTestCase()
{
    static int argc = 1;
    static char arg0[] = "selaustesti";
    static char* argv[] = { arg0, nullptr };

    QVERIFY(kansio_.isValid());
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, kansio_.path());

    auto* app = new QApplication(argc, argv);
    app->setOrganizationName(QStringLiteral("Kiswas selaustesti"));
    app->setApplicationName(QStringLiteral("selaustesti"));
    Kielet::alustaKielet(QStringLiteral(":/tr/tulkki.json"));
    kp()->asetaInstanssi(new Kirjanpito());
}

void SelausTesti::init()
{
    kp()->settings()->clear();
    const QString tiedosto = kansio_.filePath(QStringLiteral("selaus.kitsas"));
    QVERIFY(QFile::copy(QStringLiteral(":/testidata/oy.kitsas"), tiedosto));
    QVERIFY(QFile::setPermissions(tiedosto, QFileDevice::WriteUser | QFileDevice::ReadUser));
    QVERIFY(kp()->avaaTietokanta(tiedosto));

    // Testiaineiston tositteet ovat poistettuja: palautetaan osa kirjanpitoon
    QSqlQuery kysely(kp()->sqlite()->tietokanta());
    for (const char* lause : { "UPDATE Tosite SET tila=100 WHERE id IN (2,3,6,8,9,10)",
             "UPDATE Tosite SET kumppani=2 WHERE id IN (2,3)",
             "UPDATE Tosite SET kumppani=4 WHERE id=6",
             "UPDATE Vienti SET tili=NULL WHERE id=25" })
        QVERIFY2(kysely.exec(QString::fromLatin1(lause)), qPrintable(kysely.lastError().text()));

    sivu_ = std::make_unique<SelausWg>();
    sivu_->resize(1500, 600);
    sivu_->alusta();
    sivu_->show();
    sivu_->siirrySivulle();
    QTest::qWait(30);
}

void SelausTesti::cleanup()
{
    sivu_.reset();
    kp()->sqlite()->sulje();
    QVERIFY(QFile::remove(kansio_.filePath(QStringLiteral("selaus.kitsas"))));
}

QRect SelausTesti::alue(const char* nimi) const
{
    const auto* widget = osa<QWidget>(nimi);
    return QRect(widget->mapTo(sivu_.get(), QPoint(0, 0)), widget->size());
}

QMap<QByteArray, QRect> SelausTesti::paikat() const
{
    QMap<QByteArray, QRect> kaikki;
    for (const char* nimi : OSAT) {
        if (osa<QWidget>(nimi)->isVisible())
            kaikki.insert(nimi, alue(nimi));
    }
    return kaikki;
}

void SelausTesti::valitse(int valilehti)
{
    tabit()->setCurrentIndex(valilehti);
    QTest::qWait(30);
}

void SelausTesti::jakso(const QDate& alku, const QDate& loppu)
{
    osa<KpDateEdit>("alkuEdit")->setDate(alku);
    osa<KpDateEdit>("loppuEdit")->setDate(loppu);
    sivu_->paivita();
    QTest::qWait(30);
}

void SelausTesti::ylapalkki_valilehdetOmallaRivillaan()
{
    QCOMPARE(tabit()->count(), 6);
    for (const char* nimi : OSAT)
        QVERIFY2(alue(nimi).bottom() < alue("valintaTab").top(), nimi);
    QVERIFY(alue("valintaTab").bottom() < alue("selausView").top());
}

void SelausTesti::ylapalkki_pysyyPaikallaan()
{
    const Tilikausi kausi = kp()->tilikaudet()->tilikausiPaivalle(kp()->tilikaudet()->kirjanpitoLoppuu());
    const QDate alku = kausi.alkaa();

    QMap<QByteArray, QRect> odotetut;
    const auto tarkasta = [&](const QString& tilanne) {
        const auto nyt = paikat();
        for (auto it = nyt.cbegin(); it != nyt.cend(); ++it) {
            if (!odotetut.contains(it.key()))
                odotetut.insert(it.key(), it.value());
            QVERIFY2(odotetut.value(it.key()) == it.value(),
                qPrintable(QStringLiteral("%1: %2 siirtyi %3 -> %4").arg(tilanne, QString::fromLatin1(it.key())).arg(odotetut.value(it.key()).x()).arg(it.value().x())));
        }
    };

    for (int i = 0; i < tabit()->count(); i++) {
        valitse(i);
        jakso(alku, kausi.paattyy());
        tarkasta(QStringLiteral("Välilehti %1, tilikausi").arg(i));
        jakso(alku, alku.addMonths(1).addDays(-1));
        tarkasta(QStringLiteral("Välilehti %1, kuukausi").arg(i));
        jakso(alku.addDays(3), alku.addDays(12));
        tarkasta(QStringLiteral("Välilehti %1, muu jakso").arg(i));
    }
}

void SelausTesti::ylapalkki_mahtuuKapeaanIkkunaan()
{
    int pienin = 0;
    for (int i = 0; i < tabit()->count(); i++) {
        valitse(i);
        // Leveys ei riipu välilehdestä eikä summista
        if (!i)
            pienin = sivu_->minimumSizeHint().width();
        QCOMPARE(sivu_->minimumSizeHint().width(), pienin);
    }
    QVERIFY2(pienin <= 900, qPrintable(QString::number(pienin)));

    sivu_->resize(sivu_->minimumSizeHint().width(), 600);
    valitse(SelausWg::VIENNIT);
    const auto nyt = paikat();
    for (auto a = nyt.cbegin(); a != nyt.cend(); ++a) {
        QVERIFY2(sivu_->rect().contains(a.value()), a.key().constData());
        for (auto b = std::next(a); b != nyt.cend(); ++b)
            QVERIFY2(!a.value().intersects(b.value()), qPrintable(QString::fromLatin1(a.key() + " / " + b.key())));
    }
    // Mikään osa ei jää vajaaksi
    QVERIFY(tabit()->width() >= tabit()->sizeHint().width());
    for (const char* nimi : { "alkuEdit", "loppuEdit" }) {
        const auto* pvm = osa<QLineEdit>(nimi);
        QVERIFY2(pvm->width() >= pvm->fontMetrics().horizontalAdvance(pvm->text()) + 50, nimi);
    }
    const auto* summa = osa<QLabel>("summaLabel");
    QVERIFY(summa->width() >= summa->sizeHint().width());
}

QTEST_APPLESS_MAIN(SelausTesti)

#include "clang_moc_diag_push.h"
#include "tst_selaustesti.moc"
#include "clang_moc_diag_pop.h"
