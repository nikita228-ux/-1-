#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <algorithm>
#include <iomanip>

using namespace std;

void createTestFile(const string& filename) {
    ofstream fout(filename);
    fout << "time,altitude,speed,heading,fuel\n";
    fout << "0,1000,250,45,80\n";
    fout << "1,1050,255,46,79\n";
    fout << "2,-50,260,47,78\n";
    fout << "3,1100,1000,48,77\n";
    fout << "4,1150,265,49,76\n";
    fout.close();
    cout << "Создан тестовый файл " << filename << endl;
}

class TelemetryFilter {
private:
    vector<vector<string>> data;
    vector<vector<string>> filteredData;

public:
    bool loadFromCSV(const string& filename) {
        ifstream fin(filename);
        if (!fin.is_open()) {
            cerr << "Ошибка открытия файла " << filename << endl;
            return false;
        }

        string line;
        getline(fin, line);

        while (getline(fin, line)) {
            if (line.empty()) continue;
            stringstream ss(line);
            string token;
            vector<string> row;
            while (getline(ss, token, ',')) {
                row.push_back(token);
            }
            if (row.size() == 5) {
                data.push_back(row);
            }
        }
        fin.close();
        return true;
    }

    void filterData() {
        auto isValidAltitude = [](double alt) {
            return alt >= 0 && alt <= 20000;
            };
        auto isValidSpeed = [](double speed) {
            return speed >= 0 && speed <= 500;
            };
        auto isValidHeading = [](double heading) {
            return heading >= 0 && heading <= 360;
            };
        auto isValidFuel = [](double fuel) {
            return fuel >= 0 && fuel <= 100;
            };

        filteredData.clear();

        for (const auto& row : data) {
            double altitude = stod(row[1]);
            double speed = stod(row[2]);
            double heading = stod(row[3]);
            double fuel = stod(row[4]);

            if (isValidAltitude(altitude) &&
                isValidSpeed(speed) &&
                isValidHeading(heading) &&
                isValidFuel(fuel)) {
                filteredData.push_back(row);
            }
        }
    }

    bool saveToCSV(const string& filename) {
        ofstream fout(filename);
        if (!fout.is_open()) {
            cerr << "Ошибка открытия файла для записи" << endl;
            return false;
        }

        fout << "time,altitude,speed,heading,fuel\n";
        for (const auto& row : filteredData) {
            fout << row[0] << "," << row[1] << "," << row[2] << ","
                << row[3] << "," << row[4] << "\n";
        }
        fout.close();
        return true;
    }

    void printFilteredStats() const {
        cout << " Статистика фильтрации :" << endl;
        cout << "Всего записей: " << data.size() << endl;
        cout << "Валидных записей: " << filteredData.size() << endl;
        cout << "Отфильтровано: " << data.size() - filteredData.size() << endl;
        cout << "Процент валидных: "
            << fixed << setprecision(1)
            << (data.size() > 0 ? (100.0 * filteredData.size() / data.size()) : 0.0)
            << "%" << endl;
        cout << endl;

        cout << "Отфильтрованные данные:" << endl;
        cout << left << setw(8) << "Time"
            << setw(12) << "Altitude"
            << setw(10) << "Speed"
            << setw(10) << "Heading"
            << setw(10) << "Fuel" << endl;
        cout << string(50, '-') << endl;

        for (const auto& row : filteredData) {
            cout << left << setw(8) << row[0]
                << setw(12) << row[1]
                << setw(10) << row[2]
                << setw(10) << row[3]
                << setw(10) << row[4] << endl;
        }
    }
};

int main() {
    setlocale(LC_ALL, "Russian");

    string filename = "telemetry.csv";

    ifstream test(filename);
    if (!test.is_open()) {
        createTestFile(filename);
    }
    test.close();

    TelemetryFilter filter;

    if (!filter.loadFromCSV(filename)) {
        return 1;
    }

    filter.filterData();
    filter.printFilteredStats();
    filter.saveToCSV("telemetry_filtered.csv");

    cout << "\nОтфильтрованные данные сохранены в telemetry_filtered.csv" << endl;

    return 0;
}