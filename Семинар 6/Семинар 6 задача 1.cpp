#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cmath>
#include <sstream>
#include <iomanip>


using namespace std;
struct TrajectoryPoint {
    double x, y, z;   
    double speed;     
    double time;     
};

class TrajectoryLogger {
private:
    string filename;
    vector<TrajectoryPoint> points;

public:
    TrajectoryLogger(const string& fname) : filename(fname) {}

    void addPoint(double x, double y, double z,
        double speed, double time) {
        points.push_back({ x, y, z, speed, time });
    }

    bool saveToCSV() {
        ofstream fout(filename);
        if (!fout.is_open()) {
            cerr << "Ошибка открытия файла для записи!\n";
            return false;
        }

        fout << "time,x,y,z,speed\n";

        fout << fixed << setprecision(1);

        for (const auto& p : points) {
            fout << p.time << "," << p.x << "," << p.y << ","<< p.z << "," << p.speed << "\n";
        }
        fout.close();
        return fout.good();
    }

    bool loadFromCSV() {
        ifstream fin(filename);
        if (!fin.is_open()) {
            cerr << "Ошибка открытия файла для чтения!\n";
            return false;
        }

        string header;
        getline(fin, header);

        points.clear();
        string line;

     
        while (std::getline(fin, line)) {
            stringstream ss(line);   
            std::string val;
            TrajectoryPoint p;

           
            getline(ss, val, ','); p.time = stod(val);
            getline(ss, val, ','); p.x = stod(val);
            getline(ss, val, ','); p.y = stod(val);
            getline(ss, val, ','); p.z = stod(val);
            getline(ss, val, ','); p.speed = stod(val);

            points.push_back(p);
        }
        fin.close();
        return true;
    }

    double calculateTotalDistance() {
        double dist = 0.0;
        for (size_t i = 1; i < points.size(); ++i) {
            double dx = points[i].x - points[i - 1].x;
            double dy = points[i].y - points[i - 1].y;
            double dz = points[i].z - points[i - 1].z;
            dist += sqrt(dx * dx + dy * dy + dz * dz);
        }
        return dist;
    }

    double findMaxSpeed() {
        double maxV = 0.0;
        for (const auto& p : points)
            if (p.speed > maxV) maxV = p.speed;
        return maxV;
    }

    void printStatistics() {
        cout << "Всего точек: " << points.size() << "\n";
        cout << "Общее расстояние: " << calculateTotalDistance() << " м\n";
        cout << "Максимальная скорость: "<< findMaxSpeed() << " м/с\n";
    }
};
int main() {
    setlocale(LC_ALL, "RU");
    TrajectoryLogger logger("trajectory.csv");

    logger.addPoint(10.5, 20.3, 100.0, 25.0, 0.0);
    logger.addPoint(15.2, 25.1, 105.0, 27.5, 1.5);
    logger.addPoint(20.8, 30.7, 110.0, 30.0, 3.0);

 
    if (logger.saveToCSV())
       cout << "Траектория сохранена в trajectory.csv\n";

    if (logger.loadFromCSV())
        logger.printStatistics();

    return 0;
}