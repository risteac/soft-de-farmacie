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

    /*void adaugaStoc(int cantitateAdaugata) {
        if (cantitateAdaugata <= 0) {
            throw std::invalid_argument("Cantitatea adaugata trebuie sa fie strict pozitiva!");
        }
        this->cantitate += cantitateAdaugata;
    } momentan neutilizata */

    /*void retrageStoc(int cantitateRetrasa) {
        if (cantitateRetrasa <= 0) {
            throw std::invalid_argument("Cantitatea retrasa trebuie sa fie strict pozitiva!");
        }
        if (cantitateRetrasa > this->cantitate) {
            throw std::runtime_error("Stoc insuficient in lotul " + numarLot + "!");
        }
        this->cantitate -= cantitateRetrasa;
    } momentan neutilizat*/

    /*void retrageLot() { this->retras = true; }
    bool esteStocEpuizat() const { return cantitate == 0; } momentan neutilizat*/

    bool esteExpirat(const std::chrono::year_month_day& dataCurenta = dataCurentaSistema()) const;

    /*bool expiraInUrmatoarele(int zile,
                             const std::chrono::year_month_day& dataCurenta = dataCurentaSistema()) const {
        if (zile < 0) {
            throw std::invalid_argument("Numarul de zile trebuie sa fie pozitiv!");
        }
        std::chrono::sys_days azi = std::chrono::sys_days{dataCurenta};
        std::chrono::sys_days limita = azi + std::chrono::days{zile};
        std::chrono::sys_days expirare = std::chrono::sys_days{this->dataExpirare};
        return expirare >= azi && expirare <= limita;
    }momentan neutilizat */

    /*bool poateFiVandut(const std::chrono::year_month_day& dataCurenta = dataCurentaSistema()) const {
        return !esteExpirat(dataCurenta) && !retras && cantitate > 0;
    } momentan neutilizat */

    /*bool esteDisponibil(int cantitateCeruta,
                        const std::chrono::year_month_day& dataCurenta = dataCurentaSistema()) const {
        if (cantitateCeruta <= 0) {
            throw std::invalid_argument("Cantitatea verificata trebuie sa fie strict pozitiva!");
        }
        return poateFiVandut(dataCurenta) && (this->cantitate >= cantitateCeruta);
    } momentan neutilizat*/

    const std::string& getNumarLot() const;
    int getCantitate() const;
    std::chrono::year_month_day getDataExpirare() const;
    const Medicament& getMedicament() const;
    bool esteRetras() const;

    /*bool operator==(const Lot& l2) const { return numarLot == l2.numarLot; } momentan neutilizat*/

    friend std::ostream& operator<<(std::ostream& os, const Lot& l);
};