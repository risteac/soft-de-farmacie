#pragma once

#include "Medicament.hpp"

#include <chrono>
#include <cstddef>
#include <ostream>
#include <string>
#include <vector>

struct LinieBon {
    std::string numeMedicament;
    TipMedicament tip = TipMedicament::COMPRIMATE;
    int cantitate = 0;
    double pretUnitarCatalog = 0.0;
    double pretUnitarFinal = 0.0;
    double subtotal = 0.0;

    friend std::ostream& operator<<(std::ostream& os, const LinieBon& l);
};

class BonFiscal {
private:
    int numarBon;
    std::string numeClient;
    std::chrono::year_month_day dataEmitere;
    LinieBon* linii;
    std::size_t numarLinii;
    double totalBrut;
    double totalEconomisit;
    double totalDePlata;

public:
    BonFiscal(int numarBon, const std::string& numeClient, std::chrono::year_month_day dataEmitere,
              const std::vector<LinieBon>& listaLinii, double totalBrut, double totalDePlata);

    BonFiscal(const BonFiscal& other);
    BonFiscal& operator=(const BonFiscal& other);
    ~BonFiscal();

    int getNumarBon() const;
    const std::string& getNumeClient() const;
    std::size_t getNumarLinii() const;
    double getTotalDePlata() const;

    friend std::ostream& operator<<(std::ostream& os, const BonFiscal& b);
};