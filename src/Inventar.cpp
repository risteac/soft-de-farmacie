#include "Inventar.hpp"

#include <algorithm>
#include <iomanip>
#include <stdexcept>

Inventar::Inventar(BazaDateSQLite& db) : db(db) {}

void Inventar::adaugaLot(const Lot& lot) {
    int medId = db.asiguraMedicament(lot.getMedicament());
    auto st = db.pregateste(R"SQL(
        INSERT INTO loturi (numar_lot, medicament_id, cantitate, data_expirare, retras)
        VALUES (?, ?, ?, ?, ?)
        ON CONFLICT(numar_lot) DO UPDATE SET
            cantitate = cantitate + excluded.cantitate,
            retras = excluded.retras;
    )SQL");
    st.bindText(1, lot.getNumarLot());
    st.bindInt(2, medId);
    st.bindInt(3, lot.getCantitate());
    st.bindText(4, formatData(lot.getDataExpirare()));
    st.bindInt(5, lot.esteRetras() ? 1 : 0);
    st.exec();
}

void Inventar::retrageLot(const std::string& numarLot) {
    auto st = db.pregateste("UPDATE loturi SET retras = 1 WHERE numar_lot = ?;");
    st.bindText(1, numarLot);
    st.exec();
    if (db.randuriAfectate() == 0) {
        throw std::invalid_argument("Lotul '" + numarLot + "' nu a fost gasit in inventar!");
    }
}

void Inventar::stergeLot(const std::string& numarLot) {
    auto st = db.pregateste("DELETE FROM loturi WHERE numar_lot = ?;");
    st.bindText(1, numarLot);
    st.exec();
    if (db.randuriAfectate() == 0) {
        throw std::invalid_argument("Lotul '" + numarLot + "' nu exista in inventar!");
    }
}

int Inventar::getStocDisponibil(const Medicament& med,
                                const std::chrono::year_month_day& data) const {
    auto st = db.pregateste(R"SQL(
        SELECT COALESCE(SUM(l.cantitate), 0) /* returneaza 0 in loc de null */
        FROM loturi l
        JOIN medicamente m ON l.medicament_id = m.id
        WHERE m.nume = ? AND m.tip = ? AND l.retras = 0 AND l.cantitate > 0 AND l.data_expirare >= ?;
    )SQL");
    st.bindText(1, med.getNume());
    st.bindInt(2, static_cast<int>(med.getTipMedicament()));
    st.bindText(3, formatData(data));
    return (st.step() == SQLITE_ROW) ? st.colInt(0) : 0;
}

bool Inventar::areStocDisponibil(const Medicament& med, int cantitate) const {
    return getStocDisponibil(med) >= cantitate;
}

std::vector<Lot> Inventar::getStocuriAproapeExpirate(
    int zile,
    const std::chrono::year_month_day& data) const {
    std::chrono::year_month_day dataLimita{std::chrono::sys_days{data} + std::chrono::days{zile}};
    std::vector<Lot> rasp;

    auto st = db.pregateste(R"SQL(
        SELECT l.numar_lot, l.cantitate, l.data_expirare, l.retras,
               m.pret, m.nume, m.tip, m.necesita_reteta, m.acoperire_cnas
        FROM loturi l
        JOIN medicamente m ON l.medicament_id = m.id
        WHERE l.retras = 0 AND l.cantitate > 0
          AND l.data_expirare >= ? AND l.data_expirare <= ?
        ORDER BY l.data_expirare ASC;
    )SQL");
    st.bindText(1, formatData(data));
    st.bindText(2, formatData(dataLimita));

    while (st.step() == SQLITE_ROW) {
        Medicament med(st.colDouble(4), st.colText(5), st.colInt(6),
                       st.colInt(7) != 0, st.colDouble(8));
        rasp.emplace_back(st.colText(0), st.colInt(1), parseData(st.colText(2)),
                          med, st.colInt(3) != 0);
    }
    return rasp;
}

double Inventar::getValoareStocDisponibil(const std::chrono::year_month_day& data) const {
    auto st = db.pregateste(R"SQL(
        SELECT COALESCE(SUM(l.cantitate * m.pret), 0.0)
        FROM loturi l
        JOIN medicamente m ON l.medicament_id = m.id
        WHERE l.retras = 0 AND l.cantitate > 0 AND l.data_expirare >= ?;
    )SQL");
    st.bindText(1, formatData(data));
    return (st.step() == SQLITE_ROW) ? st.colDouble(0) : 0.0;
}

int Inventar::eliminaLoturiEpuizate() {
    db.executaSQL("DELETE FROM loturi WHERE cantitate <= 0;");
    return db.randuriAfectate();
}

void Inventar::consumaStoc(const Medicament& med, int cantitateCeruta) {
    if (cantitateCeruta <= 0) {
        throw std::invalid_argument("Cantitatea de consumat trebuie sa fie pozitiva!");
    }
    if (!areStocDisponibil(med, cantitateCeruta)) {
        throw std::runtime_error("Stoc insuficient in SQLite pentru medicamentul: " + med.getNume());
    }

    auto sel = db.pregateste(R"SQL(
        SELECT l.numar_lot, l.cantitate
        FROM loturi l
        JOIN medicamente m ON l.medicament_id = m.id
        WHERE m.nume = ? AND m.tip = ?
          AND l.retras = 0 AND l.cantitate > 0 AND l.data_expirare >= ?
        ORDER BY l.data_expirare ASC;
    )SQL");
    sel.bindText(1, med.getNume());
    sel.bindInt(2, static_cast<int>(med.getTipMedicament()));
    sel.bindText(3, formatData(dataCurentaSistema()));

    int ramasDeScazut = cantitateCeruta;
    while (ramasDeScazut > 0 && sel.step() == SQLITE_ROW) {
        std::string numarLot = sel.colText(0);
        int cantitateLot = sel.colInt(1);
        int deRetras = std::min(ramasDeScazut, cantitateLot);

        auto upd = db.pregateste("UPDATE loturi SET cantitate = cantitate - ? WHERE numar_lot = ?;");
        upd.bindInt(1, deRetras);
        upd.bindText(2, numarLot);
        upd.exec();

        ramasDeScazut -= deRetras;
    }
}

std::vector<Lot> Inventar::getToateLoturile() const {
    std::vector<Lot> rez;
    auto st = db.pregateste(R"SQL(
        SELECT l.numar_lot, l.cantitate, l.data_expirare, l.retras,
               m.pret, m.nume, m.tip, m.necesita_reteta, m.acoperire_cnas
        FROM loturi l
        JOIN medicamente m ON l.medicament_id = m.id
        ORDER BY m.nume ASC, l.data_expirare ASC;
    )SQL");
    while (st.step() == SQLITE_ROW) {
        Medicament med(st.colDouble(4), st.colText(5), st.colInt(6),
                       st.colInt(7) != 0, st.colDouble(8));
        rez.emplace_back(st.colText(0), st.colInt(1), parseData(st.colText(2)),
                         med, st.colInt(3) != 0);
    }
    return rez;
}

std::ostream& operator<<(std::ostream& os, const Inventar& inv) {
    std::vector<Lot> loturi = inv.getToateLoturile();
    os << "=== INVENTAR SQLITE (" << loturi.size() << " loturi) ===\n";
    if (loturi.empty()) {
        os << "  [Inventar gol]\n";
    } else {
        for (const auto& lot : loturi) {
            os << "  - " << lot << "\n";
        }
    }
    os << "Valoare stoc vandabil: " << std::fixed << std::setprecision(2)
       << inv.getValoareStocDisponibil() << " RON";
    return os;
}