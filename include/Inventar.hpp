#pragma once

#include "BazaDateSQLite.hpp"
#include "Lot.hpp"
#include "Medicament.hpp"
#include "Utils.hpp"

#include <chrono>
#include <ostream>
#include <string>
#include <vector>

class Inventar {
private:
    BazaDateSQLite& db;

public:
    explicit Inventar(BazaDateSQLite& db);

    void adaugaLot(const Lot& lot);
    void retrageLot(const std::string& numarLot);
    void stergeLot(const std::string& numarLot);

    int getStocDisponibil(const Medicament& med,
                          const std::chrono::year_month_day& data = dataCurentaSistema()) const;
    bool areStocDisponibil(const Medicament& med, int cantitate) const;

    std::vector<Lot> getStocuriAproapeExpirate(
        int zile,
        const std::chrono::year_month_day& data = dataCurentaSistema()) const;

    double getValoareStocDisponibil(
        const std::chrono::year_month_day& data = dataCurentaSistema()) const;

    int eliminaLoturiEpuizate();
    void consumaStoc(const Medicament& med, int cantitateCeruta);
    std::vector<Lot> getToateLoturile() const;

    friend std::ostream& operator<<(std::ostream& os, const Inventar& inv);
};