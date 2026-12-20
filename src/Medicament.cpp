#include "Medicament.hpp"
#include "Utils.hpp"

#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <stdexcept>

std::string tipMedicamentToString(TipMedicament tip) {
    switch (tip) {
        case TipMedicament::COMPRIMATE: return "COMPRIMATE";
        case TipMedicament::TABLETE: return "TABLETE";
        case TipMedicament::CAPSULE: return "CAPSULE";
        case TipMedicament::PULBERI: return "PULBERI";
        case TipMedicament::SIROP: return "SIROP";
        case TipMedicament::SUSPENSIE: return "SUSPENSIE";
        case TipMedicament::SOLUTIE_ORALA: return "SOLUTIE_ORALA";
        case TipMedicament::PICATURI: return "PICATURI";
        case TipMedicament::INJECTABIL_INTRAVENOS: return "INJECTABIL_INTRAVENOS";
        case TipMedicament::INJECTABIL_INTRAMUSCULAR: return "INJECTABIL_INTRAMUSCULAR";
        case TipMedicament::INJECTABIL_SUBCUTANAT: return "INJECTABIL_SUBCUTANAT";
        case TipMedicament::CREMA: return "CREMA";
        case TipMedicament::UNGUENT: return "UNGUENT";
        case TipMedicament::GEL: return "GEL";
        case TipMedicament::PLASTURE: return "PLASTURE";
        case TipMedicament::SUPOZITOARE: return "SUPOZITOARE";
        case TipMedicament::OVUL: return "OVUL";
        default: return "NECUNOSCUT";
    }
}

TipMedicament citesteTipMedicament(const std::string& prompt) {
    while (true) {
        std::string s = toUpper(citesteLinie(prompt));
        try {
            std::size_t idx = 0;
            int cod = std::stoi(s, &idx);
            if (idx == s.size() &&
                cod >= static_cast<int>(TipMedicament::COMPRIMATE) &&
                cod <= static_cast<int>(TipMedicament::OVUL)) {
                return static_cast<TipMedicament>(cod);
            }
        } catch (...) {
            // Poate fi introdus sub forma de text (ex: "COMPRIMATE", "SIROP")
        }

        for (int i = static_cast<int>(TipMedicament::COMPRIMATE);
             i <= static_cast<int>(TipMedicament::OVUL); ++i) {
            TipMedicament candidat = static_cast<TipMedicament>(i);
            if (s == tipMedicamentToString(candidat)) {
                return candidat;
            }
        }
        std::cout << "  [!] Tip invalid. Introdu un cod (0-16) sau numele tipului (ex: COMPRIMATE, SIROP).\n";
    }
}

TipMedicament Medicament::verif(int n) {
    if (static_cast<int>(TipMedicament::COMPRIMATE) > n ||
        static_cast<int>(TipMedicament::OVUL) < n) {
        throw std::out_of_range("Tip de medicament invalid!");
    }
    return static_cast<TipMedicament>(n);
}

Medicament::Medicament(double pret, const std::string& nume, TipMedicament tip,
                       bool necesitaRetetaMedicala, double acoperireDeCnas)
    : pret(pret),
      nume(nume),
      tip(tip),
      necesitaRetetaMedicala(necesitaRetetaMedicala),
      acoperireDeCnas(acoperireDeCnas) {
    if (pret < 0.0) {
        throw std::invalid_argument("Pretul nu poate fi o valoare negativa!");
    }
    if (nume.empty()) {
        throw std::invalid_argument("Numele medicamentului nu poate fi gol!");
    }
    if (acoperireDeCnas < 0.0 || acoperireDeCnas > 100.0) {
        throw std::invalid_argument("Acoperirea CNAS trebuie sa fie intre 0% si 100%!");
    }
}

Medicament::Medicament(double pret, const std::string& nume, int tip,
                       bool necesitaRetetaMedicala, double acoperireDeCnas)
    : Medicament(pret, nume, verif(tip), necesitaRetetaMedicala, acoperireDeCnas) {}

double Medicament::getPret() const { return pret; }
const std::string& Medicament::getNume() const { return nume; }
TipMedicament Medicament::getTipMedicament() const { return tip; }
bool Medicament::getNecesitaRetetaMedicala() const { return necesitaRetetaMedicala; }
double Medicament::getAcoperireDeCnas() const { return acoperireDeCnas; }

double Medicament::calculeazaPretFinal(bool esteAsiguratCnas, double reducereProcent) const {
    if (reducereProcent < 0.0 || reducereProcent > 100.0) {
        throw std::invalid_argument("Reducerea trebuie sa fie intre 0% si 100%!");
    }
    double pretFinal = pret;
    if (esteAsiguratCnas && acoperireDeCnas > 0.0) {
        pretFinal *= (1.0 - acoperireDeCnas / 100.0);
    }
    if (reducereProcent > 0.0) {
        pretFinal *= (1.0 - reducereProcent / 100.0);
    }
    return std::round(pretFinal * 100.0) / 100.0;
}

std::ostream& operator<<(std::ostream& os, const Medicament& m) {
    os << m.nume << " [" << tipMedicamentToString(m.tip) << "] | "
       << std::fixed << std::setprecision(2) << m.pret << " RON"
       << " | CNAS: " << m.acoperireDeCnas << "%"
       << " | Reteta: " << (m.necesitaRetetaMedicala ? "Da" : "Nu");
    return os;
}