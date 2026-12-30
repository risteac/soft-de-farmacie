#pragma once

#include "Medicament.hpp"

#include <ostream>
#include <vector>

struct ItemCos {
    Medicament medicament;
    int cantitate = 0;

    friend std::ostream& operator<<(std::ostream& os, const ItemCos& item);
};

class CosCumparaturi {
private:
    std::vector<ItemCos> produse;

public:
    CosCumparaturi() = default;
    explicit CosCumparaturi(std::vector<ItemCos> produse);

    bool esteGol() const;
    bool contineMedicament(const Medicament& med) const;
    bool areProduseCuReteta() const;
    const std::vector<ItemCos>& getProduse() const;

    double calculeazaTotalBrut() const;
    double calculeazaTotalFinal(bool esteAsiguratCnas, double reducereFidelitate = 0.0) const;

    friend std::ostream& operator<<(std::ostream& os, const CosCumparaturi& cos);
};