#include "Lot.hpp"

#include <stdexcept>

Lot::Lot(const std::string& numarLot, int cantitate, std::chrono::year_month_day dataExpirare,
         const Medicament& medicament, bool retras)
    : numarLot(numarLot),
      cantitate(cantitate),
      dataExpirare(dataExpirare),
      medicament(medicament),
      retras(retras) {
    if (numarLot.empty()) {
        throw std::invalid_argument("Numarul lotului nu poate fi gol!");
    }
    if (cantitate < 0) {
        throw std::invalid_argument("Cantitatea trebuie sa fie pozitiva sau zero!");
    }
}

bool Lot::esteExpirat(const std::chrono::year_month_day& dataCurenta) const {
    return this->dataExpirare < dataCurenta;
}

const std::string& Lot::getNumarLot() const { return numarLot; }
int Lot::getCantitate() const { return cantitate; }
std::chrono::year_month_day Lot::getDataExpirare() const { return dataExpirare; }
const Medicament& Lot::getMedicament() const { return medicament; }
bool Lot::esteRetras() const { return retras; }

std::ostream& operator<<(std::ostream& os, const Lot& l) {
    os << "Lot #" << l.numarLot << " | " << l.medicament.getNume()
       << " (" << tipMedicamentToString(l.medicament.getTipMedicament()) << ")"
       << " | Cantitate: " << l.cantitate
       << " | Expira: " << formatData(l.dataExpirare)
       << " | Status: " << (l.retras ? "RETRAS" : (l.esteExpirat() ? "EXPIRAT" : "Activ"));
    return os;
}