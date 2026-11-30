#include <iostream>
#include <sstream>
#include <string>

#include "CampusCompass.h"

using namespace std;

int main() {
    CampusCompass compass;
    if (!compass.ParseCSV("data/edges.csv", "data/classes.csv")) {
        return 1;
    }

    string line;
    getline(cin, line);
    istringstream firstLine(line);
    int count;
    if (!(firstLine >> count)) {
        return 0;
    }

    for (int i = 0; i < count && getline(cin, line); i++) {
        compass.ParseCommand(line);
    }
}
