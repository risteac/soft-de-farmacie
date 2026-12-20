#include "Client.hpp"

#include <algorithm>
#include <iomanip>
#include <stdexcept>
#include <utility>

Client::Client(BazaDateSQLite& db, std::string idClient, std::string nume,
               bool esteAsiguratCnas, bool areRetetaValida, double reducereFidelitate, double buget)
    : db(db),
      idClient(std::move(idClient)),
      nume(std::move(nume)),
      esteAsiguratCnas(esteAsiguratCnas),
      areRetetaValida(areRetetaValida),
      reducereFidelitate(reducereFidelitate),
      buget(buget) {}

void Client::salveazaInDB() {
    auto st = db.pregateste(R"SQL(
        INSERT INTO clienti (id_client, nume, este_asigurat_cnas, are_reteta_valida, reducere_fidelitate, buget)
        VALUES (?, ?, ?, ?, ?, ?)
        ON CONFLICT(id_client) DO UPDATE SET
            nume = excluded.nume,
            este_asigurat_cnas = excluded.este_asigurat_cnas,
            are_reteta_valida = excluded.are_reteta_valida,
            reducere_fidelitate = excluded.reducere_fidelitate,
            buget = excluded.buget;
    )SQL");
    st.bindText(1, idClient);
    st.bindText(2, nume);
    st.bindInt(3, esteAsiguratCnas ? 1 : 0);
    st.bindInt(4, areRetetaValida ? 1 : 0);
    st.bindDouble(5, reducereFidelitate);
    st.bindDouble(6, buget);
    st.exec();
}

Client::Client(BazaDateSQLite& db, const std::string& idClient, const std::string& nume, double buget,
               bool esteAsiguratCnas, bool areRetetaValida, double reducereFidelitate)
    : db(db),
      idClient(idClient),
      nume(nume),
      esteAsiguratCnas(esteAsiguratCnas),
      areRetetaValida(areRetetaValida),
      reducereFidelitate(reducereFidelitate),
      buget(buget) {
    if (idClient.empty() || nume.empty()) {
        throw std::invalid_argument("ID-ul si numele clientului nu pot fi goale!");
    }
    if (buget < 0.0) {
        throw std::invalid_argument("Bugetul clientului nu poate fi negativ!");
    }
    if (reducereFidelitate < 0.0 || reducereFidelitate > 100.0) {
        throw std::invalid_argument("Reducerea de fidelitate trebuie sa fie intre 0% si 100%!");
    }
    salveazaInDB();
}

Client Client::incarcaDinDB(BazaDateSQLite& db, const std::string& idClient) {
    auto st = db.pregateste(
        "SELECT id_client, nume, este_asigurat_cnas, are_reteta_valida, reducere_fidelitate, buget "
        "FROM clienti WHERE id_client = ?;");
    st.bindText(1, idClient);
    if (st.step() == SQLITE_ROW) {
        return Client(db, st.colText(0), st.colText(1),
                      st.colInt(2) != 0, st.colInt(3) != 0,
                      st.colDouble(4), st.colDouble(5));
    }
    throw std::invalid_argument("Nu exista niciun client cu ID-ul '" + idClient + "' in baza de date!");
}

std::vector<Client> Client::getTotiClientii(BazaDateSQLite& db) {
    std::vector<Client> rez;
    auto st = db.pregateste(
        "SELECT id_client, nume, este_asigurat_cnas, are_reteta_valida, reducere_fidelitate, buget "
        "FROM clienti ORDER BY id_client ASC;");
    while (st.step() == SQLITE_ROW) {
        rez.push_back(Client(db, st.colText(0), st.colText(1),
                             st.colInt(2) != 0, st.colInt(3) != 0,
                             st.colDouble(4), st.colDouble(5)));
    }
    return rez;
}

void Client::adaugaInCos(const Medicament& med, int cantitate) {
    if (cantitate <= 0) {
        throw std::invalid_argument("Cantitatea adaugata in cos trebuie sa fie pozitiva!");
    }
    int medId = db.asiguraMedicament(med);
    auto st = db.pregateste(R"SQL(
        INSERT INTO cos_cumparaturi (client_id, medicament_id, cantitate)
        VALUES (?, ?, ?)
        ON CONFLICT(client_id, medicament_id) DO UPDATE SET
            cantitate = cantitate + excluded.cantitate;
    )SQL");
    st.bindText(1, idClient);
    st.bindInt(2, medId);
    st.bindInt(3, cantitate);
    st.exec();
}

