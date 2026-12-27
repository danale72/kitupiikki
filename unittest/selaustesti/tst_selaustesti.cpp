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
#include <QListView>
#include <QMenu>
#include <QPushButton>
#include <QSettings>
#include <QSqlError>
#include <QSqlQuery>
#include <QTabBar>
#include <QTableView>
#include <QTemporaryDir>

#include "db/kirjanpito.h"
#include "db/tositetyyppimodel.h"
#include "kieli/kielet.h"
#include "selaus/selausmodel.h"
#include "selaus/selausproxymodel.h"
#include "selaus/selauswg.h"
#include "selaus/suodatinotsikko.h"
#include "selaus/tositeselausmodel.h"
#include "selaus/tositeselausproxymodel.h"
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

    void tilit_proxySuodattaa();
    void tilit_kaikkiRivi();
    void tilit_valintaSailyyJaksonVaihtuessa();
    void tilit_summatVastaavatRiveja();
    void tilit_loppusaldoVainYhdelleTilille();
    void tilit_yhdenTilinSelausJaPaluuKaikkiin();
    void tilit_napsautusVaihtaaRastin();
    void tilit_tositesuodatinToimiiEdelleen();

    void sarakkeet_vientiProxy();
    void sarakkeet_tositeProxy();
    void sarakkeet_suodatusOtsikosta();
    void sarakkeet_otsikkoToimiiMuutenEnnallaan();
    void sarakkeet_suodatinEiJaaVoimaanAvattaessa();
    void etsi_eiJaaVoimaanPiilossa();

private:
    TiliSuodatusModel* tilit() const { return sivu_->findChild<TiliSuodatusModel*>(); }
    QAbstractItemModel* rivit() const { return osa<QTableView>("selausView")->model(); }
    QString summat() const { return osa<QLabel>("summaLabel")->text(); }
    SuodatinOtsikko* otsikko() const { return sivu_->findChild<SuodatinOtsikko*>(); }
    void suodataOtsikosta(int sarake, const QString& teksti) const;
    void rastita(int tili, bool rasti) const;
    QSet<int> naytettavatTilit() const;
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
    "seuraavaNappi", "suodatinPino", "etsiEdit", "summaLabel", "poistaNappi", "paivitaNappi" };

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
    // Yhdellä rivillä pelkät välilehdet, päivämäärät ja summat veisivät enemmän (leveys riippuu fontista)
    const int yhdellaRivilla = tabit()->sizeHint().width() + 2 * osa<QWidget>("alkuEdit")->minimumWidth() + osa<QWidget>("summaLabel")->minimumWidth();
    QVERIFY2(pienin < yhdellaRivilla, qPrintable(QStringLiteral("%1 / %2").arg(pienin).arg(yhdellaRivilla)));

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

/** Rastittaa tilin, tai kaikki tilit (-1) */
void SelausTesti::rastita(int tili, bool rasti) const
{
    const QModelIndex index = tili < 0 ? tilit()->index(0) : tilit()->match(tilit()->index(0), TiliSuodatusModel::TiliRooli, tili, 1, Qt::MatchExactly).value(0);
    QVERIFY2(index.isValid(), qPrintable(QString::number(tili)));
    QVERIFY(tilit()->setData(index, rasti ? Qt::Checked : Qt::Unchecked, Qt::CheckStateRole));
}

QSet<int> SelausTesti::naytettavatTilit() const
{
    QSet<int> joukko;
    for (int i = 0; i < rivit()->rowCount(); i++)
        joukko.insert(rivit()->index(i, SelausModel::TILI).data(Qt::EditRole).toInt());
    return joukko;
}

static QVariantMap vienti(int id, int tili, const QString& selite = {}, const QString& kumppani = {})
{
    return { { "id", id }, { "tili", tili }, { "pvm", "2020-05-05" }, { "debet", "10.00" }, { "selite", selite },
        { "kumppani", QVariantMap { { "nimi", kumppani } } },
        { "tosite", QVariantMap { { "id", id }, { "tunniste", id }, { "pvm", "2020-05-05" } } } };
}

