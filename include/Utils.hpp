#pragma once

#include <chrono>
#include <exception>
#include <string>
#include <vector>

std::chrono::year_month_day dataCurentaSistema();
std::string formatData(const std::chrono::year_month_day& d);
std::chrono::year_month_day parseData(const std::string& iso);

std::string trim(const std::string& s);
std::string toUpper(std::string s);
std::vector<std::string> imparteCampuri(const std::string& s, char sep = '|');

struct IesireDinProgram : public std::exception {
    const char* what() const noexcept override { return "Oprire solicitata."; }
};

std::string citesteLinie(const std::string& prompt);
int citesteInt(const std::string& prompt, int minVal, int maxVal);
double citesteDouble(const std::string& prompt, double minVal, double maxVal);
bool citesteBool(const std::string& prompt);
std::chrono::year_month_day citesteData(const std::string& prompt);