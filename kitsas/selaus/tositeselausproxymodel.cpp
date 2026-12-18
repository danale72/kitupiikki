/*
   Copyright (C) 2019 Arto Hyvättinen

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program. If not, see <http://www.gnu.org/licenses/>.
*/
#include "tositeselausproxymodel.h"

TositeSelausProxyModel::TositeSelausProxyModel(TositeSelausModel* model, QObject* parent)
    : QSortFilterProxyModel(parent)
    , model_(model)
{
    setSourceModel(model);
    setSortCaseSensitivity(Qt::CaseInsensitive);
    setSortRole(Qt::EditRole);
}

void TositeSelausProxyModel::etsi(const QString& teksti)
{
    if (teksti != etsiSuodatus_) {
        beginFilterChange();
        etsiSuodatus_ = teksti;
        endFilterChange();
    }
}

void TositeSelausProxyModel::suodataTositetyyppi(int tyyppi)
{
    if (tyyppi != tyyppiSuodatus_) {
        beginFilterChange();
        tyyppiSuodatus_ = tyyppi;
        sarjaSuodatus_.clear();
        endFilterChange();
    } else if (tyyppi == -1 && !sarjaSuodatus_.isEmpty()) {
        beginFilterChange();
        sarjaSuodatus_.clear();
        endFilterChange();
    }
}

void TositeSelausProxyModel::suodataTositesarja(const QString& sarja)
{
    if (sarja != sarjaSuodatus_) {
        beginFilterChange();
        sarjaSuodatus_ = sarja;
        tyyppiSuodatus_ = -1;
        endFilterChange();
    }
}

void TositeSelausProxyModel::suodataHuomio(bool onko)
{
    beginFilterChange();
    huomioSuodatus_ = onko;
    endFilterChange();
}

bool TositeSelausProxyModel::filterAcceptsRow(int source_row, const QModelIndex& /*source_parent */) const
{
    if (tyyppiSuodatus_ > -1) {
        if (model_->tyyppi(source_row) != tyyppiSuodatus_)
            return false;
    }
    if (!sarjaSuodatus_.isEmpty()) {
        if (model_->sarja(source_row) != sarjaSuodatus_)
            return false;
    }
    if (!etsiSuodatus_.isEmpty()) {
        if (!model_->etsiTeksti(source_row).contains(etsiSuodatus_, Qt::CaseInsensitive))
            return false;
    }
    if (huomioSuodatus_ && !model_->huomio(source_row))
        return false;

    return true;
}
