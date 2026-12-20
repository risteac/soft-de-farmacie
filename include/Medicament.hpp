#pragma once

#include <ostream>
#include <string>

enum class TipMedicament {
    COMPRIMATE = 0,
    TABLETE,
    CAPSULE,
    PULBERI,
    SIROP,
    SUSPENSIE,
    SOLUTIE_ORALA,
    PICATURI,
    INJECTABIL_INTRAVENOS,
    INJECTABIL_INTRAMUSCULAR,
    INJECTABIL_SUBCUTANAT,
    CREMA,
    UNGUENT,
    GEL,
    PLASTURE,
    SUPOZITOARE,
    OVUL
};

std::string tipMedicamentToString(TipMedicament tip);
TipMedicament citesteTipMedicament(const std::string& prompt);

class Medicament {
private:
    double pret;
    std::string nume;
    TipMedicament tip;
    bool necesitaRetetaMedicala;
    double acoperireDeCnas;

public:
    static TipMedicament verif(int n);

    Medicament(double pret, const std::string& nume, TipMedicament tip,
               bool necesitaRetetaMedicala = true, double acoperireDeCnas = 0.0);

    Medicament(double pret, const std::string& nume, int tip,
               bool necesitaRetetaMedicala = true, double acoperireDeCnas = 0.0);

    double getPret() const;
    const std::string& getNume() const;
    TipMedicament getTipMedicament() const;
    bool getNecesitaRetetaMedicala() const;
    double getAcoperireDeCnas() const;

    /*void aplicaReducere(double reducere) {
        if (reducere < 0.0 || reducere > 100.0) {
            throw std::invalid_argument("Reducerea trebuie sa fie intre 0% si 100%!");
        }
        pret *= (1.0 - reducere / 100.0);
    } momentan neutilizat*/

    /*void aplicaAcoperireCnas() {
        pret *= (1.0 - acoperireDeCnas / 100.0);
    } momentan neutilizat*/

    double calculeazaPretFinal(bool esteAsiguratCnas, double reducereProcent = 0.0) const;

    /*bool operator==(const Medicament& m) const {
        return nume == m.nume && tip == m.tip;
    } momentan neutilizat*/

    friend std::ostream& operator<<(std::ostream& os, const Medicament& m);
};