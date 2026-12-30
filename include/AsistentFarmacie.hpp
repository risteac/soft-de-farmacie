#pragma once

#include "Angajat.hpp"

#include <memory>
#include <ostream>
#include <string>

class AsistentFarmacie : public Angajat {
private:
    int tureNoapte;
    double sporTuraNoapte;

protected:
    void afiseaza(std::ostream& os) const override;
    std::string serializareDateSpecifice() const override;

public:
    AsistentFarmacie(std::string idAngajat, std::string nume, double salariuBaza,
                     int tureNoapte = 0, double sporTuraNoapte = 120.0);

    std::unique_ptr<Angajat> clone() const override;
    double calculeazaSalariu() const override;
    bool poateProcesaVanzare(bool necesitaReteta) const override;
    bool poateGestionaStoc() const override;
    void inregistreazaActivitate() override;
    std::string getRol() const override;

    int getTureNoapte() const;
};