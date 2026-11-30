#include "CampusCompass.h"

#include <algorithm>
#include <charconv>
#include <cctype>
#include <fstream>
#include <functional>
#include <queue>
#include <sstream>

using namespace std;

namespace {
    bool isDigit(char ch) {
        return ch >= '0' && ch <= '9';
    }

    bool validId(const string &id) {
        return id.size() == 8 && all_of(id.begin(), id.end(), isDigit);
    }

    bool validName(const string &name) {
        bool hasLetter = false;
        for (char ch : name) {
            if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z')) {
                hasLetter = true;
            } else if (ch != ' ') {
                return false;
            }
        }
        return hasLetter;
    }

    bool readNumber(istream &input, int &number) {
        string token;
        if (!(input >> token)) {
            return false;
        }
        const char *end = token.data() + token.size();
        auto result = from_chars(token.data(), end, number);
        return result.ec == errc() && result.ptr == end;
    }

    bool atEnd(istream &input) {
        input >> ws;
        return input.eof();
    }

    bool printResult(bool success, ostream &out) {
        out << (success ? "successful" : "unsuccessful") << '\n';
        return success;
    }

    int timeInMinutes(const string &time) {
        int colon = static_cast<int>(time.find(':'));
        return stoi(time.substr(0, colon)) * 60 + stoi(time.substr(colon + 1));
    }
}

void Graph::addEdge(int first, int second, int time) {
    neighbors[first][second] = {time, true};
    neighbors[second][first] = {time, true};
}

bool Graph::hasLocation(int location) const {
    return neighbors.count(location) != 0;
}

string Graph::edgeStatus(int first, int second) const {
    auto roads = neighbors.find(first);
    if (roads == neighbors.end()) {
        return "DNE";
    }

    auto edge = roads->second.find(second);
    if (edge == roads->second.end()) {
        return "DNE";
    }
    return edge->second.open ? "open" : "closed";
}

bool Graph::toggleEdges(const vector<pair<int, int>> &roads) {
    // check all the roads before changing any of them
    for (auto [first, second] : roads) {
        if (edgeStatus(first, second) == "DNE") {
            return false;
        }
    }
    for (auto [first, second] : roads) {
        bool open = !neighbors.at(first).at(second).open;
        neighbors.at(first).at(second).open = open;
        neighbors.at(second).at(first).open = open;
    }
    return true;
}

bool Graph::isConnected(int first, int second) const {
    if (!hasLocation(first) || !hasLocation(second)) {
        return false;
    }
    queue<int> pending;
    set<int> visited;
    pending.push(first);
    visited.insert(first);

    while (!pending.empty()) {
        int location = pending.front();
        pending.pop();
        if (location == second) {
            return true;
        }
        for (const auto &[next, edge] : neighbors.at(location)) {
            if (edge.open && visited.insert(next).second) {
                pending.push(next);
            }
        }
    }
    return false;
}

map<int, int> Graph::shortestPaths(int start, map<int, int> &previous) const {
    map<int, int> distances;
    previous.clear();
    // the queue sorts by distance first and breaks ties by location id
    using Entry = pair<int, int>;
    priority_queue<Entry, vector<Entry>, greater<Entry>> pending;
    distances[start] = 0;
    pending.push({0, start});

    while (!pending.empty()) {
        auto [distance, location] = pending.top();
        pending.pop();
        if (distance != distances.at(location)) {
            continue;
        }

        for (const auto &[next, edge] : neighbors.at(location)) {
            if (!edge.open) {
                continue;
            }
            int newDistance = distance + edge.time;
            auto old = distances.find(next);
            if (old == distances.end() || newDistance < old->second) {
                distances[next] = newDistance;
                previous[next] = location;
                pending.push({newDistance, next});
            }
        }
    }
    return distances;
}

