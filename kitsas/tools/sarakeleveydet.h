/*
   Copyright (C) 2026 Alexei Danilov

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
*/

#ifndef SARAKELEVEYDET_H
#define SARAKELEVEYDET_H

#include <QList>

class QHeaderView;
class QTableView;

/**
 * @brief Taulukon sarakkeiden sovittaminen näkymän leveyteen
 */
namespace SarakeLeveydet {

/**
 * @brief Sarakkeiden nykyiset leveydet sarakkeen (loogisen) indeksin mukaan
 *
 * Piilotetun sarakkeen leveys on 0
 */
QList<int> leveydet(const QHeaderView* otsikko);

/**
 * @brief Skaalaa näkyvät sarakkeet niin, että ne täyttävät näkymän leveyden
 * @param nakyma Taulukko, jonka viimeinen sarake venyy
 * @param leveydet Leveydet, joiden suhteet säilytetään
 *
 * Sarake ei kapene otsikon vähimmäisleveyttä pienemmäksi. Venyvän sarakkeen
 * leveys on voinut litistyä kapeassa ikkunassa, joten sille varataan vähintään
 * oletusleveyden osuus.
 */
void sovita(QTableView* nakyma, const QList<int>& leveydet);

}

#endif // SARAKELEVEYDET_H
