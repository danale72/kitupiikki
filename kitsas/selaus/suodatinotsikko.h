/*
   Copyright (C) 2026 Alexei Danilov

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
*/

#ifndef SUODATINOTSIKKO_H
#define SUODATINOTSIKKO_H

#include <QHeaderView>
#include <QList>

class SarakeSuodatinProxy;

/**
 * @brief Taulukon otsikko, jonka sarakkeissa on suodatuspainike
 */
class SuodatinOtsikko : public QHeaderView {
    Q_OBJECT
public:
    explicit SuodatinOtsikko(QWidget* parent = nullptr);

    /** Asettaa näkyvän mallin ja sen sarakkeet, joita voi suodattaa */
    void asetaSuodatin(SarakeSuodatinProxy* proxy, const QList<int>& sarakkeet);

    /** Suodatuspainikkeen alue, tyhjä jos saraketta ei voi suodattaa */
    QRect painike(int sarake) const;

signals:
    void suodatinMuuttui();

protected:
    void paintSection(QPainter* painter, const QRect& rect, int logicalIndex) const override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    bool viewportEvent(QEvent* event) override;

private:
    int painikeKohdassa(const QPoint& kohta) const;
    void avaaSuodatin(int sarake);
    void suodata(int sarake, const QString& teksti);

    SarakeSuodatinProxy* proxy_ = nullptr;
    QList<int> sarakkeet_;
    int painettu_ = -1;
};

#endif // SUODATINOTSIKKO_H