int Graph::zoneCost(int start, const set<int> &locations) const {
    using Entry = pair<int, int>;
    priority_queue<Entry, vector<Entry>, greater<Entry>> pending;
    set<int> visited;
    int cost = 0;
    pending.push({0, start});

    // prim's algorithm uses every open road between locations in the zone
    while (!pending.empty() && visited.size() < locations.size()) {
        auto [time, location] = pending.top();
        pending.pop();
        if (!visited.insert(location).second) {
            continue;
        }
        cost += time;
        for (const auto &[next, edge] : neighbors.at(location)) {
            if (edge.open && locations.count(next) && !visited.count(next)) {
                pending.push({edge.time, next});
            }
        }
    }
    return cost;
}

bool CampusCompass::ParseCSV(const string &edgesPath, const string &classesPath) {
    ifstream edgeFile(edgesPath);
    ifstream classFile(classesPath);
    if (!edgeFile || !classFile) {
        return false;
    }

    Graph newGraph;
    map<string, Course> newCourses;
    string line;
    getline(edgeFile, line);
    while (getline(edgeFile, line)) {
        if (line.empty() || line == "\r") {
            continue;
        }
        istringstream row(line);
        string first, second, firstName, secondName, time;
        if (!getline(row, first, ',') || !getline(row, second, ',') ||
            !getline(row, firstName, ',') || !getline(row, secondName, ',') ||
            !getline(row, time)) {
            return false;
        }
        newGraph.addEdge(stoi(first), stoi(second), stoi(time));
    }

    getline(classFile, line);
    while (getline(classFile, line)) {
        if (line.empty() || line == "\r") {
            continue;
        }
        istringstream row(line);
        string code, location, start, end;
        if (!getline(row, code, ',') || !getline(row, location, ',') ||
            !getline(row, start, ',') || !getline(row, end)) {
            return false;
        }
        newCourses[code] = {stoi(location), timeInMinutes(start), timeInMinutes(end)};
    }
    graph = move(newGraph);
    courses = move(newCourses);
    students.clear();
    return true;
}

bool CampusCompass::hasCourse(const string &code) const {
    if (code.size() != 7) {
        return false;
    }
    for (int i = 0; i < 3; i++) {
        if (code[i] < 'A' || code[i] > 'Z') {
            return false;
        }
    }
    return all_of(code.begin() + 3, code.end(), isDigit) && courses.count(code);
}

bool CampusCompass::insertStudent(const string &id, const Student &student) {
    if (!validId(id) || !validName(student.name) || !graph.hasLocation(student.residence)) {
        return false;
    }
    return students.emplace(id, student).second;
}

bool CampusCompass::removeStudent(const string &id) {
    return students.erase(id) != 0;
}

bool CampusCompass::dropClass(const string &id, const string &code) {
    auto student = students.find(id);
    if (student == students.end() || student->second.classes.erase(code) == 0) {
        return false;
    }
    if (student->second.classes.empty()) {
        students.erase(student);
    }
    return true;
}

bool CampusCompass::replaceClass(const string &id, const string &oldCode,
                                 const string &newCode) {
    auto student = students.find(id);
    if (student == students.end() || !hasCourse(newCode)) {
        return false;
    }

    auto &classes = student->second.classes;
    if (!classes.count(oldCode) || classes.count(newCode)) {
        return false;
    }
    classes.erase(oldCode);
    classes.insert(newCode);
    return true;
}

int CampusCompass::removeClass(const string &code) {
    if (!hasCourse(code)) {
        return 0;
    }
    int count = 0;
    auto student = students.begin();
    while (student != students.end()) {
        if (student->second.classes.erase(code) != 0) {
            count++;
        }
        if (student->second.classes.empty()) {
            student = students.erase(student);
        } else {
            ++student;
        }
    }
    return count;
}

void CampusCompass::printShortestEdges(const Student &student, ostream &out) const {
    map<int, int> previous;
    auto distances = graph.shortestPaths(student.residence, previous);
    out << "Time For Shortest Edges: " << student.name << '\n';
    for (const string &code : student.classes) {
        auto distance = distances.find(courses.at(code).location);
        out << code << ": " << (distance == distances.end() ? -1 : distance->second) << '\n';
    }
}

