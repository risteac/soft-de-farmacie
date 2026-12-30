#include "Lot.hpp"
#include "Exceptii.hpp"

Lot::Lot(const std::string& numarLot, int cantitate, std::chrono::year_month_day dataExpirare,
         const Medicament& medicament, bool retras)
    : numarLot(numarLot),
      cantitate(cantitate),
      dataExpirare(dataExpirare),
      medicament(medicament),
      retras(retras) {
    if (numarLot.empty()) {
        throw EroareValidareDate("Numarul lotului nu poate fi gol!");
    }
    if (cantitate < 0) {
        throw EroareValidareDate("Cantitatea trebuie sa fie pozitiva sau zero!");
    }
}

void Lot::adaugaStoc(int cantitateAdaugata) {
    if (cantitateAdaugata <= 0) {
        throw EroareValidareDate("Cantitatea adaugata trebuie sa fie strict pozitiva!");
    }
    cantitate += cantitateAdaugata;
}

void Lot::retrageStoc(int cantitateRetrasa) {
    if (cantitateRetrasa <= 0) {
        throw EroareValidareDate("Cantitatea retrasa trebuie sa fie strict pozitiva!");
    }
    if (cantitateRetrasa > cantitate) {
        throw EroareStoc("Stoc insuficient in lotul " + numarLot + "!");
    }
    cantitate -= cantitateRetrasa;
}

void Lot::retrageLot() {
    retras = true;
}

bool Lot::esteStocEpuizat() const {
    return cantitate == 0;
}

bool Lot::esteExpirat(const std::chrono::year_month_day& dataCurenta) const {
    return dataExpirare < dataCurenta;
}

bool Lot::expiraInUrmatoarele(int zile, const std::chrono::year_month_day& dataCurenta) const {
    if (zile < 0) {
        throw EroareValidareDate("Numarul de zile trebuie sa fie pozitiv!");
    }
    const std::chrono::sys_days azi{dataCurenta};
    const std::chrono::sys_days limita = azi + std::chrono::days{zile};
    const std::chrono::sys_days expirare{dataExpirare};
    return expirare >= azi && expirare <= limita;
}

bool Lot::poateFiVandut(const std::chrono::year_month_day& dataCurenta) const {
    return !esteExpirat(dataCurenta) && !retras && cantitate > 0;
}

bool Lot::esteDisponibil(int cantitateCeruta, const std::chrono::year_month_day& dataCurenta) const {
    if (cantitateCeruta <= 0) {
        throw EroareValidareDate("Cantitatea verificata trebuie sa fie strict pozitiva!");
    }
    return poateFiVandut(dataCurenta) && (cantitate >= cantitateCeruta);
}

const std::string& Lot::getNumarLot() const { return numarLot; }
int Lot::getCantitate() const { return cantitate; }
std::chrono::year_month_day Lot::getDataExpirare() const { return dataExpirare; }
const Medicament& Lot::getMedicament() const { return medicament; }
bool Lot::esteRetras() const { return retras; }

bool Lot::operator==(const Lot& l2) const {
    return numarLot == l2.numarLot;
}

std::ostream& operator<<(std::ostream& os, const Lot& l) {
    os << "Lot #" << l.numarLot << " | " << l.medicament.getNume()
       << " (" << tipMedicamentToString(l.medicament.getTipMedicament()) << ")"
       << " | Cantitate: " << l.cantitate
       << " | Expira: " << formatData(l.dataExpirare)
       << " | Status: " << (l.retras ? "RETRAS" : (l.esteExpirat() ? "EXPIRAT" : "Activ"));
    return os;
}