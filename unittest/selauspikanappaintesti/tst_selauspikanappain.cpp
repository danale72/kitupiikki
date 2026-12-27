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
#include <QPushButton>
#include <QSignalSpy>
#include <QStandardItemModel>
#include <QTableView>
#include <QVBoxLayout>
#include <QtTest>

#include "kirjaus/selauspikanappaimet.h"

class SelausPikanappainTesti : public QObject {
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void nappaimetSelaavat();
    void kaytostaPoistettuNappiEiSelaa();
    void tekstikenttaanVoiKirjoittaa();
    void lukittuTekstikenttaSelaa();
    void muokattavaSoluAloittaaMuokkauksen();
    void muokattavanRivinLukittuSoluEiSelaa();
    void vaihtonappaimellaKirjoitettuMerkkiEiSelaa();
    void valintalistaanVoiKirjoittaa();
    void lukittuSoluSelaa();
    void kohdistusEiSiirryTekstikenttaan();

private:
    QWidget* ikkuna_ = nullptr;
    QPushButton* edellinen_ = nullptr;
    QPushButton* seuraava_ = nullptr;
    QLineEdit* rivi_ = nullptr;
    QTableView* taulu_ = nullptr;
    QStandardItemModel* malli_ = nullptr;
    QSignalSpy* taakse_ = nullptr;
    QSignalSpy* eteen_ = nullptr;
};

void SelausPikanappainTesti::init()
{
    ikkuna_ = new QWidget;
    QVBoxLayout* leiska = new QVBoxLayout(ikkuna_);
    edellinen_ = new QPushButton;
    seuraava_ = new QPushButton;
    taulu_ = new QTableView;
    rivi_ = new QLineEdit;
    malli_ = new QStandardItemModel(1, 1, ikkuna_);
    malli_->setItem(0, 0, new QStandardItem);
    taulu_->setModel(malli_);
    // Ilman CurrentChanged-ehtoa editori ei ole valmiiksi auki, kuten ei Esc-näppäimen jälkeenkään
    taulu_->setEditTriggers(QAbstractItemView::AnyKeyPressed);
    leiska->addWidget(edellinen_);
    leiska->addWidget(rivi_);
    leiska->addWidget(taulu_);
    leiska->addWidget(seuraava_);
    new SelausPikanappaimet(ikkuna_, edellinen_, seuraava_);

    taakse_ = new QSignalSpy(edellinen_, &QPushButton::clicked);
    eteen_ = new QSignalSpy(seuraava_, &QPushButton::clicked);

    ikkuna_->show();
    ikkuna_->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(ikkuna_));
    ikkuna_->setFocus();
}

void SelausPikanappainTesti::cleanup()
{
    delete taakse_;
    delete eteen_;
    delete ikkuna_;
}

void SelausPikanappainTesti::nappaimetSelaavat()
{
    QTest::keyClick(ikkuna_, Qt::Key_Period);
    QCOMPARE(eteen_->count(), 1);
    QCOMPARE(taakse_->count(), 0);

    QTest::keyClick(ikkuna_, Qt::Key_Comma);
    QCOMPARE(eteen_->count(), 1);
    QCOMPARE(taakse_->count(), 1);
}

void SelausPikanappainTesti::kaytostaPoistettuNappiEiSelaa()
{
    seuraava_->setEnabled(false);
    QTest::keyClick(ikkuna_, Qt::Key_Period);
    QCOMPARE(eteen_->count(), 0);
}

void SelausPikanappainTesti::tekstikenttaanVoiKirjoittaa()
{
    rivi_->setFocus();
    QTest::keyClicks(rivi_, QStringLiteral("1.5,"));
    QCOMPARE(rivi_->text(), QStringLiteral("1.5,"));
    QCOMPARE(eteen_->count(), 0);
    QCOMPARE(taakse_->count(), 0);
}

void SelausPikanappainTesti::lukittuTekstikenttaSelaa()
{
    rivi_->setReadOnly(true);
    rivi_->setFocus();
    QTest::keyClick(rivi_, Qt::Key_Period, Qt::NoModifier);
    QCOMPARE(eteen_->count(), 1);
}

