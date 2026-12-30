#pragma once

#include "BazaDateSQLite.hpp"
#include "BonFiscal.hpp"
#include "Client.hpp"
#include "EchipaFarmacie.hpp"
#include "Inventar.hpp"

#include <ostream>
#include <string>

class CasaDeMarcat {
private:
    BazaDateSQLite& db;
    std::string numeFarmacie;

public:
    CasaDeMarcat(BazaDateSQLite& db, const std::string& numeFarmacie);

    BonFiscal proceseazaVanzare(Client& client, Inventar& inventar, EchipaFarmacie& echipa);

    friend std::ostream& operator<<(std::ostream& os, const CasaDeMarcat& casa);
};