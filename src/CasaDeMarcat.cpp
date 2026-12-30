#include "CasaDeMarcat.hpp"
#include "CosCumparaturi.hpp"
#include "Exceptii.hpp"
#include "Utils.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <vector>

CasaDeMarcat::CasaDeMarcat(BazaDateSQLite& db, const std::string& numeFarmacie)
    : db(db), numeFarmacie(numeFarmacie) {
    if (numeFarmacie.empty()) {
        throw EroareValidareDate("Numele farmaciei nu poate fi gol!");
    }
}

BonFiscal CasaDeMarcat::proceseazaVanzare(Client& client, Inventar& inventar, EchipaFarmacie& echipa) {
    TranzactieSQLite tranzactie(db);

    const CosCumparaturi cos = client.getCos();
    if (cos.esteGol()) {
        throw EroareValidareDate("Vanzare respinsa: cosul clientului " + client.getNume() + " este gol!");
    }

    const bool contineReteta = cos.areProduseCuReteta();
    echipa.verificaPermisiuneVanzare(contineReteta);

    for (const auto& item : cos.getProduse()) {
        if (!client.poateCumpara(item.medicament)) {
            throw EroareAutorizare(
                "Vanzare respinsa: medicamentul '" + item.medicament.getNume() +
                "' necesita reteta medicala, iar clientul " + client.getNume() + " nu are reteta!");
        }
    }

    for (const auto& item : cos.getProduse()) {
        if (!inventar.areStocDisponibil(item.medicament, item.cantitate)) {
            const int disponibil = inventar.getStocDisponibil(item.medicament);
            throw EroareStoc(
                "Vanzare respinsa: stoc insuficient pentru '" + item.medicament.getNume() +
                "' (cerut: " + std::to_string(item.cantitate) +
                ", disponibil: " + std::to_string(disponibil) + ")!");
        }
    }

    std::vector<LinieBon> linii;
    const double totalBrut = cos.calculeazaTotalBrut();
    double totalDePlata = 0.0;

    for (const auto& item : cos.getProduse()) {
        const double pretCatalog = item.medicament.getPret();
        const double pretFinal = item.medicament.calculeazaPretFinal(
            client.getEsteAsiguratCnas(), client.getReducereFidelitate());
        const double subtotal = std::round(pretFinal * item.cantitate * 100.0) / 100.0;
        totalDePlata += subtotal;

        linii.push_back(LinieBon{
            item.medicament.getNume(),
            item.medicament.getTipMedicament(),
            item.cantitate,
            pretCatalog,
            pretFinal,
            subtotal
        });
    }
    totalDePlata = std::round(totalDePlata * 100.0) / 100.0;

    if (!client.isiPermite(totalDePlata)) {
        std::ostringstream oss;
        oss << "Vanzare respinsa: buget insuficient pentru " << client.getNume()
            << " (necesar: " << std::fixed << std::setprecision(2) << totalDePlata
            << " RON, disponibil: " << client.getBuget() << " RON)!";
        throw EroareValidareDate(oss.str());
    }

    for (const auto& item : cos.getProduse()) {
        inventar.consumaStoc(item.medicament, item.cantitate);
    }
    inventar.eliminaLoturiEpuizate();

    client.plateste(totalDePlata);
    client.golesteCos();

    const auto azi = dataCurentaSistema();
    const double totalEconomisit = std::max(0.0, totalBrut - totalDePlata);

    {
        auto insBon = db.pregateste(R"SQL(
            INSERT INTO bonuri_fiscale
                (client_id, nume_client, data_emitere, total_brut, total_economisit, total_de_plata)
            VALUES (?, ?, ?, ?, ?, ?);
        )SQL");
        insBon.bindText(1, client.getIdClient());
        insBon.bindText(2, client.getNume());
        insBon.bindText(3, formatData(azi));
        insBon.bindDouble(4, totalBrut);
        insBon.bindDouble(5, totalEconomisit);
        insBon.bindDouble(6, totalDePlata);
        insBon.exec();
    }

    const int numarBonGenerat = static_cast<int>(db.ultimulIdInserat());

    for (const auto& l : linii) {
        auto insLinie = db.pregateste(R"SQL(
            INSERT INTO linii_bon
                (numar_bon, nume_medicament, tip, cantitate, pret_catalog, pret_final, subtotal)
            VALUES (?, ?, ?, ?, ?, ?, ?);
        )SQL");
        insLinie.bindInt(1, numarBonGenerat);
        insLinie.bindText(2, l.numeMedicament);
        insLinie.bindInt(3, static_cast<int>(l.tip));
        insLinie.bindInt(4, l.cantitate);
        insLinie.bindDouble(5, l.pretUnitarCatalog);
        insLinie.bindDouble(6, l.pretUnitarFinal);
        insLinie.bindDouble(7, l.subtotal);
        insLinie.exec();
    }


    if (contineReteta) {
        echipa.inregistreazaRetetaLaAngajatActiv();
    }

    tranzactie.commit();

    return BonFiscal(numarBonGenerat, client.getNume(), azi, linii, totalBrut, totalDePlata);
}

std::ostream& operator<<(std::ostream& os, const CasaDeMarcat& casa) {
    int numarBonuri = 0;
    double totalIncasari = 0.0;

    {
        auto st = casa.db.pregateste(
            "SELECT COUNT(*), COALESCE(SUM(total_de_plata), 0.0) FROM bonuri_fiscale;");
        if (st.step() == SQLITE_ROW) {
            numarBonuri = st.colInt(0);
            totalIncasari = st.colDouble(1);
        }
    }

    os << "=== CASA DE MARCAT SQLITE (" << casa.numeFarmacie << ") ===\n"
       << "Bonuri emise: " << numarBonuri << "\n"
       << "Total incasari: " << std::fixed << std::setprecision(2)
       << totalIncasari << " RON";

    if (numarBonuri > 0) {
        os << "\nRezumat bonuri din baza de date:";
        auto st = casa.db.pregateste(
            "SELECT numar_bon, nume_client, data_emitere, total_de_plata "
            "FROM bonuri_fiscale ORDER BY numar_bon ASC;");
        while (st.step() == SQLITE_ROW) {
            os << "\n  * Bon #" << st.colInt(0)
               << " | Data: " << st.colText(2)
               << " | Client: " << st.colText(1)
               << " | Achitat: " << std::fixed << std::setprecision(2)
               << st.colDouble(3) << " RON";
        }
    }
    return os;
}