void SelausPikanappainTesti::muokattavaSoluAloittaaMuokkauksen()
{
    taulu_->setFocus();
    taulu_->selectionModel()->setCurrentIndex(malli_->index(0, 0), QItemSelectionModel::NoUpdate);
    QTest::keyClicks(taulu_, QStringLiteral(","));
    QCOMPARE(taakse_->count(), 0);

    QLineEdit* editori = taulu_->viewport()->findChild<QLineEdit*>();
    QVERIFY(editori);
    QCOMPARE(editori->text(), QStringLiteral(","));
    QTest::keyClicks(editori, QStringLiteral("5."));
    QCOMPARE(editori->text(), QStringLiteral(",5."));
    QCOMPARE(eteen_->count(), 0);
}

void SelausPikanappainTesti::muokattavanRivinLukittuSoluEiSelaa()
{
    // Vientien alv-sarakkeen solu ei ole muokattavissa, mutta siihen näppäillään verokanta
    QStandardItem* lukittu = new QStandardItem;
    lukittu->setEditable(false);
    malli_->setItem(0, 1, lukittu);
    taulu_->setFocus();
    taulu_->selectionModel()->setCurrentIndex(malli_->index(0, 1), QItemSelectionModel::NoUpdate);
    QTest::keyClicks(taulu_, QStringLiteral("25,5"));
    QCOMPARE(taakse_->count(), 0);
}

void SelausPikanappainTesti::vaihtonappaimellaKirjoitettuMerkkiEiSelaa()
{
    taulu_->setFocus();
    taulu_->selectionModel()->setCurrentIndex(malli_->index(0, 0), QItemSelectionModel::NoUpdate);
    QTest::keyClick(taulu_, Qt::Key_Period, Qt::ShiftModifier);
    QCOMPARE(eteen_->count(), 0);
}

void SelausPikanappainTesti::valintalistaanVoiKirjoittaa()
{
    QComboBox* lista = new QComboBox;
    lista->addItems({ QStringLiteral("Yleinen"), QStringLiteral("1.2 Projekti") });
    ikkuna_->layout()->addWidget(lista);
    lista->show();
    lista->setFocus();
    QVERIFY(lista->hasFocus());
    QTest::keyClicks(lista, QStringLiteral("1.2"));
    QCOMPARE(eteen_->count(), 0);
    QCOMPARE(lista->currentIndex(), 1);
}

void SelausPikanappainTesti::lukittuSoluSelaa()
{
    malli_->item(0, 0)->setEditable(false);
    taulu_->setFocus();
    taulu_->selectionModel()->setCurrentIndex(malli_->index(0, 0), QItemSelectionModel::NoUpdate);
    QTest::keyClicks(taulu_, QStringLiteral("."));
    QCOMPARE(eteen_->count(), 1);
}

void SelausPikanappainTesti::kohdistusEiSiirryTekstikenttaan()
{
    // Kohdistettu widget piilotetaan tositteen vaihtuessa: ilman kohdistuksen
    // siirtämistä sivulle se siirtyisi seuraavaan kenttään eli riville
    QWidget::setTabOrder(edellinen_, rivi_);
    edellinen_->setFocus();
    connect(seuraava_, &QPushButton::clicked, edellinen_, &QWidget::hide);
    QTest::keyClick(edellinen_, Qt::Key_Period);
    QVERIFY(!rivi_->hasFocus());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Period);
    QCOMPARE(eteen_->count(), 2);
    QCOMPARE(rivi_->text(), QString());
}

// Ei QTEST_MAIN: macOS:n framework-Qt:lla se loisi QCoreApplicationin
int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    SelausPikanappainTesti testi;
    QTEST_SET_MAIN_SOURCE_PATH
    return QTest::qExec(&testi, argc, argv);
}

#include "clang_moc_diag_push.h"
#include "tst_selauspikanappain.moc"
#include "clang_moc_diag_pop.h"