void SelausTesti::tilit_proxySuodattaa()
{
    SelausModel malli;
    SelausProxyModel proxy(&malli);
    QVariant data = QVariantList { vienti(1, 1910), vienti(2, 3000), vienti(3, 0), vienti(4, 1910) };
    malli.tietoSaapuu(&data);

    // Oletuksena kaikki, myös tiliöimättömät
    QCOMPARE(proxy.rowCount(), 4);

    TiliValinta valinta;
    valinta.valitse(1910, false);
    proxy.suodataTilit(valinta);
    QCOMPARE(proxy.rowCount(), 2);

    valinta.valitse(0, false);
    proxy.suodataTilit(valinta);
    QCOMPARE(proxy.rowCount(), 1);

    valinta.valitseKaikki(false);
    proxy.suodataTilit(valinta);
    QCOMPARE(proxy.rowCount(), 0);

    valinta.valitse(0, true);
    proxy.suodataTilit(valinta);
    QCOMPARE(proxy.rowCount(), 1);
    QCOMPARE(proxy.index(0, 0).data(Qt::UserRole).toInt(), 3);

    valinta.valitseKaikki(true);
    proxy.suodataTilit(valinta);
    QCOMPARE(proxy.rowCount(), 4);
}

void SelausTesti::tilit_kaikkiRivi()
{
    TiliSuodatusModel malli;
    malli.asetaTilit({ 0, 1910, 3000 });
    const auto rasti = [&malli](int rivi) { return malli.index(rivi).data(Qt::CheckStateRole).toInt() == Qt::Checked; };
    const auto aseta = [&malli](int rivi, bool valittu) { return malli.setData(malli.index(rivi), valittu ? Qt::Checked : Qt::Unchecked, Qt::CheckStateRole); };

    QCOMPARE(malli.rowCount(), 4);
    QVERIFY(rasti(0) && rasti(1) && rasti(2) && rasti(3));

    // Vain osa valittuna: kaikki-rivillä ei ole rastia
    QVERIFY(aseta(2, false));
    QVERIFY(!rasti(0) && rasti(1) && !rasti(2) && rasti(3));

    QVERIFY(aseta(0, true));
    QVERIFY(rasti(0) && rasti(1) && rasti(2) && rasti(3));

    QVERIFY(aseta(0, false));
    QVERIFY(!rasti(0) && !rasti(1) && !rasti(2) && !rasti(3));
    QVERIFY(malli.valitut().isEmpty());

    QVERIFY(aseta(1, true) && aseta(2, true) && aseta(3, true));
    QVERIFY(rasti(0));
}

void SelausTesti::tilit_valintaSailyyJaksonVaihtuessa()
{
    TiliSuodatusModel malli;
    malli.asetaTilit({ 1910, 3000 });
    // Piilotettu tili pysyy piilossa, uusi tili näkyy
    QVERIFY(malli.setData(malli.index(1), Qt::Unchecked, Qt::CheckStateRole));
    malli.asetaTilit({ 3000, 4000 });
    QCOMPARE(malli.valitut(), QList<int>({ 3000, 4000 }));
    malli.asetaTilit({ 1910, 3000, 4000 });
    QCOMPARE(malli.valitut(), QList<int>({ 3000, 4000 }));

    // Vain yksi tili valittuna: uusi tili ei tule näkyviin
    QVERIFY(malli.setData(malli.index(0), Qt::Unchecked, Qt::CheckStateRole));
    QVERIFY(malli.setData(malli.index(1), Qt::Checked, Qt::CheckStateRole));
    malli.asetaTilit({ 1910, 3000, 5000 });
    QCOMPARE(malli.valitut(), QList<int>({ 1910 }));
}

void SelausTesti::tilit_summatVastaavatRiveja()
{
    valitse(SelausWg::VIENNIT);
    QCOMPARE(rivit()->rowCount(), 19);
    QVERIFY(naytettavatTilit().contains(0));

    rastita(4000, false);
    rastita(0, false);
    QVERIFY(!naytettavatTilit().contains(4000));
    QVERIFY(!naytettavatTilit().contains(0));
    QVERIFY(naytettavatTilit().contains(1910));

    qlonglong debet = 0;
    for (int i = 0; i < rivit()->rowCount(); i++)
        debet += rivit()->index(i, SelausModel::DEBET).data(Qt::EditRole).toLongLong();
    QVERIFY(summat().contains(Euro(debet).display()));
    QVERIFY(summat().endsWith(QStringLiteral("Lkm %1").arg(rivit()->rowCount())));

    rastita(-1, false);
    QCOMPARE(rivit()->rowCount(), 0);
    QVERIFY(summat().endsWith(QStringLiteral("Lkm 0")));

    rastita(-1, true);
    QCOMPARE(rivit()->rowCount(), 19);
}

