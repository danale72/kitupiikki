/*
   Copyright (C) 2026 Alexei Danilov

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
*/

#include "suodatinotsikko.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QHelpEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QStyleOptionHeader>
#include <QToolTip>

#include "sarakesuodatinproxy.h"

static constexpr int PAINIKKEEN_KOKO = 16;
// Sarakkeen reunasta tartutaan leveyttä muutettaessa, joten painike on siitä irti
static constexpr int REUNA = 6;

SuodatinOtsikko::SuodatinOtsikko(QWidget* parent)
    : QHeaderView(Qt::Horizontal, parent)
{
    setSectionsClickable(true);
    setHighlightSections(true);
}

void SuodatinOtsikko::asetaSuodatin(SarakeSuodatinProxy* proxy, const QList<int>& sarakkeet)
{
    proxy_ = proxy;
    sarakkeet_ = sarakkeet;
    viewport()->update();
}

QRect SuodatinOtsikko::painike(int sarake) const
{
    if (!proxy_ || !sarakkeet_.contains(sarake) || isSectionHidden(sarake))
        return {};
    const int oikea = sectionViewportPosition(sarake) + sectionSize(sarake) - REUNA;
    return QRect(oikea - PAINIKKEEN_KOKO, (viewport()->height() - PAINIKKEEN_KOKO) / 2, PAINIKKEEN_KOKO, PAINIKKEEN_KOKO);
}

void SuodatinOtsikko::paintSection(QPainter* painter, const QRect& rect, int logicalIndex) const
{
    const QRect alue = painike(logicalIndex);
    if (alue.isEmpty()) {
        QHeaderView::paintSection(painter, rect, logicalIndex);
        return;
    }

    // Tausta koko sarakkeelle, mutta teksti ja järjestysnuoli vain painikkeen viereen
    QStyleOptionHeader tausta;
    initStyleOption(&tausta);
    tausta.rect = rect;
    tausta.section = logicalIndex;
    painter->save();
    style()->drawControl(QStyle::CE_HeaderSection, &tausta, painter, this);
    painter->restore();
    painter->save();
    QHeaderView::paintSection(painter, rect.adjusted(0, 0, -(PAINIKKEEN_KOKO + REUNA), 0), logicalIndex);
    painter->restore();

    const QRectF kuva = QRectF(alue).adjusted(2.5, 2.5, -2.5, -2.5);
    const qreal keski = kuva.center().x();
    QPainterPath suppilo;
    suppilo.addPolygon(QPolygonF { { kuva.topLeft(), kuva.topRight(), { keski + 1.5, kuva.center().y() }, { keski + 1.5, kuva.bottom() },
        { keski - 1.5, kuva.bottom() - 1.5 }, { keski - 1.5, kuva.center().y() } } });
    suppilo.closeSubpath();

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    if (proxy_->sarakkeenSuodatin(logicalIndex).isEmpty()) {
        painter->setPen(palette().color(QPalette::ButtonText));
    } else {
        painter->setPen(Qt::NoPen);
        painter->setBrush(palette().highlight());
        painter->drawRoundedRect(alue, 3, 3);
        painter->setBrush(palette().highlightedText());
    }
    painter->drawPath(suppilo);
    painter->restore();
}

int SuodatinOtsikko::painikeKohdassa(const QPoint& kohta) const
{
    const int sarake = logicalIndexAt(kohta);
    return sarake > -1 && painike(sarake).contains(kohta) ? sarake : -1;
}

void SuodatinOtsikko::mousePressEvent(QMouseEvent* event)
{
    painettu_ = event->button() == Qt::LeftButton ? painikeKohdassa(event->position().toPoint()) : -1;
    // Painike ei järjestä eikä siirrä saraketta
    if (painettu_ < 0)
        QHeaderView::mousePressEvent(event);
}

void SuodatinOtsikko::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (painikeKohdassa(event->position().toPoint()) < 0)
        QHeaderView::mouseDoubleClickEvent(event);
}

void SuodatinOtsikko::mouseMoveEvent(QMouseEvent* event)
{
    if (painettu_ < 0)
        QHeaderView::mouseMoveEvent(event);
}

void SuodatinOtsikko::mouseReleaseEvent(QMouseEvent* event)
{
    if (painettu_ < 0) {
        QHeaderView::mouseReleaseEvent(event);
        return;
    }
    const int sarake = painettu_;
    painettu_ = -1;
    if (painikeKohdassa(event->position().toPoint()) == sarake)
        avaaSuodatin(sarake);
}

bool SuodatinOtsikko::viewportEvent(QEvent* event)
{
    if (event->type() == QEvent::ToolTip) {
        const auto* ohje = static_cast<QHelpEvent*>(event);
        const int sarake = painikeKohdassa(ohje->pos());
        if (sarake > -1) {
            const QString haku = proxy_->sarakkeenSuodatin(sarake);
            QToolTip::showText(ohje->globalPos(), haku.isEmpty() ? tr("Suodata saraketta") : tr("Suodatettu: %1").arg(haku), viewport());
            return true;
        }
    }
    return QHeaderView::viewportEvent(event);
}

void SuodatinOtsikko::avaaSuodatin(int sarake)
{
    auto* ikkuna = new QFrame(this, Qt::Popup);
    ikkuna->setObjectName(QStringLiteral("sarakeSuodatin"));
    ikkuna->setAttribute(Qt::WA_DeleteOnClose);
    ikkuna->setFrameShape(QFrame::StyledPanel);

    auto* haku = new QLineEdit(proxy_->sarakkeenSuodatin(sarake), ikkuna);
    haku->setPlaceholderText(tr("Etsi sarakkeesta %1").arg(model()->headerData(sarake, Qt::Horizontal).toString()));
    haku->setClearButtonEnabled(true);
    haku->setMinimumWidth(240);
    haku->selectAll();

    auto* leiska = new QHBoxLayout(ikkuna);
    leiska->setContentsMargins(6, 6, 6, 6);
    leiska->addWidget(haku);

    connect(haku, &QLineEdit::textChanged, this, [this, sarake](const QString& teksti) { suodata(sarake, teksti); });
    connect(haku, &QLineEdit::returnPressed, ikkuna, &QWidget::close);

    ikkuna->adjustSize();
    // Oikean reunan mukaan, jottei viimeisen sarakkeen suodatin mene ikkunan ulkopuolelle
    ikkuna->move(viewport()->mapToGlobal(QPoint(qMax(0, painike(sarake).right() - ikkuna->width()), viewport()->height())));
    ikkuna->show();
    haku->setFocus();
}

void SuodatinOtsikko::suodata(int sarake, const QString& teksti)
{
    proxy_->suodataSarake(sarake, teksti);
    viewport()->update();
    emit suodatinMuuttui();
}
