#pragma once

#include <iostream>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

class Graph {
public:
    void addEdge(int first, int second, int time);
    bool hasLocation(int location) const;
    bool toggleEdges(const std::vector<std::pair<int, int>> &roads);
    std::string edgeStatus(int first, int second) const;
    bool isConnected(int first, int second) const;
    std::map<int, int> shortestPaths(int start, std::map<int, int> &previous) const;
    int zoneCost(int start, const std::set<int> &locations) const;

private:
    struct Edge {
        int time;
        bool open;
    };

    std::map<int, std::map<int, Edge>> neighbors;
};

class CampusCompass {
public:
    bool ParseCSV(const std::string &edgesPath, const std::string &classesPath);
    bool ParseCommand(const std::string &command, std::ostream &out = std::cout);

private:
    struct Course {
        int location;
        int start;
        int end;
    };

    struct Student {
        std::string name;
        int residence;
        std::set<std::string> classes;
    };

    Graph graph;
    std::map<std::string, Course> courses;
    std::map<std::string, Student> students;

    bool hasCourse(const std::string &code) const;
    bool insertStudent(const std::string &id, const Student &student);
    bool removeStudent(const std::string &id);
    bool dropClass(const std::string &id, const std::string &code);
    bool replaceClass(const std::string &id, const std::string &oldCode,
                      const std::string &newCode);
    int removeClass(const std::string &code);
    void printShortestEdges(const Student &student, std::ostream &out) const;
    void printStudentZone(const Student &student, std::ostream &out) const;
    bool verifySchedule(const Student &student, std::ostream &out) const;
};
