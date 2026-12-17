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
#ifndef ALVPAIVA_H
#define ALVPAIVA_H

#include <QDate>

int yleinenAlv(const QDate& pvm);
int keskimainenAlv(const QDate& pvm);

/** Tilin/tuotteen alv-kanta prosenttiyksikköinä; 24 ja 14 päivitetään päivämäärän mukaiseksi. */
double alvProsenttiPaivalle(double tilinProssa, const QDate& pvm);

#endif // ALVPAIVA_H