void SelausTesti::tilit_loppusaldoVainYhdelleTilille()
{
    const QString loppusaldo = QStringLiteral("Loppusaldo");
    valitse(SelausWg::VIENNIT);
    QTest::qWait(30);
    QVERIFY(!summat().contains(loppusaldo));

    rastita(-1, false);
    rastita(1910, true);
    // 12,40 - 36,08
    QTRY_VERIFY(summat().contains(loppusaldo + " " + Euro(-2368).display()));

    rastita(3000, true);
    QTest::qWait(30);
    QVERIFY(!summat().contains(loppusaldo));

    // Tiliöimättömillä ei ole saldoa
    rastita(-1, false);
    rastita(0, true);
    QTest::qWait(30);
    QCOMPARE(rivit()->rowCount(), 1);
    QVERIFY(!summat().contains(loppusaldo));
}

void SelausTesti::tilit_yhdenTilinSelausJaPaluuKaikkiin()
{
    const Tilikausi kausi = kp()->tilikaudet()->tilikausiPaivalle(kp()->tilikaudet()->kirjanpitoLoppuu());
    sivu_->selaa(1910, kausi);
    QTest::qWait(30);
    QCOMPARE(tabit()->currentIndex(), int(SelausWg::VIENNIT));
    QCOMPARE(naytettavatTilit(), QSet<int>({ 1910 }));
    QTRY_VERIFY(summat().contains(QStringLiteral("Loppusaldo")));
    QCOMPARE(tilit()->index(0).data(Qt::CheckStateRole).toInt(), int(Qt::Unchecked));

    // Toinen tili samalla välilehdellä
    sivu_->selaa(3000, kausi);
    QTest::qWait(30);
    QCOMPARE(naytettavatTilit(), QSet<int>({ 3000 }));

    rastita(-1, true);
    QTest::qWait(30);
    QCOMPARE(rivit()->rowCount(), 19);
    QVERIFY(!summat().contains(QStringLiteral("Loppusaldo")));
}

void SelausTesti::tilit_napsautusVaihtaaRastin()
{
    valitse(SelausWg::VIENNIT);
    osa<QPushButton>("tiliNappi")->menu()->popup(QPoint(0, 0));
    auto* lista = osa<QListView>("tiliLista");
    QVERIFY(lista);
    QTRY_VERIFY(lista->isVisible());

    const QRect rivi = lista->visualRect(tilit()->index(0));
    // Tekstin ja rastiruudun napsautus vaihtavat kumpikin rastin kerran
    QTest::mouseClick(lista->viewport(), Qt::LeftButton, {}, rivi.center());
    QCOMPARE(rivit()->rowCount(), 0);
    QVERIFY(lista->isVisible());
    QTest::mouseClick(lista->viewport(), Qt::LeftButton, {}, QPoint(rivi.left() + 10, rivi.center().y()));
    QCOMPARE(rivit()->rowCount(), 19);
    osa<QPushButton>("tiliNappi")->menu()->close();
}

void SelausTesti::tilit_tositesuodatinToimiiEdelleen()
{
    auto* combo = osa<QComboBox>("tiliCombo");
    QVERIFY(combo->isVisible());
    QVERIFY(!osa<QPushButton>("tiliNappi")->isVisible());
    QCOMPARE(rivit()->rowCount(), 6);
    combo->setCurrentIndex(combo->findData(int(TositeTyyppi::MENO)));
    QCOMPARE(rivit()->rowCount(), 3);
    QVERIFY(summat().endsWith(QStringLiteral("Lkm 3")));

    valitse(SelausWg::VIENNIT);
    QVERIFY(!combo->isVisible());
    QVERIFY(osa<QPushButton>("tiliNappi")->isVisible());
    QCOMPARE(rivit()->rowCount(), 19);
}

void SelausTesti::sarakkeet_vientiProxy()
{
    SelausModel malli;
    SelausProxyModel proxy(&malli);
    QVariant data = QVariantList { vienti(1, 1910, "Vuokra tammikuu", "Kiinteistö Oy"), vienti(2, 3000, "Myynti", "Vuokraaja"),
        vienti(3, 3000, "VUOKRA helmikuu"), vienti(4, 1910) };
    malli.tietoSaapuu(&data);

    // Haku kohdistuu vain selitteeseen, ei kumppaniin
    proxy.suodataSarake(SelausModel::SELITE, "vuokra");
    QCOMPARE(proxy.rowCount(), 2);
    QCOMPARE(proxy.sarakkeenSuodatin(SelausModel::SELITE), QStringLiteral("vuokra"));

    // Yhdessä tilisuodattimen ja haun kanssa
    TiliValinta valinta;
    valinta.valitse(1910, false);
    proxy.suodataTilit(valinta);
    QCOMPARE(proxy.rowCount(), 1);
    proxy.etsi("tammikuu");
    QCOMPARE(proxy.rowCount(), 0);
    proxy.etsi("helmikuu");
    QCOMPARE(proxy.rowCount(), 1);

    proxy.etsi(QString());
    proxy.suodataTilit(TiliValinta());
    proxy.suodataSarake(SelausModel::SELITE, "  ");
    QCOMPARE(proxy.rowCount(), 4);
}

