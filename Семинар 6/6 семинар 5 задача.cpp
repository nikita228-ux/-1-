#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <map>

using namespace std;

struct ValidationRule {
    double min_val;
    double max_val;
};

class DataValidator {
private:
    map<string, ValidationRule> rules;
    vector<string> errors;
    int totalChecks = 0;
    int passedChecks = 0;

public:
    void addValidationRule(const string& field, double min_val, double max_val) {
        rules[field] = { min_val, max_val };
    }

    bool validateCoordinates(double x, double y, double z) {
        totalChecks++;
        bool isValid = true;
        if (rules.count("z") && z > rules["z"].max_val) {
            errors.push_back("Координаты: ОШИБКА - высота " +
                to_string(z) + " превышает максимум " + to_string(rules["z"].max_val));
            isValid = false;
        }
        if (isValid) passedChecks++;
        return isValid;
    }

    bool validateSpeed(double speed) {
        totalChecks++;
        bool isValid = true;
        if (rules.count("speed") && speed > rules["speed"].max_val) {
            errors.push_back("Скорость: ОШИБКА - скорость " +
                to_string(speed) + " превышает максимум " + to_string(rules["speed"].max_val));
            isValid = false;
        }
        if (isValid) passedChecks++;
        return isValid;
    }

    bool validateAcceleration(double acceleration) {
        totalChecks++;
        bool isValid = true;
        if (rules.count("accel") && acceleration > rules["accel"].max_val) {
            errors.push_back("Ускорение: ОШИБКА - ускорение " +
                to_string(acceleration) + " превышает максимум " + to_string(rules["accel"].max_val));
            isValid = false;
        }
        if (isValid) passedChecks++;
        return isValid;
    }

    double getValidationScore() {
        if (totalChecks == 0) return 0.0;
        return 100.0 * passedChecks / totalChecks;
    }

    void generateValidationReport() {
        ofstream fout("validation_report.txt");
        if (!fout.is_open()) {
            cerr << "Ошибка создания отчета!\n";
            return;
        }
        fout << "Отчет валидации:\n";
        for (const auto& err : errors) {
            fout << err << "\n";
        }
        fout << "Общий результат: " << getValidationScore() << "% данных валидны\n";
        fout.close();
        cout << "Отчет сохранен в validation_report.txt\n";
    }
};

int main() {
    setlocale(LC_ALL, "RU");
    DataValidator validator;

    validator.addValidationRule("z", 0.0, 5000.0);
    validator.addValidationRule("speed", 0.0, 300.0);
    validator.addValidationRule("accel", 0.0, 20.0);

    validator.validateCoordinates(5000.5, 3000.2, 10000.0);
    validator.validateSpeed(350.0);
    validator.validateAcceleration(25.0);

    validator.generateValidationReport();

    return 0;
}