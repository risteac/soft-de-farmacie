#include "Exceptii.hpp"

EroareFarmacie::EroareFarmacie(const std::string& mesaj)
    : std::runtime_error(mesaj) {}

EroareFarmacie::~EroareFarmacie() = default;

EroareValidareDate::EroareValidareDate(const std::string& mesaj)
    : EroareFarmacie(mesaj) {}

EroareStoc::EroareStoc(const std::string& mesaj)
    : EroareFarmacie(mesaj) {}

EroareAutorizare::EroareAutorizare(const std::string& mesaj)
    : EroareFarmacie(mesaj) {}

EroareBazaDate::EroareBazaDate(const std::string& mesaj)
    : EroareFarmacie(mesaj) {}  