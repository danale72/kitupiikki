/*
   Copyright (C) 2026 Kitsas contributors

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
*/
#ifndef SELAUSPIKANAPPAIMET_H
#define SELAUSPIKANAPPAIMET_H

#include <QObject>

class QAbstractButton;
class QWidget;

/**
 * @brief Tositteiden selaaminen pilkulla (edellinen) ja pisteellä (seuraava)
 *
 * Näppäimet ovat tavallisia merkkejä, joten ne kuuluvat ensisijaisesti
 * kirjoittamiselle. Tekstikentät varaavat merkkinsä itse, mutta taulukot ja
 * valintalistat eivät: siksi merkki varataan niille täällä, kun kohdistus on
 * valintalistassa tai taulukon muokattavalla rivillä.
 */
class SelausPikanappaimet : public QObject {
    Q_OBJECT
public:
    SelausPikanappaimet(QWidget* sivu, QAbstractButton* edellinen, QAbstractButton* seuraava);

    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void lisaa(Qt::Key nappain, QAbstractButton* nappi);
    static bool kuuluuKirjoittamiselle();

    QWidget* sivu_;
};

#endif // SELAUSPIKANAPPAIMET_H
