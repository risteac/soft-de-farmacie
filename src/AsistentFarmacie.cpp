#include "AsistentFarmacie.hpp"
#include "Exceptii.hpp"
#include "Utils.hpp"

#include <iomanip>
#include <utility>

AsistentFarmacie::AsistentFarmacie(std::string idAngajat, std::string nume, double salariuBaza,
                                   int tureNoapte, double sporTuraNoapte)
    : Angajat(std::move(idAngajat), std::move(nume), salariuBaza),
      tureNoapte(tureNoapte),
      sporTuraNoapte(sporTuraNoapte) {
    if (this->tureNoapte < 0 || this->sporTuraNoapte < 0.0) {
        throw EroareValidareDate("Turele de noapte si sporul aferent trebuie sa fie >= 0!");
    }
}

void AsistentFarmacie::afiseaza(std::ostream& os) const {
    Angajat::afiseaza(os);
    os << " | Ture noapte: " << tureNoapte
       << " (@ " << std::fixed << std::setprecision(2) << sporTuraNoapte << " RON)";
}

std::string AsistentFarmacie::serializareDateSpecifice() const {
    return std::to_string(tureNoapte) + "|" + std::to_string(sporTuraNoapte);
}

std::unique_ptr<Angajat> AsistentFarmacie::clone() const {
    return std::make_unique<AsistentFarmacie>(*this);
}

double AsistentFarmacie::calculeazaSalariu() const {
    return salariuBaza + tureNoapte * sporTuraNoapte;
}

bool AsistentFarmacie::poateProcesaVanzare(bool necesitaReteta) const {
    return !necesitaReteta;
}

bool AsistentFarmacie::poateGestionaStoc() const {
    return false;
}

void AsistentFarmacie::inregistreazaActivitate() {
    ++tureNoapte;
}

std::string AsistentFarmacie::getRol() const {
    return "ASISTENT_FARMACIE";
}

int AsistentFarmacie::getTureNoapte() const {
    return tureNoapte;
}

namespace {
const bool inregistratAsistent = FabricaAngajati::inregistreaza(
    "ASISTENT_FARMACIE",
    [](const std::string& id, const std::string& nume, double salariu, const std::string& extra) {
        const auto p = imparteCampuri(extra, '|');
        if (p.size() != 2) {
            throw EroareValidareDate("Date specifice invalide pentru ASISTENT_FARMACIE: " + extra);
        }
        return std::make_unique<AsistentFarmacie>(id, nume, salariu, std::stoi(p[0]), std::stod(p[1]));
    },
    []() {
        std::string id = Angajat::genereazaIdNou();
        std::string nume = citesteLinie("  Nume complet asistent: ");
        double salariu = citesteDouble(
            "  Salariu baza (minim " + std::to_string(static_cast<int>(Angajat::getSalariuMinim())) + " RON): ",
            Angajat::getSalariuMinim(), 1000000.0);
        int ture = citesteInt("  Ture de noapte efectuate deja luna aceasta: ", 0, 31);
        double spor = citesteDouble("  Spor per tura de noapte (RON): ", 0.0, 2000.0);
        return std::make_unique<AsistentFarmacie>(id, nume, salariu, ture, spor);
    });
}