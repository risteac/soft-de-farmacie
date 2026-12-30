#include "Medicament.hpp"
#include "Exceptii.hpp"
#include "Utils.hpp"

#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>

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
        const std::string s = toUpper(citesteLinie(prompt));
        try {
            std::size_t idx = 0;
            const int cod = std::stoi(s, &idx);
            if (idx == s.size() &&
                cod >= static_cast<int>(TipMedicament::COMPRIMATE) &&
                cod <= static_cast<int>(TipMedicament::OVUL)) {
                return static_cast<TipMedicament>(cod);
            }
        } catch (...) {
        }

        for (int i = static_cast<int>(TipMedicament::COMPRIMATE);
             i <= static_cast<int>(TipMedicament::OVUL); ++i) {
            const TipMedicament candidat = static_cast<TipMedicament>(i);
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
        throw EroareValidareDate("Tip de medicament invalid!");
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
        throw EroareValidareDate("Pretul nu poate fi o valoare negativa!");
    }
    if (nume.empty()) {
        throw EroareValidareDate("Numele medicamentului nu poate fi gol!");
    }
    if (acoperireDeCnas < 0.0 || acoperireDeCnas > 100.0) {
        throw EroareValidareDate("Acoperirea CNAS trebuie sa fie intre 0% si 100%!");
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

void Medicament::aplicaReducere(double reducere) {
    if (!(reducere >= 0.0 && reducere <= 100.0)) {
        throw EroareValidareDate("Reducerea trebuie sa fie intre 0% si 100%!");
    }
    pret = std::round(pret * (1.0 - reducere / 100.0) * 100.0) / 100.0;
}

void Medicament::aplicaAcoperireCnas() {
    pret *= (1.0 - acoperireDeCnas / 100.0);
}

double Medicament::calculeazaPretFinal(bool esteAsiguratCnas, double reducereProcent) const {
    Medicament copie(*this);
    if (esteAsiguratCnas && acoperireDeCnas > 0.0) {
        copie.aplicaAcoperireCnas();
    }
    copie.aplicaReducere(reducereProcent);
    return copie.pret;
}

bool Medicament::operator==(const Medicament& m) const {
    return nume == m.nume && tip == m.tip;
}

std::ostream& operator<<(std::ostream& os, const Medicament& m) {
    os << m.nume << " [" << tipMedicamentToString(m.tip) << "] | "
       << std::fixed << std::setprecision(2) << m.pret << " RON"
       << " | CNAS: " << m.acoperireDeCnas << "%"
       << " | Reteta: " << (m.necesitaRetetaMedicala ? "Da" : "Nu");
    return os;
}