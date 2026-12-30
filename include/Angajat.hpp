#pragma once

#include <functional>
#include <map>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

class Angajat {
private:
    static int nrAngajatiActivi;
    static int contorId;
    static constexpr double SALARIU_MINIM = 3700.0;

protected:
    std::string idAngajat;
    std::string nume;
    double salariuBaza;

    virtual void afiseaza(std::ostream& os) const;
    virtual std::string serializareDateSpecifice() const = 0;

    Angajat& operator=(const Angajat& other) = default;

public:
    Angajat(std::string idAngajat, std::string nume, double salariuBaza);
    Angajat(const Angajat& other);
    virtual ~Angajat();

    virtual std::unique_ptr<Angajat> clone() const = 0;
    virtual double calculeazaSalariu() const = 0;
    virtual bool poateProcesaVanzare(bool necesitaReteta) const = 0;
    virtual bool poateGestionaStoc() const = 0;
    virtual void inregistreazaActivitate() = 0;
    virtual std::string getRol() const = 0;

    bool areId(const std::string& id) const;
    void afiseazaFisaSalariala(std::ostream& os) const;

    static int getNrAngajatiActivi();
    static double getSalariuMinim();
    static std::string genereazaIdNou();
    static void sincronizeazaContorId(const std::string& idExistent);

    friend std::ostream& operator<<(std::ostream& os, const Angajat& a);
    friend class EchipaFarmacie;
};

class FabricaAngajati {
public:
    using CreatorDB = std::function<std::unique_ptr<Angajat>(
        const std::string& id,
        const std::string& nume,
        double salariuBaza,
        const std::string& dateSpecifice)>;

    using CreatorConsola = std::function<std::unique_ptr<Angajat>()>;

private:
    struct Intrare {
        CreatorDB dinDB;
        CreatorConsola dinConsola;
    };

    static std::map<std::string, Intrare>& registru();

public:
    static bool inregistreaza(const std::string& rol, CreatorDB creatorDB, CreatorConsola creatorConsola);
    static std::unique_ptr<Angajat> creeazaDinDB(
        const std::string& rol,
        const std::string& id,
        const std::string& nume,
        double salariuBaza,
        const std::string& dateSpecifice);
    static std::unique_ptr<Angajat> creeazaDinConsola(const std::string& rol);
    static std::vector<std::string> getRoluriDisponibile();
};