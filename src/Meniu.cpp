#include "Meniu.hpp"
#include "Utils.hpp"

#include <iostream>
#include <string>

Medicament citesteMedicamentDinCin() {
    std::string nume = citesteLinie("  Nume medicament: ");
    TipMedicament tip = citesteTipMedicament("  Tip medicament (0-16 sau nume, ex: COMPRIMATE): ");
    double pret = citesteDouble("  Pret catalog (RON): ", 0.01, 1000000.0);
    bool necesitaReteta = citesteBool("  Necesita reteta medicala? (1 = Da, 0 = Nu): ");
    double acoperireCnas = citesteDouble("  Procent acoperire CNAS (0 - 100): ", 0.0, 100.0);
    return Medicament(pret, nume, tip, necesitaReteta, acoperireCnas);
}

void afiseazaMeniuPrincipal() {
    std::cout << "\n======================================================\n"
              << "             GESTIUNE FARMACIE (SQLite3)              \n"
              << "======================================================\n"
              << "  1. Adauga medicament in catalog\n"
              << "  2. Adauga lot nou in inventar\n"
              << "  3. Marcheaza un lot ca RETRAS\n"
              << "  4. Sterge lot / Elimina loturi epuizate\n"
              << "  5. Afiseaza inventarul complet\n"
              << "  6. Verifica loturi care expira in urmatoarele N zile\n"
              << "  7. Inregistreaza / actualizeaza client\n"
              << "  8. Afiseaza toti clientii si cosurile lor\n"
              << "  9. Gestioneaza cosul unui client (adauga/elimina/goleste)\n"
              << " 10. Actualizeaza reteta / bugetul unui client\n"
              << " 11. Proceseaza vanzare la casa de marcat (Checkout)\n"
              << " 12. Afiseaza raportul casei de marcat\n"
              << " 13. Afiseaza catalogul de medicamente\n"
              << " 14. Aplica reducere promotionala unui medicament\n"
              << " 15. Adauga angajat nou (echipa)\n"
              << " 16. Autentifica angajat activ\n"
              << " 17. Afiseaza echipa, fond salarii si raport specializat\n"
              << " 18. Inregistreaza activitate angajat (reteta/tura/lot/...)\n"
              << " 19. Deconecteaza angajatul activ\n"
              << "  0. Iesire\n"
              << "------------------------------------------------------\n";
}