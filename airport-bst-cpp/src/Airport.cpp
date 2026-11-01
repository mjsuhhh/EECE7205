#include "Airport.h"

Airport::Airport()
    : latitude(0.0), longitude(0.0) {}

Airport::Airport(const std::string& name, const std::string& city,
                 const std::string& country, const std::string& iata,
                 const std::string& icao, double latitude, double longitude)
    : name(name), city(city), country(country), iata(iata), icao(icao),
      latitude(latitude), longitude(longitude) {}

std::string Airport::label() const {
    return iata + " " + name + ", " + city + ", " + country;
}
