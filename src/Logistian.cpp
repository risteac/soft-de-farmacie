#include "Logistician.hpp"
#include "Exceptii.hpp"
#include "Utils.hpp"

#include <iomanip>
#include <utility>

Logistician::Logistician(std::string idAngajat, std::string nume, double salariuBaza,
                         int loturiProcesate, double bonusPerLot)
    : Angajat(std::move(idAngajat), std::move(nume), salariuBaza),
      loturiProcesate(loturiProcesate),
      bonusPerLot(bonusPerLot) {
    if (this->loturiProcesate < 0 || this->bonusPerLot < 0.0) {
        throw EroareValidareDate("Loturile procesate si bonusul per lot trebuie sa fie >= 0!");
    }
}

void Logistician::afiseaza(std::ostream& os) const {
    Angajat::afiseaza(os);
    os << " | Loturi procesate: " << loturiProcesate
       << " (@ " << std::fixed << std::setprecision(2) << bonusPerLot << " RON)";
}

std::string Logistician::serializareDateSpecifice() const {
    return std::to_string(loturiProcesate) + "|" + std::to_string(bonusPerLot);
}

std::unique_ptr<Angajat> Logistician::clone() const {
    return std::make_unique<Logistician>(*this);
}

double Logistician::calculeazaSalariu() const {
    return salariuBaza + loturiProcesate * bonusPerLot;
}

bool Logistician::poateProcesaVanzare(bool /*necesitaReteta*/) const {
    return false;
}

bool Logistician::poateGestionaStoc() const {
    return true;
}

void Logistician::inregistreazaActivitate() {
    ++loturiProcesate;
}

std::string Logistician::getRol() const {
    return "LOGISTICIAN";
}

int Logistician::getLoturiProcesate() const {
    return loturiProcesate;
}

namespace {
const bool inregistratLogistician = FabricaAngajati::inregistreaza(
    "LOGISTICIAN",
    [](const std::string& id, const std::string& nume, double salariu, const std::string& extra) {
        const auto p = imparteCampuri(extra, '|');
        if (p.size() != 2) {
            throw EroareValidareDate("Date specifice invalide pentru LOGISTICIAN: " + extra);
        }
        return std::make_unique<Logistician>(id, nume, salariu, std::stoi(p[0]), std::stod(p[1]));
    },
    []() {
        std::string id = Angajat::genereazaIdNou();
        std::string nume = citesteLinie("  Nume complet logistician: ");
        double salariu = citesteDouble(
            "  Salariu baza (minim " + std::to_string(static_cast<int>(Angajat::getSalariuMinim())) + " RON): ",
            Angajat::getSalariuMinim(), 1000000.0);
        int loturi = citesteInt("  Loturi procesate deja luna aceasta: ", 0, 10000);
        double bonus = citesteDouble("  Bonus per lot receptionat (RON): ", 0.0, 1000.0);
        return std::make_unique<Logistician>(id, nume, salariu, loturi, bonus);
    });
}