void SelausTesti::sarakkeet_tositeProxy()
{
    TositeSelausModel malli;
    TositeSelausProxyModel proxy(&malli, nullptr);
    const auto tosite = [](int id, int tyyppi, const QString& otsikko, const QString& kumppani) {
        return QVariantMap { { "id", id }, { "tyyppi", tyyppi }, { "pvm", "2020-05-05" }, { "tila", 100 }, { "tunniste", id },
            { "otsikko", otsikko }, { "kumppani", kumppani }, { "summa", "10.00" } };
    };
    QVariant data = QVariantList { tosite(1, TositeTyyppi::MENO, "Vuokra", "Kiinteistö Oy"), tosite(2, TositeTyyppi::MENO, "Sähkö", "Vuokra Oy"),
        tosite(3, TositeTyyppi::TULO, "Vuokra", "Asiakas Oy") };
    malli.tietoSaapuu(&data);

    proxy.suodataSarake(TositeSelausModel::OTSIKKO, "vuokra");
    QCOMPARE(proxy.rowCount(), 2);
    proxy.suodataSarake(TositeSelausModel::ASIAKASTOIMITTAJA, "kiint");
    QCOMPARE(proxy.rowCount(), 1);
    proxy.suodataSarake(TositeSelausModel::OTSIKKO, QString());
    proxy.suodataSarake(TositeSelausModel::ASIAKASTOIMITTAJA, "oy");
    QCOMPARE(proxy.rowCount(), 3);
    proxy.suodataTositetyyppi(TositeTyyppi::MENO);
    QCOMPARE(proxy.rowCount(), 2);
    proxy.etsi("sähkö");
    QCOMPARE(proxy.rowCount(), 1);
    proxy.etsi(QString());
    proxy.suodataTositetyyppi(-1);
    proxy.tyhjennaSarakkeet();
    QCOMPARE(proxy.rowCount(), 3);
}

/** Avaa suodattimen otsikon painikkeesta ja kirjoittaa siihen */
void SelausTesti::suodataOtsikosta(int sarake, const QString& teksti) const
{
    QTest::mouseClick(otsikko()->viewport(), Qt::LeftButton, {}, otsikko()->painike(sarake).center());
    auto* ikkuna = otsikko()->findChild<QFrame*>(QStringLiteral("sarakeSuodatin"));
    QVERIFY(ikkuna && ikkuna->isVisible());
    auto* haku = ikkuna->findChild<QLineEdit*>();
    haku->setText(teksti);
    QTest::keyClick(haku, Qt::Key_Return);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!otsikko()->findChild<QFrame*>(QStringLiteral("sarakeSuodatin")));
}

void SelausTesti::sarakkeet_suodatusOtsikosta()
{
    QVERIFY(otsikko()->painike(TositeSelausModel::PVM).isEmpty());
    const Qt::SortOrder jarjestys = otsikko()->sortIndicatorOrder();
    const int jarjestetty = otsikko()->sortIndicatorSection();

    const QImage ennen = otsikko()->grab().toImage();
    suodataOtsikosta(TositeSelausModel::ASIAKASTOIMITTAJA, QStringLiteral("rtv"));
    QCOMPARE(rivit()->rowCount(), 2);
    QVERIFY(summat().endsWith(QStringLiteral("Lkm 2")));
    // Voimassa oleva suodatin näkyy otsikossa
    QVERIFY(otsikko()->grab().toImage() != ennen);

    suodataOtsikosta(TositeSelausModel::OTSIKKO, QStringLiteral("rakennus"));
    QCOMPARE(rivit()->rowCount(), 1);
    osa<QLineEdit>("etsiEdit")->setText(QStringLiteral("eilöydy"));
    QCOMPARE(rivit()->rowCount(), 0);
    QVERIFY(summat().endsWith(QStringLiteral("Lkm 0")));
    osa<QLineEdit>("etsiEdit")->clear();

    suodataOtsikosta(TositeSelausModel::OTSIKKO, QString());
    suodataOtsikosta(TositeSelausModel::ASIAKASTOIMITTAJA, QString());
    QCOMPARE(rivit()->rowCount(), 6);
    QVERIFY(summat().endsWith(QStringLiteral("Lkm 6")));

    // Painike ei muuttanut järjestystä
    QCOMPARE(otsikko()->sortIndicatorSection(), jarjestetty);
    QCOMPARE(otsikko()->sortIndicatorOrder(), jarjestys);

    valitse(SelausWg::VIENNIT);
    QVERIFY(otsikko()->painike(SelausModel::KUMPPANI).isEmpty());
    suodataOtsikosta(SelausModel::SELITE, QStringLiteral("marginaali"));
    QCOMPARE(rivit()->rowCount(), 4);
    rastita(0, false);
    QCOMPARE(rivit()->rowCount(), 3);
    QVERIFY(summat().endsWith(QStringLiteral("Lkm 3")));
}

