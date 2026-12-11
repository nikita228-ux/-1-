#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <algorithm>
#include <iomanip>
#include <stdexcept>

using namespace std;

class Aircraft {
private:
    double mass;
    double wing_area;
    double Cx;
    double Cy;
    double max_thrust;
    double specific_consumption;

public:
    Aircraft() : mass(0), wing_area(0), Cx(0), Cy(0), max_thrust(0), specific_consumption(0) {}

    bool loadFromFile(const string& filename) {
        ifstream fin(filename);
        if (!fin.is_open()) {
            cerr << "Ошибка открытия файла " << filename << endl;
            return false;
        }

        string line;
        while (getline(fin, line)) {
            if (line.empty() || line[0] == '#') continue;

            size_t eq_pos = line.find('=');
            if (eq_pos == string::npos) continue;

            string key = line.substr(0, eq_pos);
            string value = line.substr(eq_pos + 1);

            key.erase(0, key.find_first_not_of(" \t"));
            key.erase(key.find_last_not_of(" \t") + 1);
            value.erase(0, value.find_first_not_of(" \t"));
            value.erase(value.find_last_not_of(" \t") + 1);

            try {
                if (key == "mass") mass = stod(value);
                else if (key == "wing_area") wing_area = stod(value);
                else if (key == "Cx") Cx = stod(value);
                else if (key == "Cy") Cy = stod(value);
                else if (key == "max_thrust") max_thrust = stod(value);
                else if (key == "specific_consumption") specific_consumption = stod(value);
            }
            catch (const exception& e) {
                cerr << "Ошибка парсинга параметра " << key << ": " << e.what() << endl;
            }
        }
        fin.close();
        return true;
    }

    void printParams() const {
        cout << fixed << setprecision(4);
        cout << "=== Параметры ЛА ===" << endl;
        cout << "Масса:              " << mass << " кг" << endl;
        cout << "Площадь крыла:      " << wing_area << " м²" << endl;
        cout << "Cx (сопротивление): " << Cx << endl;
        cout << "Cy (подъемная сила):" << Cy << endl;
        cout << "Макс. тяга:         " << max_thrust << " Н" << endl;
        cout << "Уд. расход:         " << specific_consumption << " кг/(Н·ч)" << endl;
    }

    double getMass() const { return mass; }
    double getWingArea() const { return wing_area; }
    double getCx() const { return Cx; }
    double getCy() const { return Cy; }
    double getMaxThrust() const { return max_thrust; }
    double getSpecificConsumption() const { return specific_consumption; }
};

class Environment {
private:
    struct AtmosRow {
        double altitude;
        double density;
        double pressure;
    };
    vector<AtmosRow> table;

public:
    bool loadAtmosphereTable(const string& filename) {
        ifstream fin(filename);
        if (!fin.is_open()) {
            cerr << "Ошибка открытия файла " << filename << endl;
            return false;
        }

        table.clear();
        string line;
        getline(fin, line);

        while (getline(fin, line)) {
            if (line.empty()) continue;
            stringstream ss(line);
            string token;
            AtmosRow row;
            getline(ss, token, ','); row.altitude = stod(token);
            getline(ss, token, ','); row.density = stod(token);
            getline(ss, token, ','); row.pressure = stod(token);
            table.push_back(row);
        }
        fin.close();

        sort(table.begin(), table.end(), [](const AtmosRow& a, const AtmosRow& b) {
            return a.altitude < b.altitude;
            });

        return true;
    }

    double getDensity(double altitude) const {
        if (table.empty()) return 0.0;
        if (altitude <= table.front().altitude) return table.front().density;
        if (altitude >= table.back().altitude) return table.back().density;

        for (size_t i = 0; i + 1 < table.size(); ++i) {
            if (altitude >= table[i].altitude && altitude <= table[i + 1].altitude) {
                double t = (altitude - table[i].altitude) / (table[i + 1].altitude - table[i].altitude);
                return table[i].density + t * (table[i + 1].density - table[i].density);
            }
        }
        return table.back().density;
    }

