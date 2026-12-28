/*
   Copyright (C) 2026 Alexei Danilov

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
*/

#include "sarakeleveydet.h"

#include <QHeaderView>
#include <QTableView>

QList<int> SarakeLeveydet::leveydet(const QHeaderView* otsikko)
{
    QList<int> lista;
    lista.reserve(otsikko->count());
    for (int i = 0; i < otsikko->count(); i++)
        lista.append(otsikko->sectionSize(i));
    return lista;
}

void SarakeLeveydet::sovita(QTableView* nakyma, const QList<int>& leveydet)
{
    QHeaderView* otsikko = nakyma->horizontalHeader();
    const int vahintaan = otsikko->minimumSectionSize();

    struct Sarake {
        int indeksi;
        qint64 paino;
        int leveys;
    };
    QList<Sarake> sarakkeet;

    for (int i = 0; i < otsikko->count(); i++) {
        const int indeksi = otsikko->logicalIndex(i);
        if (otsikko->isSectionHidden(indeksi))
            continue;
        const int leveys = leveydet.value(indeksi);
        sarakkeet.append({ indeksi, leveys > 0 ? leveys : otsikko->defaultSectionSize(), 0 });
    }
    if (sarakkeet.isEmpty())
        return;
    sarakkeet.last().paino = qMax<qint64>(sarakkeet.last().paino, otsikko->defaultSectionSize());

    // Vähimmäisleveyteen jäävät sarakkeet lukitaan, ja muut jakavat lopun tilan
    bool lukittiin = true;
    while (lukittiin) {
        lukittiin = false;
        qint64 tila = nakyma->viewport()->width();
        qint64 painot = 0;
        for (const Sarake& sarake : std::as_const(sarakkeet)) {
            tila -= sarake.leveys;
            if (!sarake.leveys)
                painot += sarake.paino;
        }
        for (Sarake& sarake : sarakkeet) {
            if (!sarake.leveys && sarake.paino * tila < vahintaan * painot) {
                sarake.leveys = vahintaan;
                lukittiin = true;
            }
        }
        if (!lukittiin) {
            for (Sarake& sarake : sarakkeet) {
                if (!sarake.leveys)
                    sarake.leveys = int(sarake.paino * tila / painot);
            }
        }
    }

    // Viimeinen sarake venyy itsestään jäljelle jäävään tilaan
    sarakkeet.removeLast();
    for (const Sarake& sarake : std::as_const(sarakkeet))
        otsikko->resizeSection(sarake.indeksi, sarake.leveys);
}
