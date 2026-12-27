/*
   Copyright (C) 2026 Kitsas contributors

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
*/
#include "selauspikanappaimet.h"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QApplication>
#include <QComboBox>
#include <QKeyEvent>
#include <QShortcut>

SelausPikanappaimet::SelausPikanappaimet(QWidget* sivu, QAbstractButton* edellinen, QAbstractButton* seuraava)
    : QObject(sivu)
    , sivu_(sivu)
{
    lisaa(Qt::Key_Comma, edellinen);
    lisaa(Qt::Key_Period, seuraava);
    sivu->installEventFilter(this);
}

void SelausPikanappaimet::lisaa(Qt::Key nappain, QAbstractButton* nappi)
{
    QShortcut* pikanappain = new QShortcut(QKeySequence(nappain), sivu_);
    pikanappain->setAutoRepeat(false);
    connect(pikanappain, &QShortcut::activated, nappi, [this, nappi] {
        if (!nappi->isEnabled())
            return;
        // Tositteen vaihtuessa kenttiä piilotetaan ja lukitaan, jolloin kohdistus
        // voisi siirtyä tekstikenttään ja seuraava painallus kirjoittaisi siihen
        sivu_->setFocus();
        nappi->click();
    });
}

bool SelausPikanappaimet::eventFilter(QObject* watched, QEvent* event)
{
    // Lapsiwidgetin käsittelemätön ShortcutOverride välittyy sivulle asti
    if (watched == sivu_ && event->type() == QEvent::ShortcutOverride) {
        const QKeyEvent* keyEvent = static_cast<QKeyEvent*>(event);
        if ((keyEvent->key() == Qt::Key_Comma || keyEvent->key() == Qt::Key_Period)
            // Joissakin näppäinasetteluissa piste tai pilkku vaatii vaihtonäppäimen
            && !(keyEvent->modifiers() & ~(Qt::KeypadModifier | Qt::ShiftModifier)) && kuuluuKirjoittamiselle()) {
            event->accept();
            return true;
        }
    }
    return QObject::eventFilter(watched, event);
}

bool SelausPikanappaimet::kuuluuKirjoittamiselle()
{
    const QWidget* kohdistettu = QApplication::focusWidget();

    // Valintalistasta voi hakea kirjoittamalla
    if (qobject_cast<const QComboBox*>(kohdistettu))
        return true;

    const QAbstractItemView* view = qobject_cast<const QAbstractItemView*>(kohdistettu);
    if (!view || !(view->editTriggers() & QAbstractItemView::AnyKeyPressed))
        return false;

    // Koko rivi, koska esimerkiksi alv-sarake ottaa vastaan näppäilyjä, vaikkei
    // sen solu ole muokattavissa
    const QModelIndex nykyinen = view->currentIndex();
    if (!nykyinen.isValid())
        return false;
    for (int i = 0; i < nykyinen.model()->columnCount(nykyinen.parent()); i++) {
        if (nykyinen.siblingAtColumn(i).flags() & Qt::ItemIsEditable)
            return true;
    }
    return false;
}
