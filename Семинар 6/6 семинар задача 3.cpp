#include <iostream>
#include <fstream>
#include <vector>
#include <string>

using namespace std;

struct TelemetryData {
    double time;
    double altitude;
    double speed;
    double heading;
    double fuel;
};

class TelemetryLogger {
private:
    vector<TelemetryData> buffer;
    string baseFilename;
    int fileIndex;
    size_t maxRecordsPerFile;

    string getFilename(int index) {
        string idx = to_string(index);
        while (idx.length() < 3) idx = "0" + idx;
        return baseFilename + "_" + idx + ".bin";
    }

    void writeBufferToFile() {
        if (buffer.empty()) return;

        string filename = getFilename(fileIndex);
        ofstream fout(filename, ios::binary);

        if (!fout.is_open()) {
            cerr << "Ошибка открытия файла для записи!\n";
            return;
        }

        fout.write(reinterpret_cast<const char*>(buffer.data()),
            buffer.size() * sizeof(TelemetryData));
        fout.close();

        cout << "Ротация: сохранено " << buffer.size()
            << " записей в " << filename << "\n";

        fileIndex++;
        buffer.clear();
    }

public:
    TelemetryLogger(const string& baseName, size_t maxRec = 100)
        : baseFilename(baseName), fileIndex(1), maxRecordsPerFile(maxRec) {
    }

    bool logData(double time, double altitude, double speed,
        double heading, double fuel) {
        buffer.push_back({ time, altitude, speed, heading, fuel });
        rotateFileIfNeeded();
        return true;
    }

    void rotateFileIfNeeded() {
        if (buffer.size() >= maxRecordsPerFile) {
            writeBufferToFile();
        }
    }

    vector<TelemetryData> readLogFile(const string& filename) {
        ifstream fin(filename, ios::binary);
        if (!fin.is_open()) {
            cerr << "Ошибка открытия файла для чтения!\n";
            return {};
        }

        fin.seekg(0, ios::end);
        streamsize size = fin.tellg();
        fin.seekg(0, ios::beg);

        size_t count = size / sizeof(TelemetryData);
        vector<TelemetryData> data(count);

        fin.read(reinterpret_cast<char*>(data.data()), size);
        fin.close();
        return data;
    }

    void printLogSummary() {
        string filename = getFilename(1);
        auto data = readLogFile(filename);

        if (data.empty()) {
            cout << "Файл " << filename << " пуст или не найден.\n";
            return;
        }

        double maxAlt = data[0].altitude;
        for (const auto& d : data) {
            if (d.altitude > maxAlt) maxAlt = d.altitude;
        }

        cout << "\nСводка по " << filename << ":\n";
        cout << "Всего записей: " << data.size() << "\n";
        cout << "Максимальная высота: " << maxAlt << " м\n";
    }

    ~TelemetryLogger() {
        writeBufferToFile();
    }
};

int main() {
    setlocale(LC_ALL, "RU");
    TelemetryLogger logger("telemetry", 2);

    logger.logData(0.0, 100.0, 25.0, 45.0, 80.0);
    logger.logData(1.0, 105.0, 27.0, 46.0, 79.5);
    logger.logData(2.0, 110.0, 29.0, 47.0, 79.0);

    logger.printLogSummary();

    auto data = logger.readLogFile("telemetry_001.bin");
    cout << "\nДанные из telemetry_001.bin:\n";
    for (const auto& d : data) {
        cout << "Time: " << d.time << ", Alt: " << d.altitude
            << ", Speed: " << d.speed << ", Head: " << d.heading
            << ", Fuel: " << d.fuel << "\n";
    }

    return 0;
}