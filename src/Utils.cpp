#include "Utils.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>

std::chrono::year_month_day dataCurentaSistema() {
    return std::chrono::floor<std::chrono::days>(std::chrono::system_clock::now());
}

std::string formatData(const std::chrono::year_month_day& d) {
    std::ostringstream oss;
    oss << std::setfill('0')
        << std::setw(4) << static_cast<int>(d.year()) << "-"
        << std::setw(2) << static_cast<unsigned>(d.month()) << "-"
        << std::setw(2) << static_cast<unsigned>(d.day());
    return oss.str();
}

// ISO 8601
std::chrono::year_month_day parseData(const std::string& iso) {
    if (iso.size() != 10 || iso[4] != '-' || iso[7] != '-') {
        throw std::invalid_argument("Format data invalid (asteptat YYYY-MM-DD): " + iso);
    }
    int an = std::stoi(iso.substr(0, 4));
    unsigned luna = static_cast<unsigned>(std::stoi(iso.substr(5, 2)));
    unsigned zi = static_cast<unsigned>(std::stoi(iso.substr(8, 2)));
    std::chrono::year_month_day ymd{std::chrono::year{an} / std::chrono::month{luna} / std::chrono::day{zi}};
    if (!ymd.ok()) {
        throw std::invalid_argument("Data calendaristica inexistenta: " + iso);
    }
    return ymd;
}

// skip la whitespaces
std::string trim(const std::string& s) {
    std::size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    std::size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

// self explanatory
std::string toUpper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::toupper(c));
    });
    return s;
}

// self explanatory
std::string citesteLinie(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        std::string linie;
        if (!std::getline(std::cin, linie)) {
            throw IesireDinProgram();
        }
        linie = trim(linie);
        if (linie.empty()) {
            continue; // Ignora liniile goale din fisierele de input sau apasarile accidentale de Enter
        }
        return linie;
    }
}

// self explanatory
int citesteInt(const std::string& prompt, int minVal, int maxVal) {
    while (true) {
        std::string s = citesteLinie(prompt);
        try {
            std::size_t idx = 0;
            int val = std::stoi(s, &idx);
            if (idx != s.size() || val < minVal || val > maxVal) {
                std::cout << "  [!] Introdu un numar intreg intre " << minVal << " si " << maxVal << ".\n";
                continue;
            }
            return val;
        } catch (...) {
            std::cout << "  [!] Valoare numerica invalida.\n";
        }
    }
}

double citesteDouble(const std::string& prompt, double minVal, double maxVal) {
    while (true) {
        std::string s = citesteLinie(prompt);
        try {
            std::size_t idx = 0;
            double val = std::stod(s, &idx);
            if (idx != s.size() || val < minVal || val > maxVal) {
                std::cout << "  [!] Introdu un numar intre " << minVal << " si " << maxVal << ".\n";
                continue;
            }
            return val;
        } catch (...) {
            std::cout << "  [!] Valoare zecimala invalida.\n";
        }
    }
}

bool citesteBool(const std::string& prompt) {
    while (true) {
        std::string s = toUpper(citesteLinie(prompt));
        if (s == "1" || s == "DA" || s == "D" || s == "Y" || s == "YES" || s == "TRUE") return true;
        if (s == "0" || s == "NU" || s == "N" || s == "NO" || s == "FALSE") return false;
        std::cout << "  [!] Raspunde cu 1/0 sau DA/NU.\n";
    }
}

std::chrono::year_month_day citesteData(const std::string& prompt) {
    while (true) {
        std::string s = citesteLinie(prompt);
        try {
            return parseData(s);
        } catch (const std::exception& e) {
            std::cout << "  [!] " << e.what() << "\n";
        }
    }
}