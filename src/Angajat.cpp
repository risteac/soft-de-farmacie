#include "Angajat.hpp"
#include "Exceptii.hpp"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <utility>

int Angajat::nrAngajatiActivi = 0;
int Angajat::contorId = 1;

Angajat::Angajat(std::string idAngajat, std::string nume, double salariuBaza)
    : idAngajat(std::move(idAngajat)),
      nume(std::move(nume)),
      salariuBaza(salariuBaza) {
    if (this->idAngajat.empty() || this->nume.empty()) {
        throw EroareValidareDate("ID-ul si numele angajatului nu pot fi goale!");
    }
    if (this->salariuBaza < SALARIU_MINIM) {
        throw EroareValidareDate("Salariul de baza este sub pragul minim de " +
                                 std::to_string(static_cast<int>(SALARIU_MINIM)) + " RON!");
    }
    ++nrAngajatiActivi;
}

Angajat::Angajat(const Angajat& other)
    : idAngajat(other.idAngajat),
      nume(other.nume),
      salariuBaza(other.salariuBaza) {
    ++nrAngajatiActivi;
}

Angajat::~Angajat() {
    --nrAngajatiActivi;
}

void Angajat::afiseaza(std::ostream& os) const {
    os << "[" << getRol() << "] " << nume << " (ID: " << idAngajat << ")"
       << " | Baza: " << std::fixed << std::setprecision(2) << salariuBaza << " RON"
       << " | Total lunar: " << calculeazaSalariu() << " RON";
}

bool Angajat::areId(const std::string& id) const {
    return idAngajat == id;
}

void Angajat::afiseazaFisaSalariala(std::ostream& os) const {
    os << "  - ";
    afiseaza(os);
}

int Angajat::getNrAngajatiActivi() {
    return nrAngajatiActivi;
}

double Angajat::getSalariuMinim() {
    return SALARIU_MINIM;
}

std::string Angajat::genereazaIdNou() {
    return "ANG-" + std::to_string(contorId++);
}

void Angajat::sincronizeazaContorId(const std::string& idExistent) {
    const std::string prefix = "ANG-";
    if (idExistent.rfind(prefix, 0) != 0) {
        return;
    }
    const std::string sufix = idExistent.substr(prefix.size());
    if (sufix.empty() || !std::all_of(sufix.begin(), sufix.end(), [](unsigned char c) {
            return std::isdigit(c) != 0;
        })) {
        return;
    }
    const int numar = std::stoi(sufix);
    if (numar >= contorId) {
        contorId = numar + 1;
    }
}

std::ostream& operator<<(std::ostream& os, const Angajat& a) {
    a.afiseaza(os);
    return os;
}

// ---- FabricaAngajati ----

std::map<std::string, FabricaAngajati::Intrare>& FabricaAngajati::registru() {
    static std::map<std::string, Intrare> instanta;
    return instanta;
}

bool FabricaAngajati::inregistreaza(const std::string& rol, CreatorDB creatorDB, CreatorConsola creatorConsola) {
    registru()[rol] = Intrare{std::move(creatorDB), std::move(creatorConsola)};
    return true;
}

std::unique_ptr<Angajat> FabricaAngajati::creeazaDinDB(
    const std::string& rol,
    const std::string& id,
    const std::string& nume,
    double salariuBaza,
    const std::string& dateSpecifice) {
    const auto& reg = registru();
    const auto it = reg.find(rol);
    if (it == reg.end()) {
        throw EroareValidareDate("Rol de angajat necunoscut in baza de date: " + rol);
    }
    return it->second.dinDB(id, nume, salariuBaza, dateSpecifice);
}

std::unique_ptr<Angajat> FabricaAngajati::creeazaDinConsola(const std::string& rol) {
    const auto& reg = registru();
    const auto it = reg.find(rol);
    if (it == reg.end()) {
        throw EroareValidareDate("Rol de angajat neinregistrat: " + rol);
    }
    return it->second.dinConsola();
}

std::vector<std::string> FabricaAngajati::getRoluriDisponibile() {
    std::vector<std::string> roluri;
    for (const auto& [rol, _] : registru()) {
        roluri.push_back(rol);
    }
    return roluri;
}