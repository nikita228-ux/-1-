#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <cmath>
#include <cctype>

using namespace std;

double myStod(const string& s) {
    double result = 0.0;
    double sign = 1.0;
    size_t i = 0;
    if (i < s.size() && s[i] == '-') { sign = -1.0; i++; }
    else if (i < s.size() && s[i] == '+') { i++; }
    while (i < s.size() && isdigit((unsigned char)s[i])) {
        result = result * 10 + (s[i] - '0');
        i++;
    }
    if (i < s.size() && s[i] == '.') {
        i++;
        double frac = 0.1;
        while (i < s.size() && isdigit((unsigned char)s[i])) {
            result += (s[i] - '0') * frac;
            frac *= 0.1;
            i++;
        }
    }
    return result * sign;
}

struct Waypoint {
    int id = 0;
    double x = 0.0, y = 0.0, z = 0.0;
    double speed = 0.0;
    string description;
};

class WaypointManager {
private:
    vector<Waypoint> waypoints;
    string filename;
    size_t currentIndex;

public:
    WaypointManager(const string& fname) : filename(fname), currentIndex(0) {}

    void addWaypoint(int id, double x, double y, double z,
        double speed, const string& desc) {
        waypoints.push_back({ id, x, y, z, speed, desc });
    }

    bool saveRoute() {
        ofstream fout(filename);
        if (!fout.is_open()) {
            cerr << "Ошибка открытия файла для записи!\n";
            return false;
        }
        for (const auto& w : waypoints) {
            fout << w.id << "," << w.x << "," << w.y << ","
                << w.z << "," << w.speed << "," << w.description << "\n";
        }
        fout.close();
        return true;
    }

    bool loadRoute() {
        ifstream fin(filename);
        if (!fin.is_open()) {
            cerr << "Ошибка открытия файла для чтения!\n";
            return false;
        }
        waypoints.clear();
        currentIndex = 0;
        string line;
        while (getline(fin, line)) {
            if (line.empty()) continue;
            stringstream ss(line);
            string val;
            Waypoint w;
            getline(ss, val, ','); w.id = stoi(val);
            getline(ss, val, ','); w.x = myStod(val);
            getline(ss, val, ','); w.y = myStod(val);
            getline(ss, val, ','); w.z = myStod(val);
            getline(ss, val, ','); w.speed = myStod(val);
            getline(ss, val, ','); w.description = val;
            waypoints.push_back(w);
        }
        fin.close();
        return true;
    }

    double calculateTotalDistance() {
        double dist = 0.0;
        for (size_t i = 1; i < waypoints.size(); i++) {
            double dx = waypoints[i].x - waypoints[i - 1].x;
            double dy = waypoints[i].y - waypoints[i - 1].y;
            double dz = waypoints[i].z - waypoints[i - 1].z;
            dist += sqrt(dx * dx + dy * dy + dz * dz);
        }
        return dist;
    }

    Waypoint getNextWaypoint() {
        if (currentIndex < waypoints.size()) {
            return waypoints[currentIndex];
        }
        return { -1, 0.0, 0.0, 0.0, 0.0, "End" };
    }

    bool checkWaypointReached(double x, double y, double z, double threshold = 5.0) {
        if (currentIndex >= waypoints.size()) return false;
        const Waypoint& w = waypoints[currentIndex];
        double dx = w.x - x;
        double dy = w.y - y;
        double dz = w.z - z;
        double dist = sqrt(dx * dx + dy * dy + dz * dz);
        if (dist <= threshold) {
            cout << "Достигнута точка: " << w.description << "\n";
            currentIndex++;
            return true;
        }
        return false;
    }

    void printRoute() {
        cout << "Маршрут загружен: " << waypoints.size() << " точек\n";
        cout << "Общее расстояние: " << calculateTotalDistance() << " метров\n";
        if (!waypoints.empty()) {
            cout << "Текущая точка: " << waypoints[0].description<< " (" << waypoints[0].x << ", " << waypoints[0].y
                << ", " << waypoints[0].z << ")\n";
        }
        if (waypoints.size() > 1) {
            cout << "Следующая точка: " << waypoints[1].description
                << " (" << waypoints[1].x << ", " << waypoints[1].y
                << ", " << waypoints[1].z << ")\n";
        }
    }
};

int main() {
    setlocale(LC_ALL, "RU");
    WaypointManager manager("waypoints.txt");

    manager.addWaypoint(1, 0.0, 0.0, 100.0, 25.0, "Start");
    manager.addWaypoint(2, 100.0, 50.0, 150.0, 30.0, "CheckpointA");
    manager.addWaypoint(3, 200.0, 100.0, 200.0, 35.0, "CheckpointB");

    manager.saveRoute();
    cout << "Маршрут сохранён в waypoints.txt\n\n";

    manager.loadRoute();
    manager.printRoute();

    cout << "\nПроверка достижения точек:\n";
    cout << "Проверяем (0, 0, 100): " << (manager.checkWaypointReached(0.0, 0.0, 100.0) ? "да" : "нет") << "\n";
    cout << "Проверяем (50, 25, 125): " << (manager.checkWaypointReached(50.0, 25.0, 125.0) ? "да" : "нет") << "\n";
    cout << "Проверяем (100, 50, 150): " << (manager.checkWaypointReached(100.0, 50.0, 150.0) ? "да" : "нет") << "\n";

    return 0;
}