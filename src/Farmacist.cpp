#include "Farmacist.hpp"
#include "Exceptii.hpp"
#include "Utils.hpp"

#include <iomanip>
#include <utility>

Farmacist::Farmacist(std::string idAngajat, std::string nume, double salariuBaza,
                     std::string codColegiu, int nrReteteValidate, double sporPerReteta)
    : Angajat(std::move(idAngajat), std::move(nume), salariuBaza),
      codColegiu(std::move(codColegiu)),
      nrReteteValidate(nrReteteValidate),
      sporPerReteta(sporPerReteta) {
    if (this->codColegiu.empty() || this->codColegiu.find('|') != std::string::npos) {
        throw EroareValidareDate("Codul Colegiului Farmacistilor este invalid!");
    }
    if (this->nrReteteValidate < 0 || this->sporPerReteta < 0.0) {
        throw EroareValidareDate("Numarul de retete si sporul per reteta trebuie sa fie >= 0!");
    }
}

void Farmacist::afiseaza(std::ostream& os) const {
    Angajat::afiseaza(os);
    os << " | Aviz: " << codColegiu
       << " | Retete validate: " << nrReteteValidate
       << " (@ " << std::fixed << std::setprecision(2) << sporPerReteta << " RON)";
}

std::string Farmacist::serializareDateSpecifice() const {
    return codColegiu + "|" + std::to_string(nrReteteValidate) + "|" + std::to_string(sporPerReteta);
}

std::unique_ptr<Angajat> Farmacist::clone() const {
    return std::make_unique<Farmacist>(*this);
}

double Farmacist::calculeazaSalariu() const {
    return salariuBaza + nrReteteValidate * sporPerReteta;
}

bool Farmacist::poateProcesaVanzare(bool /*necesitaReteta*/) const {
    return true;
}

bool Farmacist::poateGestionaStoc() const {
    return true;
}

void Farmacist::inregistreazaActivitate() {
    inregistreazaRetetaValidata();
}

std::string Farmacist::getRol() const {
    return "FARMACIST";
}

void Farmacist::inregistreazaRetetaValidata() {
    ++nrReteteValidate;
}

std::string Farmacist::descrieAviz() const {
    return nume + " -> aviz Colegiu #" + codColegiu + " (" + std::to_string(nrReteteValidate) + " retete validate)";
}

namespace {
const bool inregistratFarmacist = FabricaAngajati::inregistreaza(
    "FARMACIST",
    [](const std::string& id, const std::string& nume, double salariu, const std::string& extra) {
        const auto p = imparteCampuri(extra, '|');
        if (p.size() != 3) {
            throw EroareValidareDate("Date specifice invalide pentru FARMACIST: " + extra);
        }
        return std::make_unique<Farmacist>(id, nume, salariu, p[0], std::stoi(p[1]), std::stod(p[2]));
    },
    []() {
        std::string id = Angajat::genereazaIdNou();
        std::string nume = citesteLinie("  Nume complet farmacist: ");
        double salariu = citesteDouble(
            "  Salariu baza (minim " + std::to_string(static_cast<int>(Angajat::getSalariuMinim())) + " RON): ",
            Angajat::getSalariuMinim(), 1000000.0);
        std::string aviz = citesteLinie("  Cod aviz Colegiul Farmacistilor: ");
        double spor = citesteDouble("  Spor per reteta validata (RON): ", 0.0, 1000.0);
        return std::make_unique<Farmacist>(id, nume, salariu, aviz, 0, spor);
    });
}