void Client::eliminaDinCos(const Medicament& med, int cantitate) {
    if (cantitate <= 0) {
        throw std::invalid_argument("Cantitatea eliminata trebuie sa fie pozitiva!");
    }
    auto sel = db.pregateste(R"SQL(
        SELECT c.medicament_id, c.cantitate
        FROM cos_cumparaturi c
        JOIN medicamente m ON c.medicament_id = m.id
        WHERE c.client_id = ? AND m.nume = ? AND m.tip = ?;
    )SQL");
    sel.bindText(1, idClient);
    sel.bindText(2, med.getNume());
    sel.bindInt(3, static_cast<int>(med.getTipMedicament()));

    if (sel.step() == SQLITE_ROW) {
        int medId = sel.colInt(0);
        int cantActuala = sel.colInt(1);
        if (cantitate >= cantActuala) {
            auto del = db.pregateste("DELETE FROM cos_cumparaturi WHERE client_id = ? AND medicament_id = ?;");
            del.bindText(1, idClient);
            del.bindInt(2, medId);
            del.exec();
        } else {
            auto upd = db.pregateste(
                "UPDATE cos_cumparaturi SET cantitate = cantitate - ? WHERE client_id = ? AND medicament_id = ?;");
            upd.bindInt(1, cantitate);
            upd.bindText(2, idClient);
            upd.bindInt(3, medId);
            upd.exec();
        }
    }
}

void Client::golesteCos() {
    auto st = db.pregateste("DELETE FROM cos_cumparaturi WHERE client_id = ?;");
    st.bindText(1, idClient);
    st.exec();
}

void Client::plateste(double suma) {
    if (suma < 0.0) {
        throw std::invalid_argument("Suma de plata nu poate fi negativa!");
    }
    if (suma > buget + 1e-9) {
        throw std::runtime_error("Fonduri insuficiente pentru clientul " + nume + "!");
    }
    buget = std::max(0.0, buget - suma);
    auto st = db.pregateste("UPDATE clienti SET buget = ? WHERE id_client = ?;");
    st.bindDouble(1, buget);
    st.bindText(2, idClient);
    st.exec();
}

void Client::setAreRetetaValida(bool valoare) {
    areRetetaValida = valoare;
    salveazaInDB();
}

void Client::adaugaBuget(double suma) {
    if (suma > 0.0) {
        buget += suma;
        salveazaInDB();
    }
}

CosCumparaturi Client::getCos() const {
    std::vector<ItemCos> items;
    auto st = db.pregateste(R"SQL(
        SELECT m.pret, m.nume, m.tip, m.necesita_reteta, m.acoperire_cnas, c.cantitate
        FROM cos_cumparaturi c
        JOIN medicamente m ON c.medicament_id = m.id
        WHERE c.client_id = ?
        ORDER BY m.nume ASC;
    )SQL");
    st.bindText(1, idClient);
    while (st.step() == SQLITE_ROW) {
        Medicament med(st.colDouble(0), st.colText(1), st.colInt(2),
                       st.colInt(3) != 0, st.colDouble(4));
        items.push_back(ItemCos{med, st.colInt(5)});
    }
    return CosCumparaturi(std::move(items));
}

const std::string& Client::getIdClient() const { return idClient; }
const std::string& Client::getNume() const { return nume; }
bool Client::getEsteAsiguratCnas() const { return esteAsiguratCnas; }
bool Client::getAreRetetaValida() const { return areRetetaValida; }
double Client::getReducereFidelitate() const { return reducereFidelitate; }
double Client::getBuget() const { return buget; }

std::ostream& operator<<(std::ostream& os, const Client& c) {
    CosCumparaturi cosActual = c.getCos();
    os << "Client: " << c.nume << " (ID: " << c.idClient << ")"
       << " | CNAS: " << (c.esteAsiguratCnas ? "Da" : "Nu")
       << " | Reteta: " << (c.areRetetaValida ? "Da" : "Nu")
       << " | Fidelitate: " << c.reducereFidelitate << "%"
       << " | Buget: " << std::fixed << std::setprecision(2) << c.buget << " RON\n"
       << "Continut cos:\n" << cosActual;
    if (!cosActual.esteGol()) {
        os << "  -> Total estimat cu reduceri/CNAS: " << std::fixed << std::setprecision(2)
           << cosActual.calculeazaTotalFinal(c.esteAsiguratCnas, c.reducereFidelitate) << " RON";
    }
    return os;
}