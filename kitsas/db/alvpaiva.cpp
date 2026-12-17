/*
   Copyright (C) 2017 Arto Hyvättinen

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
#include "alvpaiva.h"

#include <QtGlobal>

int yleinenAlv(const QDate& pvm)
{
    if (pvm >= QDate(2024, 9, 1))
        return 2550;
    else
        return 2400;
}

int keskimainenAlv(const QDate& pvm)
{
    if (pvm >= QDate(2026, 1, 1))
        return 1350;
    else
        return 1400;
}

double alvProsenttiPaivalle(double tilinProssa, const QDate& pvm)
{
    // Vertaa sadasosiin (24.00 → 2400), jotta 13.5 ei tulkitu 14:ksi.
    const int sadasosat = qRound(tilinProssa * 100);
    if (sadasosat == 2400)
        return yleinenAlv(pvm) / 100.0;
    if (sadasosat == 1400)
        return keskimainenAlv(pvm) / 100.0;
    return tilinProssa;
}
