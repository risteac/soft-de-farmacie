#pragma once

#include "Angajat.hpp"

#include <memory>
#include <ostream>
#include <string>

class Logistician : public Angajat {
private:
    int loturiProcesate;
    double bonusPerLot;

protected:
    void afiseaza(std::ostream& os) const override;
    std::string serializareDateSpecifice() const override;

public:
    Logistician(std::string idAngajat, std::string nume, double salariuBaza,
                int loturiProcesate = 0, double bonusPerLot = 25.0);

    std::unique_ptr<Angajat> clone() const override;
    double calculeazaSalariu() const override;
    bool poateProcesaVanzare(bool necesitaReteta) const override;
    bool poateGestionaStoc() const override;
    void inregistreazaActivitate() override;
    std::string getRol() const override;

    int getLoturiProcesate() const;
};