#pragma once

#include "Medicament.hpp"
#include "Utils.hpp"

#include <chrono>
#include <ostream>
#include <string>

class Lot {
private:
    std::string numarLot;
    int cantitate;
    std::chrono::year_month_day dataExpirare;
    Medicament medicament;
    bool retras;

public:
    Lot(const std::string& numarLot, int cantitate, std::chrono::year_month_day dataExpirare,
        const Medicament& medicament, bool retras = false);

    void adaugaStoc(int cantitateAdaugata);
    void retrageStoc(int cantitateRetrasa);
    void retrageLot();

    bool esteStocEpuizat() const;
    bool esteExpirat(const std::chrono::year_month_day& dataCurenta = dataCurentaSistema()) const;
    bool expiraInUrmatoarele(int zile,
                             const std::chrono::year_month_day& dataCurenta = dataCurentaSistema()) const;
    bool poateFiVandut(const std::chrono::year_month_day& dataCurenta = dataCurentaSistema()) const;
    bool esteDisponibil(int cantitateCeruta,
                        const std::chrono::year_month_day& dataCurenta = dataCurentaSistema()) const;

    const std::string& getNumarLot() const;
    int getCantitate() const;
    std::chrono::year_month_day getDataExpirare() const;
    const Medicament& getMedicament() const;
    bool esteRetras() const;

    bool operator==(const Lot& l2) const;
    friend std::ostream& operator<<(std::ostream& os, const Lot& l);
};