#include "Inventar.hpp"
#include "Exceptii.hpp"

#include <algorithm>
#include <iomanip>

Inventar::Inventar(BazaDateSQLite& db) : db(db) {}

void Inventar::adaugaLot(const Lot& lot) {
    const int medId = db.asiguraMedicament(lot.getMedicament());
    auto toate = getToateLoturile();
    const auto it = std::find(toate.begin(), toate.end(), lot);

    if (it != toate.end()) {
        if (!(it->getMedicament() == lot.getMedicament())) {
            throw EroareValidareDate("Lotul '" + lot.getNumarLot() +
                                     "' exista deja pentru un alt medicament!");
        }
        it->adaugaStoc(lot.getCantitate());
        if (lot.esteRetras()) {
            it->retrageLot();
        }
        auto upd = db.pregateste(
            "UPDATE loturi SET cantitate = ?, retras = ? WHERE numar_lot = ?;");
        upd.bindInt(1, it->getCantitate());
        upd.bindInt(2, it->esteRetras() ? 1 : 0);
        upd.bindText(3, it->getNumarLot());
        upd.exec();
        return;
    }

    auto ins = db.pregateste(R"SQL(
        INSERT INTO loturi (numar_lot, medicament_id, cantitate, data_expirare, retras)
        VALUES (?, ?, ?, ?, ?);
    )SQL");
    ins.bindText(1, lot.getNumarLot());
    ins.bindInt(2, medId);
    ins.bindInt(3, lot.getCantitate());
    ins.bindText(4, formatData(lot.getDataExpirare()));
    ins.bindInt(5, lot.esteRetras() ? 1 : 0);
    ins.exec();
}

void Inventar::retrageLot(const std::string& numarLot) {
    auto toate = getToateLoturile();
    const auto it = std::find_if(toate.begin(), toate.end(), [&numarLot](const Lot& l) {
        return l.getNumarLot() == numarLot;
    });
    if (it == toate.end()) {
        throw EroareStoc("Lotul '" + numarLot + "' nu a fost gasit in inventar!");
    }
    if (it->esteRetras()) {
        throw EroareStoc("Lotul '" + numarLot + "' este deja marcat ca RETRAS!");
    }
    it->retrageLot();

    auto st = db.pregateste("UPDATE loturi SET retras = 1 WHERE numar_lot = ?;");
    st.bindText(1, it->getNumarLot());
    st.exec();
}

void Inventar::stergeLot(const std::string& numarLot) {
    auto st = db.pregateste("DELETE FROM loturi WHERE numar_lot = ?;");
    st.bindText(1, numarLot);
    st.exec();
    if (db.randuriAfectate() == 0) {
        throw EroareStoc("Lotul '" + numarLot + "' nu exista in inventar!");
    }
}

int Inventar::getStocDisponibil(const Medicament& med,
                                const std::chrono::year_month_day& data) const {
    int total = 0;
    for (const auto& lot : getToateLoturile()) {
        if (lot.getMedicament() == med && lot.poateFiVandut(data)) {
            total += lot.getCantitate();
        }
    }
    return total;
}

bool Inventar::areStocDisponibil(const Medicament& med, int cantitate) const {
    return getStocDisponibil(med) >= cantitate;
}

std::vector<Lot> Inventar::getStocuriAproapeExpirate(
    int zile,
    const std::chrono::year_month_day& data) const {
    std::vector<Lot> rasp;
    for (const auto& lot : getToateLoturile()) {
        if (!lot.esteRetras() && !lot.esteStocEpuizat() && lot.expiraInUrmatoarele(zile, data)) {
            rasp.push_back(lot);
        }
    }
    std::sort(rasp.begin(), rasp.end(), [](const Lot& a, const Lot& b) {
        return std::chrono::sys_days{a.getDataExpirare()} < std::chrono::sys_days{b.getDataExpirare()};
    });
    return rasp;
}

double Inventar::getValoareStocDisponibil(const std::chrono::year_month_day& data) const {
    double valoare = 0.0;
    for (const auto& lot : getToateLoturile()) {
        if (lot.poateFiVandut(data)) {
            valoare += lot.getCantitate() * lot.getMedicament().getPret();
        }
    }
    return valoare;
}

int Inventar::eliminaLoturiEpuizate() {
    int sterse = 0;
    for (const auto& lot : getToateLoturile()) {
        if (lot.esteStocEpuizat()) {
            stergeLot(lot.getNumarLot());
            ++sterse;
        }
    }
    return sterse;
}

void Inventar::consumaStoc(const Medicament& med, int cantitateCeruta) {
    if (cantitateCeruta <= 0) {
        throw EroareValidareDate("Cantitatea de consumat trebuie sa fie pozitiva!");
    }
    const auto azi = dataCurentaSistema();
    std::vector<Lot> eligibile;
    for (const auto& lot : getToateLoturile()) {
        if (lot.getMedicament() == med && lot.poateFiVandut(azi)) {
            eligibile.push_back(lot);
        }
    }
    std::sort(eligibile.begin(), eligibile.end(), [](const Lot& a, const Lot& b) {
        return std::chrono::sys_days{a.getDataExpirare()} < std::chrono::sys_days{b.getDataExpirare()};
    });

    int stocTotal = 0;
    for (const auto& lot : eligibile) {
        stocTotal += lot.getCantitate();
    }
    if (stocTotal < cantitateCeruta) {
        throw EroareStoc("Stoc insuficient in SQLite pentru medicamentul: " + med.getNume());
    }

    int ramasDeScazut = cantitateCeruta;
    for (auto& lot : eligibile) {
        if (ramasDeScazut <= 0) break;
        const int deRetras = lot.esteDisponibil(ramasDeScazut, azi) ? ramasDeScazut : lot.getCantitate();
        lot.retrageStoc(deRetras);

        auto upd = db.pregateste("UPDATE loturi SET cantitate = ? WHERE numar_lot = ?;");
        upd.bindInt(1, lot.getCantitate());
        upd.bindText(2, lot.getNumarLot());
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
    const std::vector<Lot> loturi = inv.getToateLoturile();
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