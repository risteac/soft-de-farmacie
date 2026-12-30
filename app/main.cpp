#include "Angajat.hpp"
#include "BazaDateSQLite.hpp"
#include "BonFiscal.hpp"
#include "CasaDeMarcat.hpp"
#include "Client.hpp"
#include "EchipaFarmacie.hpp"
#include "Exceptii.hpp"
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
        const std::string fisierDb = citesteLinie("Fisier baza de date SQLite (ex: farmacie.db sau :memory:): ");
        const std::string numeFarmacie = citesteLinie("Nume farmacie: ");

        BazaDateSQLite db(fisierDb);
        Inventar inventar(db);
        EchipaFarmacie echipa(db);
        CasaDeMarcat casa(db, numeFarmacie);

        std::cout << "Conectat cu succes: " << db << "\n"
                  << "Nota: pentru operatiuni de stoc/vanzare, adauga si autentifica un angajat (15-16).\n";

        bool ruleaza = true;
        while (ruleaza) {
            afiseazaMeniuPrincipal();
            const int optiune = citesteInt("Alege optiunea: ", 0, 19);

            try {
                switch (optiune) {
                    case 0: {
                        ruleaza = false;
                        std::cout << "Oprire program. Date salvate in: " << db.getCaleFisier() << "\n";
                        break;
                    }

                    case 1: {
                        std::cout << "\n--- Adaugare medicament in catalog ---\n";
                        const Medicament med = citesteMedicamentDinCin();
                        const int id = db.asiguraMedicament(med);
                        std::cout << "  [OK] Salvat in catalog cu ID #" << id << ": " << med << "\n";
                        break;
                    }

                    case 2: {
                        std::cout << "\n--- Adaugare lot nou in inventar ---\n";
                        echipa.verificaPermisiuneStoc();
                        const std::string numarLot = citesteLinie("  Numar lot: ");
                        const int modSelectie = citesteInt(
                            "  Selectie medicament (1 = existent din catalog dupa ID, 2 = introduc medicament nou): ",
                            1, 2);

                        std::optional<Medicament> medAles;
                        if (modSelectie == 1) {
                            const int idMed = citesteInt("  ID medicament din catalog: ", 1, 1000000);
                            medAles = db.cautaMedicamentDupaId(idMed);
                        } else {
                            medAles = citesteMedicamentDinCin();
                        }

                        const int cantitate = citesteInt("  Cantitate cutii in lot: ", 1, 1000000);
                        const auto dataExp = citesteData("  Data expirare (YYYY-MM-DD): ");
                        const bool retras = citesteBool("  Lotul este marcat ca retras? (1 = Da, 0 = Nu): ");

                        const Lot lot(numarLot, cantitate, dataExp, *medAles, retras);
                        TranzactieSQLite tranzactie(db);
                        inventar.adaugaLot(lot);
                        const bool bonusLot = echipa.inregistreazaLotLaAngajatActiv();
                        tranzactie.commit();

                        std::cout << "  [OK] Lot salvat in SQLite: " << lot << "\n";
                        if (bonusLot) {
                            std::cout << "  [OK] Bonus lot contabilizat pentru logistician.\n";
                        } else {
                            std::cout << "  [Info] Lot receptionat fara bonus per lot (rolul activ nu este LOGISTICIAN).\n";
                        }
                        break;
                    }

                    case 3: {
                        std::cout << "\n--- Retragere lot ---\n";
                        echipa.verificaPermisiuneStoc();
                        const std::string nr = citesteLinie("  Numar lot de retras: ");
                        inventar.retrageLot(nr);
                        std::cout << "  [OK] Lotul #" << nr << " a fost marcat ca RETRAS.\n";
                        break;
                    }

                    case 4: {
                        std::cout << "\n--- Stergere loturi ---\n";
                        echipa.verificaPermisiuneStoc();
                        const int mod = citesteInt(
                            "  Mod (1 = sterge un lot dupa numar, 2 = elimina toate loturile epuizate): ", 1, 2);
                        if (mod == 1) {
                            const std::string nr = citesteLinie("  Numar lot de sters: ");
                            inventar.stergeLot(nr);
                            std::cout << "  [OK] Lotul #" << nr << " a fost sters.\n";
                        } else {
                            const int sterse = inventar.eliminaLoturiEpuizate();
                            std::cout << "  [OK] Loturi epuizate eliminate: " << sterse << "\n";
                        }
                        break;
                    }

                    case 5: {
                        std::cout << "\n" << inventar << "\n";
                        break;
                    }

                    case 6: {
                        const int zile = citesteInt("  Numar de zile pentru alerta expirare: ", 0, 3650);
                        const auto aproapeExp = inventar.getStocuriAproapeExpirate(zile);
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
                        const std::string id = citesteLinie("  ID client: ");
                        const std::string nume = citesteLinie("  Nume complet client: ");
                        const double buget = citesteDouble("  Buget disponibil (RON): ", 0.0, 1000000.0);
                        const bool cnas = citesteBool("  Este asigurat CNAS? (1 = Da, 0 = Nu): ");
                        const bool reteta = citesteBool("  Detine reteta medicala valida? (1 = Da, 0 = Nu): ");
                        const double fidelitate = citesteDouble("  Reducere card fidelitate (0 - 100%): ", 0.0, 100.0);

                        const Client client(db, id, nume, buget, cnas, reteta, fidelitate);
                        std::cout << "  [OK] Client salvat in SQLite:\n" << client << "\n";
                        break;
                    }

                    case 8: {
                        std::cout << "\n--- Lista clienti din SQLite ---\n";
                        const auto clienti = Client::getTotiClientii(db);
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
                        const std::string idClient = citesteLinie("  ID client: ");
                        Client client = Client::incarcaDinDB(db, idClient);

                        const int act = citesteInt(
                            "  Actiune (1 = adauga in cos, 2 = elimina din cos, 3 = goleste cos): ", 1, 3);
                        if (act == 1 || act == 2) {
                            const int idMed = citesteInt("  ID medicament din catalog: ", 1, 1000000);
                            const Medicament med = db.cautaMedicamentDupaId(idMed);
                            const int cant = citesteInt("  Cantitate: ", 1, 10000);

                            if (act == 1) {
                                const bool eraDeja = client.getCos().contineMedicament(med);
                                client.adaugaInCos(med, cant);
                                std::cout << (eraDeja ? "  [OK] Cantitate cumulata in cos.\n"
                                                      : "  [OK] Produs adaugat in cos.\n");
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
                        const std::string idClient = citesteLinie("  ID client: ");
                        Client client = Client::incarcaDinDB(db, idClient);

                        const bool reteta = citesteBool("  Are reteta medicala valida? (1 = Da, 0 = Nu): ");
                        client.setAreRetetaValida(reteta);

                        const double supliment = citesteDouble("  Suma de adaugat la buget (0 daca nu): ", 0.0, 1000000.0);
                        if (supliment > 0.0) {
                            client.adaugaBuget(supliment);
                        }

                        std::cout << "  [OK] Client actualizat:\n" << client << "\n";
                        break;
                    }

                    case 11: {
                        std::cout << "\n--- Procesare vanzare (Checkout) ---\n";
                        const std::string idClient = citesteLinie("  ID client pentru incasare: ");
                        Client client = Client::incarcaDinDB(db, idClient);

                        const BonFiscal bon = casa.proceseazaVanzare(client, inventar, echipa);
                        std::cout << "\n" << bon;

                        BonFiscal copieArhiva(bon);
                        BonFiscal backup = bon;
                        backup = copieArhiva;
                        std::cout << "  [Arhiva] Bon #" << backup.getNumarBon()
                                  << " | Client: " << backup.getNumeClient()
                                  << " | Achitat: " << std::fixed << std::setprecision(2)
                                  << backup.getTotalDePlata() << " RON"
                                  << " | Buget ramas client: " << client.getBuget() << " RON\n";
                        if (backup.getTotalDePlata() >= 500.0) {
                            std::cout << "  [!] Bon de valoare mare (> 500 RON) - pastreaza copia semnata.\n";
                        }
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

                    case 14: {
                        std::cout << "\n--- Reducere promotionala medicament ---\n";
                        const int idMed = citesteInt("  ID medicament din catalog: ", 1, 1000000);
                        const double procent = citesteDouble("  Procent reducere (0 - 100): ", 0.0, 100.0);
                        const Medicament actualizat = db.aplicaReducereMedicament(idMed, procent);
                        std::cout << "  [OK] Pret actualizat in catalog: " << actualizat << "\n";
                        break;
                    }

                    case 15: {
                        std::cout << "\n--- Adaugare angajat nou ---\n";
                        const auto roluri = FabricaAngajati::getRoluriDisponibile();
                        if (roluri.empty()) {
                            throw EroareValidareDate("Nu exista roluri de angajati inregistrate!");
                        }
                        for (std::size_t i = 0; i < roluri.size(); ++i) {
                            std::cout << "  " << i << ". " << roluri[i] << "\n";
                        }
                        const int idx = citesteInt("  Alege rolul: ", 0, static_cast<int>(roluri.size()) - 1);
                        auto ang = FabricaAngajati::creeazaDinConsola(roluri[idx]);
                        const Angajat* ptr = ang.get();
                        echipa.adaugaAngajat(std::move(ang));
                        std::cout << "  [OK] Inregistrat: " << *ptr << "\n";
                        break;
                    }

                    case 16: {
                        std::cout << "\n--- Autentificare angajat activ ---\n";
                        const std::string idAng = citesteLinie("  ID angajat (ex: ANG-1): ");
                        echipa.autentifica(idAng);
                        std::cout << "  [OK] Angajat autentificat: " << idAng << "\n";
                        break;
                    }

                    case 17: {
                        std::cout << "\n" << echipa << "\n";
                        echipa.afiseazaRaportSpecializat(std::cout);

                        // Verificare copy-and-swap pe EchipaFarmacie
                        EchipaFarmacie copie = echipa;
                        EchipaFarmacie backup(db);
                        backup = copie;
                        break;
                    }

                    case 18: {
                        std::cout << "\n--- Inregistrare activitate angajat ---\n";
                        const std::string idAng = citesteLinie("  ID angajat: ");
                        echipa.inregistreazaActivitateAngajat(idAng);
                        std::cout << "  [OK] Activitate inregistrata si salvata in SQLite.\n";
                        break;
                    }
                    case 19: {
                        echipa.deconecteaza();
                        std::cout << "  [OK] Angajatul activ a fost deconectat.\n";
                        break;
                    }
                }
            } catch (const IesireDinProgram&) {
                throw;
            } catch (const EroareAutorizare& e) {
                std::cout << "\n  [EROARE AUTORIZARE] " << e.what() << "\n";
            } catch (const EroareStoc& e) {
                std::cout << "\n  [EROARE STOC] " << e.what() << "\n";
            } catch (const EroareValidareDate& e) {
                std::cout << "\n  [EROARE VALIDARE] " << e.what() << "\n";
            } catch (const EroareBazaDate& e) {
                std::cout << "\n  [EROARE BAZA DATE] " << e.what() << "\n";
            } catch (const EroareFarmacie& e) {
                std::cout << "\n  [EROARE FARMACIE] " << e.what() << "\n";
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