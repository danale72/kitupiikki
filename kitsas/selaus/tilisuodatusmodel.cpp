/*
   Copyright (C) 2026 Alexei Danilov

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
*/

#include "tilisuodatusmodel.h"

#include <QIcon>

#include "db/kirjanpito.h"

void TiliValinta::valitse(int tili, bool valittu)
{
    if (valittu == oletus_)
        poikkeukset_.remove(tili);
    else
        poikkeukset_.insert(tili);
}

void TiliValinta::valitseKaikki(bool valittu)
{
    oletus_ = valittu;
    poikkeukset_.clear();
}

TiliSuodatusModel::TiliSuodatusModel(QObject* parent)
    : QAbstractListModel(parent)
{
}

int TiliSuodatusModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : int(tilit_.count()) + 1;
}

QString TiliSuodatusModel::tilinNimi(int tili)
{
    return tili ? QStringLiteral("%1 %2").arg(tili).arg(kp()->tilit()->nimi(tili)) : tr("Tiliöimättä");
}

QVariant TiliSuodatusModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() > tilit_.count())
        return {};

    if (index.row() == 0) {
        if (role == Qt::DisplayRole)
            return tr("Kaikki tilit");
        if (role == Qt::CheckStateRole)
            return kaikkiValittu() ? Qt::Checked : Qt::Unchecked;
        return {};
    }

    const int tili = tilit_.at(index.row() - 1);
    switch (role) {
    case Qt::DisplayRole:
        return tilinNimi(tili);
    case Qt::CheckStateRole:
        return valinta_.onkoValittu(tili) ? Qt::Checked : Qt::Unchecked;
    case Qt::DecorationRole:
        return tili ? QVariant() : QIcon(":/pic/oranssi.png");
    case TiliRooli:
        return tili;
    default:
        return {};
    }
}

bool TiliSuodatusModel::setData(const QModelIndex& index, const QVariant& value, int role)
{
    if (!index.isValid() || index.row() > tilit_.count() || role != Qt::CheckStateRole)
        return false;

    const bool rasti = value.toInt() == Qt::Checked;
    if (index.row() == 0) {
        valinta_.valitseKaikki(rasti);
        if (rasti)
            rajattu_ = -1;
    } else {
        valinta_.valitse(tilit_.at(index.row() - 1), rasti);
        // Kun viimeinenkin tili rastitetaan, näytetään myös myöhemmin mukaan tulevat
        if (rasti && kaikkiValittu())
            valinta_.valitseKaikki(true);
    }

    emit dataChanged(this->index(0), this->index(rowCount() - 1), { Qt::CheckStateRole });
    emit valintaMuuttui();
    return true;
}

Qt::ItemFlags TiliSuodatusModel::flags(const QModelIndex& index) const
{
    return index.isValid() ? Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable : Qt::NoItemFlags;
}

void TiliSuodatusModel::asetaTilit(const QList<int>& tilit)
{
    if (tilit == tilit_)
        return;
    beginResetModel();
    tilit_ = tilit;
    endResetModel();
}

void TiliSuodatusModel::rajaaTiliin(int tili)
{
    beginResetModel();
    rajattu_ = tili;
    tilit_ = { tili };
    valinta_.valitseKaikki(false);
    valinta_.valitse(tili, true);
    endResetModel();
}

void TiliSuodatusModel::nollaa()
{
    beginResetModel();
    rajattu_ = -1;
    valinta_.valitseKaikki(true);
    endResetModel();
}

bool TiliSuodatusModel::kaikkiValittu() const
{
    if (rajattu_ > -1)
        return false;
    if (tilit_.isEmpty())
        return valinta_ == TiliValinta();
    return valitut().count() == tilit_.count();
}

QList<int> TiliSuodatusModel::valitut() const
{
    QList<int> lista;
    for (const int tili : tilit_) {
        if (valinta_.onkoValittu(tili))
            lista.append(tili);
    }
    return lista;
}

QString TiliSuodatusModel::kuvaus() const
{
    if (kaikkiValittu())
        return tr("Kaikki tilit");
    const QList<int> lista = valitut();
    if (lista.count() == 1)
        return tilinNimi(lista.first());
    return tr("%1/%2 tiliä").arg(lista.count()).arg(tilit_.count());
}
