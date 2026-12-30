#include "CosCumparaturi.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <numeric>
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

bool CosCumparaturi::contineMedicament(const Medicament& med) const {
    return std::any_of(produse.begin(), produse.end(), [&med](const ItemCos& item) {
        return item.medicament == med;
    });
}

bool CosCumparaturi::areProduseCuReteta() const {
    return std::any_of(produse.begin(), produse.end(), [](const ItemCos& item) {
        return item.medicament.getNecesitaRetetaMedicala();
    });
}

const std::vector<ItemCos>& CosCumparaturi::getProduse() const { return produse; }

double CosCumparaturi::calculeazaTotalBrut() const {
    const double total = std::accumulate(produse.begin(), produse.end(), 0.0,
                                         [](double suma, const ItemCos& item) {
                                             return suma + item.medicament.getPret() * item.cantitate;
                                         });
    return std::round(total * 100.0) / 100.0;
}

double CosCumparaturi::calculeazaTotalFinal(bool esteAsiguratCnas, double reducereFidelitate) const {
    const double total = std::accumulate(produse.begin(), produse.end(), 0.0,
                                         [esteAsiguratCnas, reducereFidelitate](double suma, const ItemCos& item) {
                                             return suma + item.medicament.calculeazaPretFinal(
                                                               esteAsiguratCnas, reducereFidelitate) *
                                                               item.cantitate;
                                         });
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