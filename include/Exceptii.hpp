#pragma once

#include <stdexcept>
#include <string>

class EroareFarmacie : public std::runtime_error {
public:
    explicit EroareFarmacie(const std::string& mesaj);
    ~EroareFarmacie() override;
};

class EroareValidareDate : public EroareFarmacie {
public:
    explicit EroareValidareDate(const std::string& mesaj);
};

class EroareStoc : public EroareFarmacie {
public:
    explicit EroareStoc(const std::string& mesaj);
};

class EroareAutorizare : public EroareFarmacie {
public:
    explicit EroareAutorizare(const std::string& mesaj);
};

class EroareBazaDate : public EroareFarmacie {
public:
    explicit EroareBazaDate(const std::string& mesaj);
};