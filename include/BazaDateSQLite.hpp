#pragma once

#include "Medicament.hpp"

#include <ostream>
#include <sqlite3.h>
#include <string>
#include <vector>

class StatementSQLite {
private:
    sqlite3_stmt* stmt = nullptr;

public:
    StatementSQLite(sqlite3* db, const std::string& sql);
    ~StatementSQLite();

    StatementSQLite(const StatementSQLite&) = delete; //asan imi forteaza mana
    StatementSQLite& operator=(const StatementSQLite&) = delete;

    // bind e super tare, fara sql injection
    void bindInt(int idx, int val);
    void bindDouble(int idx, double val);
    void bindText(int idx, const std::string& val);

    int step();
    void exec();

    int colInt(int col) const;
    double colDouble(int col) const;
    std::string colText(int col) const;
};

struct MedicamentCatalog {
    int id = 0;
    Medicament medicament;

    friend std::ostream& operator<<(std::ostream& os, const MedicamentCatalog& mc);
};

class BazaDateSQLite {
private:
    sqlite3* db = nullptr;
    std::string caleFisier;

    void initializeazaSchema();

public:
    explicit BazaDateSQLite(const std::string& caleFisier);
    ~BazaDateSQLite();

    BazaDateSQLite(const BazaDateSQLite&) = delete; //asan, de ce ai vrea sa copiezi pointerul unei baze de date oricum???
    BazaDateSQLite& operator=(const BazaDateSQLite&) = delete;

    const std::string& getCaleFisier() const; //self-explanatory

    void executaSQL(const std::string& sql);
    StatementSQLite pregateste(const std::string& sql) const;

    long long ultimulIdInserat() const;
    int randuriAfectate() const;

    int asiguraMedicament(const Medicament& med);
    std::vector<MedicamentCatalog> getToateMedicamentele() const;
    Medicament cautaMedicamentDupaId(int id) const;

    friend std::ostream& operator<<(std::ostream& os, const BazaDateSQLite& bd);
};

class TranzactieSQLite {
private:
    BazaDateSQLite& db;
    bool finalizata = false;

public:
    explicit TranzactieSQLite(BazaDateSQLite& db);
    void commit();
    ~TranzactieSQLite();

    TranzactieSQLite(const TranzactieSQLite&) = delete; //e stare temporara, de ce ai vrea sa copiezi asa ceva??
    TranzactieSQLite& operator=(const TranzactieSQLite&) = delete;
};