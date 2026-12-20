#pragma once

#include "Medicament.hpp"

#include <ostream>
#include <vector>

struct ItemCos {
    Medicament medicament;
    int cantitate = 0;

    friend std::ostream& operator<<(std::ostream& os, const ItemCos& item);
};

// TODO: are sens o implementare cu sqlite3 a cosului de cumparaturi? sau e overkill? e mai mult helper.
class CosCumparaturi {
private:
    std::vector<ItemCos> produse;

public:
    CosCumparaturi() = default;
    explicit CosCumparaturi(std::vector<ItemCos> produse);

    bool esteGol() const;
    const std::vector<ItemCos>& getProduse() const;

    /*double calculeazaTotalBrut() const {
        double total = 0.0;
        for (const auto& item : produse) total += item.medicament.getPret() * item.cantitate;
        return total;
    } momentan neutilizat */

    double calculeazaTotalFinal(bool esteAsiguratCnas, double reducereFidelitate = 0.0) const;

    friend std::ostream& operator<<(std::ostream& os, const CosCumparaturi& cos);
};