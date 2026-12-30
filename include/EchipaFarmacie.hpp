#pragma once

#include "Angajat.hpp"
#include "BazaDateSQLite.hpp"

#include <memory>
#include <ostream>
#include <string>
#include <vector>

class EchipaFarmacie {
private:
    BazaDateSQLite* db = nullptr;
    std::vector<std::unique_ptr<Angajat>> angajati;
    std::string idAngajatLogat;

    void incarcaDinDB();
    void salveazaInDB(const Angajat& a) const;
    Angajat* cautaDupaId(const std::string& id);
    const Angajat* cautaDupaId(const std::string& id) const;

public:
    explicit EchipaFarmacie(BazaDateSQLite& db);
    EchipaFarmacie(const EchipaFarmacie& other);
    EchipaFarmacie(EchipaFarmacie&& other) noexcept = default;
    EchipaFarmacie& operator=(EchipaFarmacie other) noexcept;
    ~EchipaFarmacie() = default;

    friend void swap(EchipaFarmacie& a, EchipaFarmacie& b) noexcept;

    void adaugaAngajat(std::unique_ptr<Angajat> angajat);
    void autentifica(const std::string& id);
    void deconecteaza();

    void verificaPermisiuneVanzare(bool necesitaReteta) const;
    void verificaPermisiuneStoc() const;

    void inregistreazaRetetaLaAngajatActiv();
    bool inregistreazaLotLaAngajatActiv();
    void inregistreazaActivitateAngajat(const std::string& id);

    double totalFondSalarii() const;
    void afiseazaRaportSpecializat(std::ostream& os) const;

    friend std::ostream& operator<<(std::ostream& os, const EchipaFarmacie& e);
};