    double getPressure(double altitude) const {
        if (table.empty()) return 0.0;
        if (altitude <= table.front().altitude) return table.front().pressure;
        if (altitude >= table.back().altitude) return table.back().pressure;

        for (size_t i = 0; i + 1 < table.size(); ++i) {
            if (altitude >= table[i].altitude && altitude <= table[i + 1].altitude) {
                double t = (altitude - table[i].altitude) / (table[i + 1].altitude - table[i].altitude);
                return table[i].pressure + t * (table[i + 1].pressure - table[i].pressure);
            }
        }
        return table.back().pressure;
    }

    void printTable() const {
        cout << fixed << setprecision(3);
        cout << " Таблица атмосферы:" << endl;
        cout << left << setw(12) << "Altitude(m)"
            << setw(15) << "Density(kg/m³)"
            << setw(15) << "Pressure(Pa)" << endl;
        cout << string(42, '-') << endl;
        for (const auto& row : table) {
            cout << left << setw(12) << row.altitude
                << setw(15) << row.density
                << setw(15) << row.pressure << endl;
        }
    }
};

void createAircraftFile(const string& filename) {
    ofstream fout(filename);
    fout << "mass=18400\n";
    fout << "wing_area=62\n";
    fout << "Cx=0.02\n";
    fout << "Cy=3.45\n";
    fout << "max_thrust=14500\n";
    fout << "specific_consumption=0.75\n";
    fout.close();
    cout << "Создан тестовый файл " << filename << endl;
}

void createAtmosphereFile(const string& filename) {
    ofstream fout(filename);
    fout << "altitude,density,pressure\n";
    fout << "0,1.225,101325\n";
    fout << "1000,1.112,89880\n";
    fout << "2000,1.007,79500\n";
    fout << "3000,0.909,69680\n";
    fout << "5000,0.736,54050\n";
    fout << "7000,0.590,41100\n";
    fout << "10000,0.414,26500\n";
    fout << "12000,0.312,19400\n";
    fout.close();
    cout << "Создан тестовый файл " << filename << endl;
}

int main() {
    setlocale(LC_ALL, "Russian");

    string aircraft_file = "aircraft_params.txt";
    string atmosphere_file = "atmosphere.csv";

    ifstream test1(aircraft_file);
    if (!test1.is_open()) {
        createAircraftFile(aircraft_file);
    }
    test1.close();

    ifstream test2(atmosphere_file);
    if (!test2.is_open()) {
        createAtmosphereFile(atmosphere_file);
    }
    test2.close();

    Aircraft ac;
    if (!ac.loadFromFile(aircraft_file)) {
        return 1;
    }
    ac.printParams();

    cout << endl;

    Environment env;
    if (!env.loadAtmosphereTable(atmosphere_file)) {
        return 1;
    }
    env.printTable();

    cout << endl;
    cout << "Интерполяция параметров атмосферы " << endl;
    cout << fixed << setprecision(4);

    vector<double> test_altitudes = { 0, 500, 1500, 2500, 4000, 6000, 8500, 11000 };
    cout << left << setw(12) << "Altitude(m)"
        << setw(18) << "Density(kg/m³)"
        << setw(15) << "Pressure(Pa)" << endl;
    cout << string(45, '-') << endl;

    for (double alt : test_altitudes) {
        double density = env.getDensity(alt);
        double pressure = env.getPressure(alt);
        cout << left << setw(12) << alt
            << setw(18) << density
            << setw(15) << pressure << endl;
    }

    cout << endl;
    cout << "=== Расчет аэродинамических сил на высоте 5000 м ===" << endl;
    double altitude = 5000.0;
    double velocity = 250.0;
    double rho = env.getDensity(altitude);

    double drag = 0.5 * rho * ac.getCx() * ac.getWingArea() * velocity * velocity;
    double lift = 0.5 * rho * ac.getCy() * ac.getWingArea() * velocity * velocity;

    cout << "Высота: " << altitude << " м" << endl;
    cout << "Плотность воздуха: " << rho << " кг/м³" << endl;
    cout << "Скорость: " << velocity << " м/с" << endl;
    cout << "Сила сопротивления: " << drag << " Н" << endl;
    cout << "Подъемная сила: " << lift << " Н" << endl;

    return 0;
}