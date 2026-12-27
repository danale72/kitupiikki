/*
   Copyright (C) 2026 Alexei Danilov

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
*/

#include "sarakesuodatinproxy.h"

void SarakeSuodatinProxy::suodataSarake(int sarake, const QString& teksti)
{
    const QString haku = teksti.trimmed();
    if (haku == sarakkeenSuodatin(sarake))
        return;
    if (haku.isEmpty())
        sarakkeet_.remove(sarake);
    else
        sarakkeet_.insert(sarake, haku);
    invalidateFilter();
}

void SarakeSuodatinProxy::tyhjennaSarakkeet()
{
    if (sarakkeet_.isEmpty())
        return;
    sarakkeet_.clear();
    invalidateFilter();
}

bool SarakeSuodatinProxy::sarakkeetTasmaavat(int rivi) const
{
    for (auto it = sarakkeet_.cbegin(); it != sarakkeet_.cend(); ++it) {
        const QString teksti = sourceModel()->index(rivi, it.key()).data(Qt::DisplayRole).toString();
        if (!teksti.contains(it.value(), Qt::CaseInsensitive))
            return false;
    }
    return true;
}
