#include "EchipaFarmacie.hpp"
#include "AsistentFarmacie.hpp"
#include "Exceptii.hpp"
#include "Farmacist.hpp"
#include "Logistician.hpp"

#include <algorithm>
#include <iomanip>
#include <numeric>
#include <utility>

EchipaFarmacie::EchipaFarmacie(BazaDateSQLite& db) : db(&db) {
    incarcaDinDB();
}

EchipaFarmacie::EchipaFarmacie(const EchipaFarmacie& other)
    : db(other.db), idAngajatLogat(other.idAngajatLogat) {
    angajati.reserve(other.angajati.size());
    for (const auto& a : other.angajati) {
        if (a) {
            angajati.push_back(a->clone());
        }
    }
}

EchipaFarmacie& EchipaFarmacie::operator=(EchipaFarmacie other) noexcept {
    swap(*this, other);
    return *this;
}

void swap(EchipaFarmacie& a, EchipaFarmacie& b) noexcept {
    using std::swap;
    swap(a.db, b.db);
    swap(a.angajati, b.angajati);
    swap(a.idAngajatLogat, b.idAngajatLogat);
}

void EchipaFarmacie::incarcaDinDB() {
    angajati.clear();
    auto st = db->pregateste(
        "SELECT id_angajat, rol, nume, salariu_baza, date_specifice "
        "FROM angajati ORDER BY id_angajat ASC;");
    while (st.step() == SQLITE_ROW) {
        const std::string id = st.colText(0);
        const std::string rol = st.colText(1);
        const std::string nume = st.colText(2);
        const double salariu = st.colDouble(3);
        const std::string extra = st.colText(4);

        Angajat::sincronizeazaContorId(id);
        angajati.push_back(FabricaAngajati::creeazaDinDB(rol, id, nume, salariu, extra));
    }
}

void EchipaFarmacie::salveazaInDB(const Angajat& a) const {
    auto st = db->pregateste(R"SQL(
        INSERT INTO angajati (id_angajat, rol, nume, salariu_baza, date_specifice)
        VALUES (?, ?, ?, ?, ?)
        ON CONFLICT(id_angajat) DO UPDATE SET
            rol = excluded.rol,
            nume = excluded.nume,
            salariu_baza = excluded.salariu_baza,
            date_specifice = excluded.date_specifice;
    )SQL");
    st.bindText(1, a.idAngajat);
    st.bindText(2, a.getRol());
    st.bindText(3, a.nume);
    st.bindDouble(4, a.salariuBaza);
    st.bindText(5, a.serializareDateSpecifice());
    st.exec();
}

Angajat* EchipaFarmacie::cautaDupaId(const std::string& id) {
    const auto it = std::find_if(angajati.begin(), angajati.end(), [&id](const auto& a) {
        return a && a->areId(id);
    });
    return (it != angajati.end()) ? it->get() : nullptr;
}

const Angajat* EchipaFarmacie::cautaDupaId(const std::string& id) const {
    const auto it = std::find_if(angajati.begin(), angajati.end(), [&id](const auto& a) {
        return a && a->areId(id);
    });
    return (it != angajati.end()) ? it->get() : nullptr;
}

void EchipaFarmacie::adaugaAngajat(std::unique_ptr<Angajat> angajat) {
    if (!angajat) {
        throw EroareValidareDate("Angajatul nu poate fi null!");
    }
    if (cautaDupaId(angajat->idAngajat) != nullptr) {
        throw EroareValidareDate("Exista deja un angajat cu ID-ul " + angajat->idAngajat + "!");
    }
    Angajat::sincronizeazaContorId(angajat->idAngajat);
    salveazaInDB(*angajat);
    angajati.push_back(std::move(angajat));
}

void EchipaFarmacie::autentifica(const std::string& id) {
    if (cautaDupaId(id) == nullptr) {
        throw EroareAutorizare("Nu exista niciun angajat cu ID-ul '" + id + "'!");
    }
    idAngajatLogat = id;
}

void EchipaFarmacie::deconecteaza() {
    idAngajatLogat.clear();
}

void EchipaFarmacie::verificaPermisiuneVanzare(bool necesitaReteta) const {
    if (idAngajatLogat.empty()) {
        throw EroareAutorizare("Niciun angajat autentificat! Foloseste optiunea 16 inainte de vanzare.");
    }
    const Angajat* activ = cautaDupaId(idAngajatLogat);
    if (!activ) {
        throw EroareAutorizare("Angajatul autentificat nu a fost gasit in echipa.");
    }
    if (!activ->poateProcesaVanzare(necesitaReteta)) {
        throw EroareAutorizare(
            "Angajatul cu rolul " + activ->getRol() +
            (necesitaReteta ? " nu are dreptul sa elibereze medicamente cu reteta!"
                            : " nu are dreptul sa opereze casa de marcat!"));
    }
}

