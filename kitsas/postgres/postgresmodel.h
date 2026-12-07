/*
   Copyright (C) 2026 Kitsas contributors

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
*/
#ifndef POSTGRESMODEL_H
#define POSTGRESMODEL_H

#include "sql/sqlmodel.h"
#include "postgresyhteys.h"

struct PostgresAsiakas {
    QString tietokanta;
    QString nimi;
};

class PostgresModel : public SqlModel {
    Q_OBJECT
    friend class DbParityTest;

public:
    enum { AvainRooli = Qt::UserRole,
        NimiRooli = Qt::UserRole + 2 };

    explicit PostgresModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

    bool avaa(const PostgresYhteys& yhteys, bool ilmoitaVirheesta = true);
    bool testaaKirjautuminen(const PostgresYhteys& yhteys);
    /**
     * @brief Luo kaavion ja velhon alkutiedot yhtenä tapahtumana
     * @param pudotaVirheessa Pudota koko tietokanta epäonnistuessa. Vain kun
     *        kutsuja on itse juuri luonut kannan (luoTietokanta()) - käyttäjän
     *        nimeämää olemassa olevaa kantaa ei saa koskaan pudottaa.
     */
    bool uusiKirjanpito(const PostgresYhteys& yhteys, const QVariantMap& initials, bool ilmoitaVirheesta = true,
        bool pudotaVirheessa = false);
    bool tuoSqlitesta(const PostgresYhteys& yhteys, const QString& sqlitePolku, bool ilmoitaVirheesta = true);

    QList<PostgresAsiakas> listaaTietokannat(const PostgresYhteys& palvelin, bool ilmoitaVirheesta = true);
    bool luoTietokanta(const PostgresYhteys& palvelin, const QString& nimi, bool ilmoitaVirheesta = true);
    bool tietokantaOlemassa(const PostgresYhteys& palvelin, const QString& nimi, bool ilmoitaVirheesta = true);
    static bool onkoKelvollinenTietokannanNimi(const QString& nimi);

    void lataaViimeiset();
    void poistaListalta(const PostgresYhteys& yhteys);

    PostgresYhteys nykyinenYhteys() const { return nykyinen_; }
    PostgresYhteys yhteysRivilla(int rivi) const;

    void sulje() override;
    qint64 tietokannanKoko() const override;

private slots:
    void lisaaViimeisiin();

private:
    // Kannan skeeman tarkistuksen tulos: yhteyden/kyselyn epäonnistuminen on
    // pidettävä erillään "yhteys onnistui, mutta Kitsaan kaaviota ei ole"
    // -tuloksesta, koska vain jälkimmäinen on turvallista tulkita poistettavaksi
    // jäänteeksi (ks. luoTietokanta()).
    enum class Tietokantaprobe { YhteysEpaonnistui,
        EiKitsasTietokanta,
        OnKitsasTietokanta };

    bool yhdista(const PostgresYhteys& yhteys, bool ilmoitaVirheesta);
    bool onkoKaavioOlemassa();
    QSqlDatabase avaaHallinta(const PostgresYhteys& palvelin, bool ilmoitaVirheesta);
    Tietokantaprobe probaaTietokanta(const PostgresYhteys& yhteys, QString* nimi = nullptr);
    bool pudotaTietokanta(const PostgresYhteys& palvelin, const QString& nimi, bool ilmoitaVirheesta);
    bool onkoYhteysKannassa(const QString& tietokanta, QString* virhe = nullptr);

    // Varaa jaetun yhteyden kirjanpidon luonnille/tuonnille: sillä aikaa
    // yhdista() ja sulje() kieltäytyvät vaihtamasta tai sulkemasta yhteyttä.
    class KirjoitusVaraus {
    public:
        explicit KirjoitusVaraus(PostgresModel* malli)
            : malli_(malli)
        {
            malli_->kirjoitusKaynnissa_ = true;
        }
        ~KirjoitusVaraus() { malli_->kirjoitusKaynnissa_ = false; }
        KirjoitusVaraus(const KirjoitusVaraus&) = delete;
        KirjoitusVaraus& operator=(const KirjoitusVaraus&) = delete;

    private:
        PostgresModel* malli_;
    };

    bool kirjoitusKaynnissa_ = false;
    PostgresYhteys nykyinen_;
    QVariantList viimeiset_;
};

#endif // POSTGRESMODEL_H