void SelausTesti::sarakkeet_otsikkoToimiiMuutenEnnallaan()
{
    const int sarake = TositeSelausModel::ASIAKASTOIMITTAJA;
    const auto kohta = [&](int x) { return QPoint(otsikko()->sectionViewportPosition(sarake) + x, otsikko()->height() / 2); };

    // Järjestäminen
    QTest::mouseClick(otsikko()->viewport(), Qt::LeftButton, {}, kohta(20));
    QCOMPARE(otsikko()->sortIndicatorSection(), sarake);
    const Qt::SortOrder jarjestys = otsikko()->sortIndicatorOrder();
    QTest::mouseClick(otsikko()->viewport(), Qt::LeftButton, {}, kohta(20));
    QVERIFY(otsikko()->sortIndicatorOrder() != jarjestys);

    // Leveyden muuttaminen painikkeen vieressä olevasta reunasta
    const auto raahaa = [&](const QPoint& mista, const QPoint& mihin) {
        QTest::mousePress(otsikko()->viewport(), Qt::LeftButton, {}, mista);
        for (const QPoint& piste : { (mista + mihin) / 2, mihin }) {
            QMouseEvent siirto(QEvent::MouseMove, piste, otsikko()->viewport()->mapToGlobal(piste), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
            QApplication::sendEvent(otsikko()->viewport(), &siirto);
        }
        QTest::mouseRelease(otsikko()->viewport(), Qt::LeftButton, {}, mihin);
    };
    const int leveys = otsikko()->sectionSize(sarake);
    raahaa(kohta(leveys - 2), kohta(leveys - 62));
    QCOMPARE(otsikko()->sectionSize(sarake), leveys - 60);

    // Siirtäminen
    const int paikka = otsikko()->visualIndex(sarake);
    raahaa(kohta(20), QPoint(5, otsikko()->height() / 2));
    QVERIFY(otsikko()->visualIndex(sarake) < paikka);
}

void SelausTesti::sarakkeet_suodatinEiJaaVoimaanAvattaessa()
{
    valitse(SelausWg::VIENNIT);
    suodataOtsikosta(SelausModel::SELITE, QStringLiteral("eilöydy"));
    rastita(1910, false);
    QCOMPARE(rivit()->rowCount(), 0);

    // Raportilta avattu tilin selaus näyttää kaikki tilin viennit
    sivu_->selaa(1910, kp()->tilikaudet()->tilikausiPaivalle(kp()->tilikaudet()->kirjanpitoLoppuu()));
    QTest::qWait(30);
    QCOMPARE(rivit()->rowCount(), 2);
}

void SelausTesti::etsi_eiJaaVoimaanPiilossa()
{
    osa<QLineEdit>("etsiEdit")->setText(QStringLiteral("eilöydy"));
    QCOMPARE(rivit()->rowCount(), 0);
    QVERIFY(summat().endsWith(QStringLiteral("Lkm 0")));
    valitse(SelausWg::VIENNIT);
    valitse(SelausWg::TOSITTEET);
    QVERIFY(osa<QLineEdit>("etsiEdit")->text().isEmpty());
    QCOMPARE(rivit()->rowCount(), 6);
}

QTEST_APPLESS_MAIN(SelausTesti)

#include "clang_moc_diag_push.h"
#include "tst_selaustesti.moc"
#include "clang_moc_diag_pop.h"
