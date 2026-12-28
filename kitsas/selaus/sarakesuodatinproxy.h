/*
   Copyright (C) 2026 Alexei Danilov

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
*/

#ifndef SARAKESUODATINPROXY_H
#define SARAKESUODATINPROXY_H

#include <QMap>
#include <QSortFilterProxyModel>

/**
 * @brief Suodattaa rivejä yksittäisten sarakkeiden näkyvän tekstin perusteella
 *
 * Perivä luokka yhdistää sarakesuodattimet omiin ehtoihinsa funktiolla sarakkeetTasmaavat()
 */
class SarakeSuodatinProxy : public QSortFilterProxyModel {
    Q_OBJECT
public:
    using QSortFilterProxyModel::QSortFilterProxyModel;

    /** Näyttää vain rivit, joilla sarakkeessa on teksti. Tyhjä teksti poistaa suodattimen. */
    void suodataSarake(int sarake, const QString& teksti);
    QString sarakkeenSuodatin(int sarake) const { return sarakkeet_.value(sarake); }
    void tyhjennaSarakkeet();

protected:
    bool sarakkeetTasmaavat(int rivi) const;

private:
    QMap<int, QString> sarakkeet_;
};

#endif // SARAKESUODATINPROXY_H
