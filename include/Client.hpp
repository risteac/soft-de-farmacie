#pragma once

#include "BazaDateSQLite.hpp"
#include "CosCumparaturi.hpp"
#include "Medicament.hpp"

#include <ostream>
#include <string>
#include <vector>

class Client {
private:
    BazaDateSQLite& db;
    std::string idClient;
    std::string nume;
    bool esteAsiguratCnas;
    bool areRetetaValida;
    double reducereFidelitate;
    double buget;

    Client(BazaDateSQLite& db, std::string idClient, std::string nume,
           bool esteAsiguratCnas, bool areRetetaValida, double reducereFidelitate, double buget);

    void salveazaInDB();

public:
    Client(BazaDateSQLite& db, const std::string& idClient, const std::string& nume, double buget,
           bool esteAsiguratCnas = true, bool areRetetaValida = false, double reducereFidelitate = 0.0);

    static Client incarcaDinDB(BazaDateSQLite& db, const std::string& idClient);
    static std::vector<Client> getTotiClientii(BazaDateSQLite& db);

    void adaugaInCos(const Medicament& med, int cantitate = 1);
    void eliminaDinCos(const Medicament& med, int cantitate = 1);
    void golesteCos();

    bool poateCumpara(const Medicament& med) const;
    bool isiPermite(double suma) const;

    void plateste(double suma);
    void setAreRetetaValida(bool valoare);
    void adaugaBuget(double suma);

    CosCumparaturi getCos() const;

    const std::string& getIdClient() const;
    const std::string& getNume() const;
    bool getEsteAsiguratCnas() const;
    double getReducereFidelitate() const;
    double getBuget() const;

    friend std::ostream& operator<<(std::ostream& os, const Client& c);
};