void EchipaFarmacie::verificaPermisiuneStoc() const {
    if (idAngajatLogat.empty()) {
        throw EroareAutorizare("Niciun angajat autentificat! Foloseste optiunea 16 inainte de a modifica stocul.");
    }
    const Angajat* activ = cautaDupaId(idAngajatLogat);
    if (!activ) {
        throw EroareAutorizare("Angajatul autentificat nu a fost gasit in echipa.");
    }
    if (!activ->poateGestionaStoc()) {
        throw EroareAutorizare("Angajatul cu rolul " + activ->getRol() +
                               " nu are dreptul sa modifice inventarul!");
    }
}

void EchipaFarmacie::inregistreazaRetetaLaAngajatActiv() {
    Angajat* activ = cautaDupaId(idAngajatLogat);
    if (!activ) {
        throw EroareAutorizare("Niciun angajat autentificat pentru inregistrarea retetei!");
    }
    if (auto* f = dynamic_cast<Farmacist*>(activ)) {
        auto copie = f->clone();
        copie->inregistreazaActivitate();
        salveazaInDB(*copie);
        f->inregistreazaRetetaValidata();
    }
}

bool EchipaFarmacie::inregistreazaLotLaAngajatActiv() {
    Angajat* activ = cautaDupaId(idAngajatLogat);
    if (!activ) {
        throw EroareAutorizare("Niciun angajat autentificat pentru inregistrarea lotului!");
    }
    if (!activ->poateGestionaStoc()) {
        throw EroareAutorizare("Angajatul cu rolul " + activ->getRol() +
                               " nu are dreptul sa modifice inventarul!");
    }
    if (auto* l = dynamic_cast<Logistician*>(activ)) {
        auto copie = l->clone();
        copie->inregistreazaActivitate();
        salveazaInDB(*copie);
        l->inregistreazaActivitate();
        return true;
    }
    return false;
}

void EchipaFarmacie::inregistreazaActivitateAngajat(const std::string& id) {
    Angajat* a = cautaDupaId(id);
    if (!a) {
        throw EroareValidareDate("Nu exista niciun angajat cu ID-ul '" + id + "'!");
    }
    a->inregistreazaActivitate();
    salveazaInDB(*a);
}

double EchipaFarmacie::totalFondSalarii() const {
    return std::accumulate(angajati.begin(), angajati.end(), 0.0,
                           [](double suma, const auto& a) {
                               return suma + (a ? a->calculeazaSalariu() : 0.0);
                           });
}

void EchipaFarmacie::afiseazaRaportSpecializat(std::ostream& os) const {
    int totalTureNoapte = 0;
    int totalLoturi = 0;

    os << "--- Raport specializat (dynamic_cast) ---\n";
    for (const auto& a : angajati) {
        if (const auto* f = dynamic_cast<const Farmacist*>(a.get())) {
            os << "  [Aviz] " << f->descrieAviz() << "\n";
        } else if (const auto* as = dynamic_cast<const AsistentFarmacie*>(a.get())) {
            totalTureNoapte += as->getTureNoapte();
        } else if (const auto* l = dynamic_cast<const Logistician*>(a.get())) {
            totalLoturi += l->getLoturiProcesate();
        } else if (a) {
            os << "  [" << a->getRol() << "] Salariu curent: "
               << std::fixed << std::setprecision(2) << a->calculeazaSalariu() << " RON\n";
        }
    }
    os << "  Total ture noapte (asistenti): " << totalTureNoapte << "\n"
       << "  Total loturi procesate (logisticieni): " << totalLoturi << "\n";
}

std::ostream& operator<<(std::ostream& os, const EchipaFarmacie& e) {
    os << "=== ECHIPA FARMACIE (" << e.angajati.size()
       << " angajati in echipa | instante active Angajat: "
       << Angajat::getNrAngajatiActivi() << ") ===\n";
    if (e.angajati.empty()) {
        os << "  [Niciun angajat inregistrat]\n";
    } else {
        for (const auto& a : e.angajati) {
            a->afiseazaFisaSalariala(os);
            if (!e.idAngajatLogat.empty() && a->areId(e.idAngajatLogat)) {
                os << "  <-- AUTENTIFICAT";
            }
            os << "\n";
        }
    }
    os << "Fond total salarii: " << std::fixed << std::setprecision(2)
       << e.totalFondSalarii() << " RON";
    return os;
}