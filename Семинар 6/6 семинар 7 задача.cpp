#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <algorithm>
#include <cmath>
#include <iomanip>

using namespace std;

class WaypointSorter {
private:
    struct Waypoint {
        int id;
        double x, y, z;
        string name;
        double distance;
    };
    vector<Waypoint> waypoints;

public:
    bool loadWaypoints(const string& filename) {
        ifstream fin(filename);
        if (!fin.is_open()) {
            cerr << "Ошибка открытия файла " << filename << endl;
            return false;
        }
        waypoints.clear();
        string line;
        while (getline(fin, line)) {
            if (line.empty()) continue;
            stringstream ss(line);
            string token;
            Waypoint wp;
            getline(ss, token, ','); wp.id = stoi(token);
            getline(ss, token, ','); wp.x = stod(token);
            getline(ss, token, ','); wp.y = stod(token);
            getline(ss, token, ','); wp.z = stod(token);
            getline(ss, wp.name, ',');
            wp.distance = 0.0;
            waypoints.push_back(wp);
        }
        fin.close();
        return true;
    }

    void calculateDistances(double current_x, double current_y, double current_z) {
        for (auto& wp : waypoints) {
            double dx = wp.x - current_x;
            double dy = wp.y - current_y;
            double dz = wp.z - current_z;
            wp.distance = sqrt(dx * dx + dy * dy + dz * dz);
        }
    }

    void sortByDistance() {
        auto compareByDistance = [](const Waypoint& a, const Waypoint& b) {
            return a.distance < b.distance;
            };
        sort(waypoints.begin(), waypoints.end(), compareByDistance);
    }

    void saveSortedWaypoints(const string& filename) {
        ofstream fout(filename);
        if (!fout.is_open()) {
            cerr << "Ошибка открытия файла для записи" << endl;
            return;
        }
        for (const auto& wp : waypoints) {
            fout << wp.id << "," << wp.x << "," << wp.y << "," << wp.z << "," << wp.name
                << "," << fixed << setprecision(2) << wp.distance << "\n";
        }
        fout.close();
    }

    void printWaypoints() const {
        cout << left << setw(5) << "ID"
            << setw(10) << "X"
            << setw(10) << "Y"
            << setw(10) << "Z"
            << setw(15) << "Name"
            << setw(12) << "Distance" << endl;
        cout << string(62, '-') << endl;
        for (const auto& wp : waypoints) {
            cout << left << setw(5) << wp.id
                << setw(10) << wp.x
                << setw(10) << wp.y
                << setw(10) << wp.z
                << setw(15) << wp.name
                << setw(12) << fixed << setprecision(2) << wp.distance << endl;
        }
    }
};

void createTestFile(const string& filename) {
    ofstream fout(filename);
    fout << "1,1000,500,2000,CheckpointA\n";
    fout << "2,2000,1500,2500,CheckpointB\n";
    fout << "3,500,1000,1500,CheckpointC\n";
    fout << "4,3000,2000,3000,CheckpointD\n";
    fout.close();
    cout << "Создан тестовый файл " << filename << endl;
}

int main() {
    setlocale(LC_ALL, "Russian");

    string filename = "waypoints.txt";

    ifstream test(filename);
    if (!test.is_open()) {
        createTestFile(filename);
    }
    test.close();

    WaypointSorter sorter;

    if (!sorter.loadWaypoints(filename)) {
        return 1;
    }

    cout << "Исходные точки маршрута:" << endl;
    sorter.printWaypoints();

    double cur_x = 800.0, cur_y = 600.0, cur_z = 1800.0;
    cout << "\nТекущая позиция ЛА: (" << cur_x << ", " << cur_y << ", " << cur_z << ")" << endl;

    sorter.calculateDistances(cur_x, cur_y, cur_z);

    cout << "\nПосле вычисления расстояний:" << endl;
    sorter.printWaypoints();

    sorter.sortByDistance();

    cout << "\nПосле сортировки по расстоянию:" << endl;
    sorter.printWaypoints();

    sorter.saveSortedWaypoints("waypoints_sorted.txt");
    cout << "\nОтсортированные данные сохранены в waypoints_sorted.txt" << endl;

    return 0;
}