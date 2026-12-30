#include "BonFiscal.hpp"
#include "Utils.hpp"

#include <algorithm>
#include <iomanip>

std::ostream& operator<<(std::ostream& os, const LinieBon& l) {
    os << l.numeMedicament << " (" << tipMedicamentToString(l.tip) << "): "
       << l.cantitate << " x " << std::fixed << std::setprecision(2) << l.pretUnitarFinal
       << " RON (catalog: " << l.pretUnitarCatalog << " RON) = " << l.subtotal << " RON";
    return os;
}

BonFiscal::BonFiscal(int numarBon, const std::string& numeClient, std::chrono::year_month_day dataEmitere,
                     const std::vector<LinieBon>& listaLinii, double totalBrut, double totalDePlata)
    : numarBon(numarBon),
      numeClient(numeClient),
      dataEmitere(dataEmitere),
      linii(nullptr),
      numarLinii(listaLinii.size()),
      totalBrut(totalBrut),
      totalEconomisit(std::max(0.0, totalBrut - totalDePlata)),
      totalDePlata(totalDePlata) {
    if (numarLinii > 0) {
        linii = new LinieBon[numarLinii];
        for (std::size_t i = 0; i < numarLinii; ++i) {
            linii[i] = listaLinii[i];
        }
    }
}

BonFiscal::BonFiscal(const BonFiscal& other)
    : numarBon(other.numarBon),
      numeClient(other.numeClient),
      dataEmitere(other.dataEmitere),
      linii(nullptr),
      numarLinii(other.numarLinii),
      totalBrut(other.totalBrut),
      totalEconomisit(other.totalEconomisit),
      totalDePlata(other.totalDePlata) {
    if (numarLinii > 0) {
        linii = new LinieBon[numarLinii];
        for (std::size_t i = 0; i < numarLinii; ++i) {
            linii[i] = other.linii[i];
        }
    }
}

BonFiscal& BonFiscal::operator=(const BonFiscal& other) {
    if (this == &other) return *this;

    LinieBon* liniiNoi = nullptr;
    if (other.numarLinii > 0) {
        liniiNoi = new LinieBon[other.numarLinii];
        for (std::size_t i = 0; i < other.numarLinii; ++i) {
            liniiNoi[i] = other.linii[i];
        }
    }

    delete[] linii;
    linii = liniiNoi;
    numarLinii = other.numarLinii;
    numarBon = other.numarBon;
    numeClient = other.numeClient;
    dataEmitere = other.dataEmitere;
    totalBrut = other.totalBrut;
    totalEconomisit = other.totalEconomisit;
    totalDePlata = other.totalDePlata;
    return *this;
}

BonFiscal::~BonFiscal() {
    delete[] linii;
    linii = nullptr;
}

int BonFiscal::getNumarBon() const { return numarBon; }
const std::string& BonFiscal::getNumeClient() const { return numeClient; }
std::size_t BonFiscal::getNumarLinii() const { return numarLinii; }
double BonFiscal::getTotalDePlata() const { return totalDePlata; }

std::ostream& operator<<(std::ostream& os, const BonFiscal& b) {
    os << "================ BON FISCAL #" << b.numarBon << " ================\n"
       << "Data: " << formatData(b.dataEmitere) << " | Client: " << b.numeClient << "\n"
       << "------------------------------------------------\n";
    for (std::size_t i = 0; i < b.numarLinii; ++i) {
        os << "  " << b.linii[i] << "\n";
    }
    os << "------------------------------------------------\n"
       << "Total brut:        " << std::fixed << std::setprecision(2) << b.totalBrut << " RON\n"
       << "Economie CNAS/Card:" << b.totalEconomisit << " RON\n"
       << "TOTAL ACHITAT:     " << b.totalDePlata << " RON\n"
       << "================================================\n";
    return os;
}