void CampusCompass::printStudentZone(const Student &student, ostream &out) const {
    map<int, int> previous;
    auto distances = graph.shortestPaths(student.residence, previous);
    set<int> locations = {student.residence};
    for (const string &code : student.classes) {
        int location = courses.at(code).location;
        if (!distances.count(location)) {
            continue;
        }
        // stop when the rest of this path is already in the zone
        while (locations.insert(location).second) {
            location = previous.at(location);
        }
    }
    out << "Student Zone Cost For " << student.name << ": "
        << graph.zoneCost(student.residence, locations) << '\n';
}

bool CampusCompass::verifySchedule(const Student &student, ostream &out) const {
    if (student.classes.size() < 2) {
        return printResult(false, out);
    }

    vector<string> schedule(student.classes.begin(), student.classes.end());
    stable_sort(schedule.begin(), schedule.end(), [this](const string &first, const string &second) {
        return courses.at(first).start < courses.at(second).start;
    });

    out << "Schedule Check for " << student.name << ":\n";
    for (size_t i = 1; i < schedule.size(); i++) {
        const Course &first = courses.at(schedule[i - 1]);
        const Course &second = courses.at(schedule[i]);
        map<int, int> previous;
        auto distances = graph.shortestPaths(first.location, previous);
        auto distance = distances.find(second.location);
        out << schedule[i - 1] << " - " << schedule[i] << ": ";
        printResult(distance != distances.end() && distance->second <= second.start - first.end, out);
    }
    return true;
}

bool CampusCompass::ParseCommand(const string &command, ostream &out) {
    istringstream input(command);
    string action, id, firstCode, secondCode;
    input >> action;

    if (action == "insert") {
        Student student;
        int count;
        input >> ws;
        if (input.get() != '"' || !getline(input, student.name, '"') ||
            !isspace(input.peek()) || !(input >> id) ||
            !readNumber(input, student.residence) || !readNumber(input, count) ||
            count < 1 || count > 6) {
            return printResult(false, out);
        }

        for (int i = 0; i < count; i++) {
            if (!(input >> firstCode) || !hasCourse(firstCode) ||
                !student.classes.insert(firstCode).second) {
                return printResult(false, out);
            }
        }
        return printResult(atEnd(input) && insertStudent(id, student), out);
    }

    if (action == "remove") {
        return printResult((input >> id) && atEnd(input) && removeStudent(id), out);
    }
    if (action == "dropClass") {
        return printResult((input >> id >> firstCode) && atEnd(input) && dropClass(id, firstCode), out);
    }
    if (action == "replaceClass") {
        return printResult((input >> id >> firstCode >> secondCode) && atEnd(input) &&
                           replaceClass(id, firstCode, secondCode), out);
    }
    if (action == "removeClass" && (input >> firstCode) && atEnd(input)) {
        int count = removeClass(firstCode);
        if (count > 0) {
            out << count << '\n';
            return true;
        }
        return printResult(false, out);
    }

    if (action == "toggleEdgesClosure") {
        int count, first, second;
        vector<pair<int, int>> roads;
        if (!readNumber(input, count) || count < 0) {
            return printResult(false, out);
        }
        for (int i = 0; i < count; i++) {
            if (!readNumber(input, first) || !readNumber(input, second)) {
                return printResult(false, out);
            }
            roads.push_back({first, second});
        }
        return printResult(atEnd(input) && graph.toggleEdges(roads), out);
    }

    if (action == "checkEdgeStatus" || action == "isConnected") {
        int first, second;
        if (!readNumber(input, first) || !readNumber(input, second) || !atEnd(input)) {
            return printResult(false, out);
        }
        if (action == "isConnected") {
            return printResult(graph.isConnected(first, second), out);
        }
        out << graph.edgeStatus(first, second) << '\n';
        return true;
    }

    if ((action == "printShortestEdges" || action == "printStudentZone" ||
         action == "verifySchedule") && (input >> id) && atEnd(input)) {
        auto student = students.find(id);
        if (student == students.end()) {
            return printResult(false, out);
        }
        if (action == "printShortestEdges") {
            printShortestEdges(student->second, out);
        } else if (action == "printStudentZone") {
            printStudentZone(student->second, out);
        } else {
            return verifySchedule(student->second, out);
        }
        return true;
    }

    return printResult(false, out);
}
