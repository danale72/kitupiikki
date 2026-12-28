/*
   Copyright (C) 2026 Alexei Danilov

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
*/

#ifndef TILISUODATUSMODEL_H
#define TILISUODATUSMODEL_H

#include <QAbstractListModel>
#include <QList>
#include <QSet>

/**
 * @brief Vientien selauksessa näytettävät tilit
 *
 * Valinta tallennetaan oletuksena ja siitä poikkeavina tileinä. Näin jakson
 * vaihtuessa mukaan tulevat uudet tilit näkyvät, jos tilejä on vain piilotettu,
 * mutta eivät näy, jos ensin on poistettu kaikki valinnat.
 */
class TiliValinta {
public:
    bool onkoValittu(int tili) const { return poikkeukset_.contains(tili) != oletus_; }
    void valitse(int tili, bool valittu);
    void valitseKaikki(bool valittu);

    bool operator==(const TiliValinta& toinen) const = default;

private:
    bool oletus_ = true;
    QSet<int> poikkeukset_;
};

/**
 * @brief Rastitettava tililuettelo, jonka ensimmäinen rivi koskee kaikkia tilejä
 */
class TiliSuodatusModel : public QAbstractListModel {
    Q_OBJECT
public:
    enum { TiliRooli = Qt::UserRole };

    explicit TiliSuodatusModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex& index, const QVariant& value, int role = Qt::EditRole) override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;

    /** Tilit, joilla on vientejä. Valinta säilyy. */
    void asetaTilit(const QList<int>& tilit);

    /** Näytetään vain yksi tili, eikä muista tileistä ole ladattu vientejä */
    void rajaaTiliin(int tili);
    /** Tili, johon ladatut viennit on rajattu, tai -1 */
    int rajattuTili() const { return rajattu_; }

    /** Rastittaa kaikki tilit ja poistaa rajauksen ilmoittamatta siitä */
    void nollaa();

    const TiliValinta& valinta() const { return valinta_; }
    bool kaikkiValittu() const;
    /** Luettelon rastitetut tilit */
    QList<int> valitut() const;
    /** Lyhyt kuvaus valinnasta */
    QString kuvaus() const;

signals:
    void valintaMuuttui();

private:
    static QString tilinNimi(int tili);

    QList<int> tilit_;
    TiliValinta valinta_;
    int rajattu_ = -1;
};

#endif // TILISUODATUSMODEL_H
