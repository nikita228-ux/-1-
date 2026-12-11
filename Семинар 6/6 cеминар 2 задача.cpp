#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <algorithm>
#include <iomanip>

using namespace std;

struct Target {
    int id = 0;
    string name = "";
    double x = 0, y = 0, z = 0;
    double priority = 0;
    double distance = 0;
};

class TargetManager {
private:
    vector<Target> targets;
    string filename;

public:
    TargetManager(const string& fname = "targets.txt") : filename(fname) {}

    void addTarget(int id, const string& name, double x, double y, double z, double priority, double distance) {
        auto it = find_if(targets.begin(), targets.end(), [id](const Target& t) {
            return t.id == id;
            });
        if (it != targets.end()) {
            cout << "Цель с ID=" << id << " уже существует, обновление данных" << endl;
            *it = { id, name, x, y, z, priority, distance };
        }
        else {
            targets.push_back({ id, name, x, y, z, priority, distance });
        }
    }

    bool removeTarget(int target_id) {
        auto it = find_if(targets.begin(), targets.end(), [target_id](const Target& t) {
            return t.id == target_id;
            });
        if (it != targets.end()) {
            targets.erase(it);
            return true;
        }
        return false;
    }

    void removeDuplicates() {
        sort(targets.begin(), targets.end(), [](const Target& a, const Target& b) {
            return a.id < b.id;
            });
        targets.erase(unique(targets.begin(), targets.end(),
            [](const Target& a, const Target& b) {
                return a.id == b.id;
            }), targets.end());
    }

    void saveTargetsToFile() {
        ofstream fout(filename);
        if (!fout.is_open()) {
            cerr << "Ошибка открытия файла для записи" << endl;
            return;
        }
        for (const auto& t : targets) {
            fout << t.id << "," << t.name << ","
                << t.x << "," << t.y << "," << t.z << ","
                << t.priority << "," << t.distance << "\n";
        }
        fout.close();
    }

    void loadTargetsFromFile() {
        ifstream fin(filename);
        if (!fin.is_open()) {
            cerr << "Ошибка открытия файла " << filename << endl;
            return;
        }
        targets.clear();
        string line;
        while (getline(fin, line)) {
            if (line.empty()) continue;
            stringstream ss(line);
            string token;
            Target t;
            getline(ss, token, ','); t.id = stoi(token);
            getline(ss, t.name, ',');
            getline(ss, token, ','); t.x = stod(token);
            getline(ss, token, ','); t.y = stod(token);
            getline(ss, token, ','); t.z = stod(token);
            getline(ss, token, ','); t.priority = stod(token);
            getline(ss, token, ','); t.distance = stod(token);
            targets.push_back(t);
        }
        fin.close();
    }

    vector<Target> getHighPriorityTargets(double min_priority) {
        vector<Target> result;
        copy_if(targets.begin(), targets.end(), back_inserter(result),
            [min_priority](const Target& t) { return t.priority >= min_priority; });
        return result;
    }

    void sortByDistance() {
        auto compareByDistance = [](const Target& a, const Target& b) {
            return a.distance < b.distance;
            };
        sort(targets.begin(), targets.end(), compareByDistance);
    }

    void printTargets() const {
        cout << "Цели в системе:" << endl;
        for (const auto& t : targets) {
            cout << "ID: " << t.id << ", " << t.name
                << ", Position:(" << t.x << ", " << t.y << ", " << t.z << ")"
                << ", Priority: " << t.priority
                << ", Distance: " << t.distance << endl;
        }
    }
};

void createTestFile(const string& filename) {
    ofstream fout(filename);
    fout << "1,Name1,100.5,200.3,50.0,0.8,1500.0\n";
    fout << "2,Name2,150.2,180.7,300.0,0.9,2000.0\n";
    fout << "3,Name3,50.0,50.0,10.0,0.1,500.0\n";
    fout.close();
    cout << "Создан тестовый файл " << filename << endl;
}

int main() {
    setlocale(LC_CTYPE, "Russian");
    setlocale(LC_NUMERIC, "C");

    string filename = "targets.txt";

    ifstream test(filename);
    if (!test.is_open()) {
        createTestFile(filename);
    }
    test.close();

    TargetManager manager(filename);

    manager.loadTargetsFromFile();
    manager.removeDuplicates();
    manager.printTargets();
    cout << endl;

    manager.addTarget(4, "Name4", 200.0, 100.0, 20.0, 0.7, 1800.0);
    manager.saveTargetsToFile();
    manager.printTargets();
    cout << endl;

    cout << "Цели с приоритетом >= 0.8:" << endl;
    auto high = manager.getHighPriorityTargets(0.8);
    for (const auto& t : high) {
        cout << "ID: " << t.id << ", " << t.name << ", Priority: " << t.priority << endl;
    }
    cout << endl;

    manager.sortByDistance();
    cout << "После сортировки по расстоянию:" << endl;
    manager.printTargets();
    cout << endl;

    manager.removeTarget(2);
    cout << "После удаления цели с ID=2:" << endl;
    manager.printTargets();

    return 0;
}