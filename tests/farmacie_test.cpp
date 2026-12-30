#undef NDEBUG
#include <cassert>

#include <chrono>
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include <utility>

#include "Angajat.hpp"
#include "AsistentFarmacie.hpp"
#include "BazaDateSQLite.hpp"
#include "BonFiscal.hpp"
#include "CasaDeMarcat.hpp"
#include "Client.hpp"
#include "EchipaFarmacie.hpp"
#include "Exceptii.hpp"
#include "Farmacist.hpp"
#include "Inventar.hpp"
#include "Logistician.hpp"
#include "Lot.hpp"
#include "Medicament.hpp"
#include "Utils.hpp"

namespace {

bool aproapeEgal(double a, double b, double eps = 1e-6) {
    return std::abs(a - b) < eps;
}

template <typename Exceptie, typename Fn>
bool arunca(Fn&& fn) {
    bool aAruncat = false;
    try {
        std::forward<Fn>(fn)();
    } catch (const Exceptie&) {
        aAruncat = true;
    }
    return aAruncat;
}

void testMedicamentSiLot() {
    const Medicament amox(45.0, "Amoxicilina", TipMedicament::CAPSULE, true, 50.0);

    // 45.0 * (1 - 0.50) * (1 - 0.10) = 20.25
    assert(aproapeEgal(amox.calculeazaPretFinal(true, 10.0), 20.25));
    // Fara CNAS: 45.0 * 0.90 = 40.50
    assert(aproapeEgal(amox.calculeazaPretFinal(false, 10.0), 40.50));
    // CNAS fara reducere suplimentara: 22.50
    assert(aproapeEgal(amox.calculeazaPretFinal(true, 0.0), 22.50));

    // Validari medicament
    assert(arunca<EroareValidareDate>([] {
        Medicament invalid(-1.0, "Invalid", TipMedicament::COMPRIMATE, false, 0.0);
    }));
    assert(arunca<EroareValidareDate>([&] {
        (void)amox.calculeazaPretFinal(true, -5.0);
    }));
    assert(arunca<EroareValidareDate>([&] {
        (void)amox.calculeazaPretFinal(true, 105.0);
    }));

    // Validari parseData (format invalid, semn, data inexistenta)
    assert(arunca<EroareValidareDate>([] { (void)parseData("abcd-ef-gh"); }));
    assert(arunca<EroareValidareDate>([] { (void)parseData("+026-01-01"); }));
    assert(arunca<EroareValidareDate>([] { (void)parseData("2026-02-30"); }));

    // Loturi evaluate fata de o data fixa
    const auto dataRef = parseData("2026-06-01");
    const Lot lotExpirat("LOT-EXP", 5, parseData("2026-05-31"), amox, false);
    assert(lotExpirat.esteExpirat(dataRef));
    assert(!lotExpirat.poateFiVandut(dataRef));

    Lot lotValid("LOT-OK", 5, parseData("2026-06-02"), amox, false);
    assert(!lotValid.esteExpirat(dataRef));
    assert(lotValid.poateFiVandut(dataRef));
    assert(lotValid.expiraInUrmatoarele(5, dataRef));
    assert(!lotValid.expiraInUrmatoarele(0, dataRef));

    lotValid.retrageLot();
    assert(!lotValid.poateFiVandut(dataRef));
}

void testInventarFEFO() {
    BazaDateSQLite db(":memory:");
    Inventar inventar(db);

    const Medicament med(20.0, "ParacetamolTest", TipMedicament::COMPRIMATE, false, 0.0);
    const Medicament altMed(30.0, "IbuprofenTest", TipMedicament::COMPRIMATE, false, 0.0);

    // asiguraMedicament nu lasa gauri in ID-uri la re-inserare
    const int id1 = db.asiguraMedicament(med);
    const int id1DinNou = db.asiguraMedicament(med);
    const int id2 = db.asiguraMedicament(altMed);
    assert(id1 == 1);
    assert(id1DinNou == 1);
    assert(id2 == 2);

    const auto azi = dataCurentaSistema();
    const std::chrono::year_month_day peste30Zile{std::chrono::sys_days{azi} + std::chrono::days{30}};
    const std::chrono::year_month_day peste180Zile{std::chrono::sys_days{azi} + std::chrono::days{180}};

    inventar.adaugaLot(Lot("LOT-VECHI", 2, peste30Zile, med, false));
    inventar.adaugaLot(Lot("LOT-NOU", 5, peste180Zile, med, false));
    assert(inventar.getStocDisponibil(med, azi) == 7);

    // Consuma 3 buc.: trebuie sa epuizeze LOT-VECHI (2) si sa scada 1 din LOT-NOU (ramane 4)
    inventar.consumaStoc(med, 3);
    assert(inventar.getStocDisponibil(med, azi) == 4);

    bool lotVechiEpuizat = false;
    bool lotNouAre4 = false;
    for (const auto& lot : inventar.getToateLoturile()) {
        if (lot.getNumarLot() == "LOT-VECHI") {
            lotVechiEpuizat = (lot.getCantitate() == 0 && lot.esteStocEpuizat());
        } else if (lot.getNumarLot() == "LOT-NOU") {
            lotNouAre4 = (lot.getCantitate() == 4);
        }
    }
    assert(lotVechiEpuizat);
    assert(lotNouAre4);

    // Stoc insuficient -> EroareStoc
    assert(arunca<EroareStoc>([&] {
        inventar.consumaStoc(med, 100);
    }));

    // Curatare lot epuizat si retragere lot ramas
    assert(inventar.eliminaLoturiEpuizate() == 1);

    inventar.retrageLot("LOT-NOU");
    assert(inventar.getStocDisponibil(med, azi) == 0);
    assert(arunca<EroareStoc>([&] {
        inventar.retrageLot("LOT-NOU");
    }));
}

void testEchipaSiAutorizareVanzare() {
    BazaDateSQLite db(":memory:");
    Inventar inventar(db);
    EchipaFarmacie echipa(db);
    CasaDeMarcat casa(db, "Farmacie Test");

    echipa.adaugaAngajat(std::make_unique<AsistentFarmacie>("ANG-1", "Mihai Test", 4200.0, 2, 120.0));
    echipa.adaugaAngajat(std::make_unique<Farmacist>("ANG-2", "Elena Test", 6500.0, "CF-1042", 0, 15.0));
    echipa.adaugaAngajat(std::make_unique<Logistician>("ANG-3", "Radu Test", 4800.0, 3, 25.0));
    assert(aproapeEgal(echipa.totalFondSalarii(), 15815.0));

    const auto azi = dataCurentaSistema();
    const std::chrono::year_month_day peste180Zile{std::chrono::sys_days{azi} + std::chrono::days{180}};

    const Medicament medFaraReteta(20.0, "ParacetamolTest", TipMedicament::COMPRIMATE, false, 0.0);
    const Medicament medCuReteta(45.0, "AmoxicilinaTest", TipMedicament::CAPSULE, true, 50.0);
    inventar.adaugaLot(Lot("LOT-P", 5, peste180Zile, medFaraReteta, false));
    inventar.adaugaLot(Lot("LOT-A", 5, peste180Zile, medCuReteta, false));

    Client client(db, "CLI-1", "Ion Test", 500.0, true, false, 10.0);
    client.adaugaInCos(medFaraReteta, 1);

    // 1. Niciun angajat autentificat -> EroareAutorizare
    assert(arunca<EroareAutorizare>([&] {
        (void)casa.proceseazaVanzare(client, inventar, echipa);
    }));
    assert(aproapeEgal(client.getBuget(), 500.0));
    assert(inventar.getStocDisponibil(medFaraReteta, azi) == 5);

    // 2. Logistician: nu poate vinde, dar primeste bonus la receptie lot
    echipa.autentifica("ANG-3");
    assert(arunca<EroareAutorizare>([&] {
        (void)casa.proceseazaVanzare(client, inventar, echipa);
    }));
    assert(echipa.inregistreazaLotLaAngajatActiv() == true);
    assert(aproapeEgal(echipa.totalFondSalarii(), 15840.0));

    // 3. AsistentFarmacie: vanzare fara reteta reuseste (20.0 - 10% = 18.00 RON)
    echipa.autentifica("ANG-1");
    const BonFiscal bon1 = casa.proceseazaVanzare(client, inventar, echipa);
    assert(bon1.getNumarLinii() == 1U);
    assert(bon1.getNumeClient() == "Ion Test");
    assert(aproapeEgal(bon1.getTotalDePlata(), 18.0));
    assert(aproapeEgal(client.getBuget(), 482.0));
    assert(client.getCos().esteGol());
    assert(inventar.getStocDisponibil(medFaraReteta, azi) == 4);

    // 4. AsistentFarmacie: vanzare cu reteta respinsa + verificare rollback complet
    client.setAreRetetaValida(true);
    client.adaugaInCos(medCuReteta, 1);
    assert(arunca<EroareAutorizare>([&] {
        (void)casa.proceseazaVanzare(client, inventar, echipa);
    }));
    assert(aproapeEgal(client.getBuget(), 482.0));
    assert(aproapeEgal(Client::incarcaDinDB(db, "CLI-1").getBuget(), 482.0));
    assert(inventar.getStocDisponibil(medCuReteta, azi) == 5);
    assert(!client.getCos().esteGol());

    // 5. Farmacist: inregistreazaLotLaAngajatActiv intoarce false (fara bonus pe lot)
    echipa.autentifica("ANG-2");
    const double fondInainte = echipa.totalFondSalarii();
    assert(echipa.inregistreazaLotLaAngajatActiv() == false);
    assert(aproapeEgal(echipa.totalFondSalarii(), fondInainte));

    // 6. Farmacist: vanzare cu reteta reuseste (45.0 * 0.5 * 0.9 = 20.25 RON) + spor 15.0 RON
    const BonFiscal bon2 = casa.proceseazaVanzare(client, inventar, echipa);
    assert(bon2.getNumarLinii() == 1U);
    assert(aproapeEgal(bon2.getTotalDePlata(), 20.25));
    assert(aproapeEgal(client.getBuget(), 461.75));
    assert(client.getCos().esteGol());
    assert(inventar.getStocDisponibil(medCuReteta, azi) == 4);
    assert(aproapeEgal(echipa.totalFondSalarii(), fondInainte + 15.0));

    // 7. Deconectare angajat -> blocat la operatiuni de stoc
    echipa.deconecteaza();
    assert(arunca<EroareAutorizare>([&] {
        echipa.verificaPermisiuneStoc();
    }));
}

void testCopyAndSwapSiPersistenta() {
    {
        BazaDateSQLite db(":memory:");
        EchipaFarmacie echipa(db);
        echipa.adaugaAngajat(std::make_unique<AsistentFarmacie>("ANG-1", "Mihai Copy", 4200.0, 2, 120.0));
        echipa.adaugaAngajat(std::make_unique<Farmacist>("ANG-2", "Elena Copy", 6500.0, "CF-2001", 1, 15.0));

        // 4440.0 + 6515.0 = 10955.0
        const double fondInitial = echipa.totalFondSalarii();
        assert(aproapeEgal(fondInitial, 10955.0));
        const int instanteInitiale = Angajat::getNrAngajatiActivi();
        assert(instanteInitiale == 2);

        {
            // Deep copy prin clone()
            EchipaFarmacie copie(echipa);
            assert(Angajat::getNrAngajatiActivi() == 4);
            assert(aproapeEgal(copie.totalFondSalarii(), fondInitial));

            // Activitatea pe copie scrie in DB si modifica copia, dar nu obiectul original din memorie
            copie.inregistreazaActivitateAngajat("ANG-1");
            assert(aproapeEgal(copie.totalFondSalarii(), fondInitial + 120.0));
            assert(aproapeEgal(echipa.totalFondSalarii(), fondInitial));

            // Copy-and-swap (operator=) + auto-atribuire
            EchipaFarmacie atribuita(db);
            assert(aproapeEgal(atribuita.totalFondSalarii(), fondInitial + 120.0));
            atribuita = echipa;
            assert(aproapeEgal(atribuita.totalFondSalarii(), fondInitial));
            EchipaFarmacie& ref = atribuita;
            atribuita = ref;
            assert(aproapeEgal(atribuita.totalFondSalarii(), fondInitial));
        }

        // Dupa distrugerea copiilor, contorul static revine exact la valoarea initiala
        assert(Angajat::getNrAngajatiActivi() == instanteInitiale);

        // O noua instanta incarca starea persistata din :memory: (cu tura adaugata de copie)
        EchipaFarmacie echipaReincarcata(db);
        assert(aproapeEgal(echipaReincarcata.totalFondSalarii(), fondInitial + 120.0));
    }

    assert(Angajat::getNrAngajatiActivi() == 0);
}

}  // namespace

int main() {
    testMedicamentSiLot();
    testInventarFEFO();
    testEchipaSiAutorizareVanzare();
    testCopyAndSwapSiPersistenta();

    std::cout << "Toate testele au trecut cu succes.\n";
    return 0;
}