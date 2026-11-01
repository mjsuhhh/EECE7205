// EECE 2560 Mini Project — Airport record (the BST payload).
// MyungJin Suh

#ifndef AIRPORT_H
#define AIRPORT_H

#include <string>

class Airport {
public:
    std::string name;
    std::string city;
    std::string country;
    std::string iata;       // three-letter key
    std::string icao;
    double latitude;
    double longitude;

    Airport();
    Airport(const std::string& name, const std::string& city,
            const std::string& country, const std::string& iata,
            const std::string& icao, double latitude, double longitude);

    // "BOS General Edward Lawrence Logan International Airport, Boston, United States"
    std::string label() const;
};

#endif
