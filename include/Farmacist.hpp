#pragma once

#include "Angajat.hpp"

#include <memory>
#include <ostream>
#include <string>

class Farmacist : public Angajat {
private:
    std::string codColegiu;
    int nrReteteValidate;
    double sporPerReteta;

protected:
    void afiseaza(std::ostream& os) const override;
    std::string serializareDateSpecifice() const override;

public:
    Farmacist(std::string idAngajat, std::string nume, double salariuBaza,
              std::string codColegiu, int nrReteteValidate = 0, double sporPerReteta = 15.0);

    std::unique_ptr<Angajat> clone() const override;
    double calculeazaSalariu() const override;
    bool poateProcesaVanzare(bool necesitaReteta) const override;
    bool poateGestionaStoc() const override;
    void inregistreazaActivitate() override;
    std::string getRol() const override;

    void inregistreazaRetetaValidata();
    std::string descrieAviz() const;
};