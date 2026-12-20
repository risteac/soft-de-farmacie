#include "CosCumparaturi.hpp"

#include <cmath>
#include <iomanip>
#include <utility>

std::ostream& operator<<(std::ostream& os, const ItemCos& item) {
    os << item.medicament.getNume()
       << " (" << tipMedicamentToString(item.medicament.getTipMedicament()) << ")"
       << " x " << item.cantitate
       << " buc. @ " << std::fixed << std::setprecision(2) << item.medicament.getPret() << " RON";
    return os;
}

CosCumparaturi::CosCumparaturi(std::vector<ItemCos> produse)
    : produse(std::move(produse)) {}

bool CosCumparaturi::esteGol() const { return produse.empty(); }
const std::vector<ItemCos>& CosCumparaturi::getProduse() const { return produse; }

double CosCumparaturi::calculeazaTotalFinal(bool esteAsiguratCnas, double reducereFidelitate) const {
    double total = 0.0;
    for (const auto& item : produse) {
        total += item.medicament.calculeazaPretFinal(esteAsiguratCnas, reducereFidelitate) * item.cantitate;
    }
    return std::round(total * 100.0) / 100.0;
}

std::ostream& operator<<(std::ostream& os, const CosCumparaturi& cos) {
    if (cos.esteGol()) {
        os << "  [Cos gol]";
        return os;
    }
    for (const auto& item : cos.produse) {
        os << "  * " << item << "\n";
    }
    return os;
}