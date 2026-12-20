#include "BazaDateSQLite.hpp"
#include "BonFiscal.hpp"
#include "CasaDeMarcat.hpp"
#include "Client.hpp"
#include "Inventar.hpp"
#include "Lot.hpp"
#include "Medicament.hpp"
#include "Meniu.hpp"
#include "Utils.hpp"

#include <exception>
#include <iomanip>
#include <iostream>
#include <optional>
#include <string>

int main() {
    try {
        std::string fisierDb = citesteLinie("Fisier baza de date SQLite (ex: farmacie.db sau :memory:): ");
        std::string numeFarmacie = citesteLinie("Nume farmacie: ");

        BazaDateSQLite db(fisierDb);
        Inventar inventar(db);
        CasaDeMarcat casa(db, numeFarmacie);

        std::cout << "Conectat cu succes: " << db << "\n";

        bool ruleaza = true;
        while (ruleaza) {
            afiseazaMeniuPrincipal();
            int optiune = citesteInt("Alege optiunea: ", 0, 13);

            try {
                switch (optiune) {
                    case 0: {
                        ruleaza = false;
                        std::cout << "Oprire program. Date salvate in: " << db.getCaleFisier() << "\n";
                        break;
                    }

                    case 1: {
                        std::cout << "\n--- Adaugare medicament in catalog ---\n";
                        Medicament med = citesteMedicamentDinCin();
                        int id = db.asiguraMedicament(med);
                        std::cout << "  [OK] Salvat in catalog cu ID #" << id << ": " << med << "\n";
                        break;
                    }

                    case 2: {
                        std::cout << "\n--- Adaugare lot nou in inventar ---\n";
                        std::string numarLot = citesteLinie("  Numar lot: ");
                        int modSelectie = citesteInt(
                            "  Selectie medicament (1 = existent din catalog dupa ID, 2 = introduc medicament nou): ",
                            1, 2);

                        std::optional<Medicament> medAles;
                        if (modSelectie == 1) {
                            int idMed = citesteInt("  ID medicament din catalog: ", 1, 1000000);
                            medAles = db.cautaMedicamentDupaId(idMed);
                        } else {
                            medAles = citesteMedicamentDinCin();
                        }

                        int cantitate = citesteInt("  Cantitate cutii in lot: ", 1, 1000000);
                        auto dataExp = citesteData("  Data expirare (YYYY-MM-DD): ");
                        bool retras = citesteBool("  Lotul este marcat ca retras? (1 = Da, 0 = Nu): ");

                        Lot lot(numarLot, cantitate, dataExp, *medAles, retras);
                        inventar.adaugaLot(lot);
                        std::cout << "  [OK] Lot salvat in SQLite: " << lot << "\n";
                        break;
                    }

                    case 3: {
                        std::cout << "\n--- Retragere lot ---\n";
                        std::string nr = citesteLinie("  Numar lot de retras: ");
                        inventar.retrageLot(nr);
                        std::cout << "  [OK] Lotul #" << nr << " a fost marcat ca RETRAS.\n";
                        break;
                    }

                    case 4: {
                        std::cout << "\n--- Stergere loturi ---\n";
                        int mod = citesteInt("  Mod (1 = sterge un lot dupa numar, 2 = elimina toate loturile epuizate): ", 1, 2);
                        if (mod == 1) {
                            std::string nr = citesteLinie("  Numar lot de sters: ");
                            inventar.stergeLot(nr);
                            std::cout << "  [OK] Lotul #" << nr << " a fost sters.\n";
                        } else {
                            int sterse = inventar.eliminaLoturiEpuizate();
                            std::cout << "  [OK] Loturi epuizate eliminate: " << sterse << "\n";
                        }
                        break;
                    }

                    case 5: {
                        std::cout << "\n" << inventar << "\n";
                        break;
                    }

                    case 6: {
                        int zile = citesteInt("  Numar de zile pentru alerta expirare: ", 0, 3650);
                        auto aproapeExp = inventar.getStocuriAproapeExpirate(zile);
                        if (aproapeExp.empty()) {
                            std::cout << "  Niciun lot activ nu expira in urmatoarele " << zile << " zile.\n";
                        } else {
                            std::cout << "  [!] Loturi care expira in urmatoarele " << zile << " zile:\n";
                            for (const auto& l : aproapeExp) {
                                std::cout << "    ! " << l << "\n";
                            }
                        }
                        break;
                    }

                    case 7: {
                        std::cout << "\n--- Inregistrare / Actualizare client ---\n";
                        std::string id = citesteLinie("  ID client: ");
                        std::string nume = citesteLinie("  Nume complet client: ");
                        double buget = citesteDouble("  Buget disponibil (RON): ", 0.0, 1000000.0);
                        bool cnas = citesteBool("  Este asigurat CNAS? (1 = Da, 0 = Nu): ");
                        bool reteta = citesteBool("  Detine reteta medicala valida? (1 = Da, 0 = Nu): ");
                        double fidelitate = citesteDouble("  Reducere card fidelitate (0 - 100%): ", 0.0, 100.0);

                        Client client(db, id, nume, buget, cnas, reteta, fidelitate);
                        std::cout << "  [OK] Client salvat in SQLite:\n" << client << "\n";
                        break;
                    }

                    case 8: {
                        std::cout << "\n--- Lista clienti din SQLite ---\n";
                        auto clienti = Client::getTotiClientii(db);
                        if (clienti.empty()) {
                            std::cout << "  [Nu exista clienti inregistrati]\n";
                        } else {
                            for (const auto& c : clienti) {
                                std::cout << c << "\n------------------------------------------------------\n";
                            }
                        }
                        break;
                    }

                    case 9: {
                        std::cout << "\n--- Gestionare cos cumparaturi ---\n";
                        std::string idClient = citesteLinie("  ID client: ");
                        Client client = Client::incarcaDinDB(db, idClient);

                        int act = citesteInt("  Actiune (1 = adauga in cos, 2 = elimina din cos, 3 = goleste cos): ", 1, 3);
                        if (act == 1 || act == 2) {
                            int idMed = citesteInt("  ID medicament din catalog: ", 1, 1000000);
                            Medicament med = db.cautaMedicamentDupaId(idMed);
                            int cant = citesteInt("  Cantitate: ", 1, 10000);

                            if (act == 1) {
                                client.adaugaInCos(med, cant);
                                std::cout << "  [OK] Produs adaugat in cos.\n";
                            } else {
                                client.eliminaDinCos(med, cant);
                                std::cout << "  [OK] Produs eliminat din cos.\n";
                            }
                        } else {
                            client.golesteCos();
                            std::cout << "  [OK] Cosul clientului a fost golit.\n";
                        }

                        std::cout << client << "\n";
                        break;
                    }

                    case 10: {
                        std::cout << "\n--- Actualizare date client ---\n";
                        std::string idClient = citesteLinie("  ID client: ");
                        Client client = Client::incarcaDinDB(db, idClient);

                        bool reteta = citesteBool("  Are reteta medicala valida? (1 = Da, 0 = Nu): ");
                        client.setAreRetetaValida(reteta);

                        double supliment = citesteDouble("  Suma de adaugat la buget (0 daca nu): ", 0.0, 1000000.0);
                        if (supliment > 0.0) {
                            client.adaugaBuget(supliment);
                        }

                        std::cout << "  [OK] Client actualizat:\n" << client << "\n";
                        break;
                    }

                    case 11: {
                        std::cout << "\n--- Procesare vanzare (Checkout) ---\n";
                        std::string idClient = citesteLinie("  ID client pentru incasare: ");
                        Client client = Client::incarcaDinDB(db, idClient);

                        BonFiscal bon = casa.proceseazaVanzare(client, inventar);
                        std::cout << "\n" << bon;

                        // Demonstratie Rule of Three pe bonul emis
                        BonFiscal copieArhiva(bon);
                        BonFiscal backup = bon;
                        backup = copieArhiva;
                        std::cout << "  [Arhiva] Bon #" << backup.getNumarBon()
                                  << " copiat (" << backup.getNumarLinii()
                                  << " linii) | Buget ramas client: "
                                  << std::fixed << std::setprecision(2) << client.getBuget() << " RON\n";
                        break;
                    }

                    case 12: {
                        std::cout << "\n" << casa << "\n";
                        break;
                    }

                    case 13: {
                        for (const auto& mc : db.getToateMedicamentele()) {
                            std::cout << "\n" << mc << "\n";
                        }
                        break;
                    }
                }
            } catch (const IesireDinProgram&) {
                throw;
            } catch (const std::exception& e) {
                std::cout << "\n  [EROARE OPERATIUNE] " << e.what() << "\n";
            }
        }
    } catch (const IesireDinProgram&) {
        std::cout << "\nFlux std::cin incheiat. Oprire program.\n";
    } catch (const std::exception& ex) {
        std::cerr << "Eroare fatala: " << ex.what() << "\n";
        return 1;
    }

    return 0;
}