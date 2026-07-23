#include <iostream>
#include <vector>
#include <string>
#include <map>
using namespace std;

enum class CarType { Private, Truck, Bus };

class CarTypeUtils {
public:
    static string toString(CarType type) {
        switch (type) {
            case CarType::Private: return "Private";
            case CarType::Truck:   return "Truck";
            case CarType::Bus:     return "Bus";
        }
        return "Unknown";
    }
};

struct Observation {
    string plateNumber;
    string date;
    CarType carType;
    int speed;
    bool seatbeltFastened;
};

struct Violation {
    string description;
    int fee;
};

class IRule {
public:
    virtual ~IRule() = default;

    virtual bool check(const Observation& obs, Violation& outViolation) const = 0;

    virtual string name() const = 0;
};

class SpeedLimitRule : public IRule {
public:
    SpeedLimitRule(CarType carType, int maxSpeed, int fee)
        : carType_(carType), maxSpeed_(maxSpeed), fee_(fee) {}

    bool check(const Observation& obs, Violation& outViolation) const override {
        if (obs.carType == carType_ && obs.speed > maxSpeed_) {
            outViolation.description = "speed of " + to_string(obs.speed) +
                                        " exceeded max allowed " + to_string(maxSpeed_);
            outViolation.fee = fee_;
            return true;
        }
        return false;
    }

    string name() const override {
        return CarTypeUtils::toString(carType_) + " speed limit (" + to_string(maxSpeed_) + ")";
    }

private:
    CarType carType_;
    int maxSpeed_;
    int fee_;
};

class SeatbeltRule : public IRule {
public:
    explicit SeatbeltRule(int fee) : fee_(fee) {}

    bool check(const Observation& obs, Violation& outViolation) const override {
        if (!obs.seatbeltFastened) {
            outViolation.description = "Seatbelt not fastned";
            outViolation.fee = fee_;
            return true;
        }
        return false;
    }

    string name() const override {
        return "Seatbelt not fastened";
    }

private:
    int fee_;
};

class Fine {
public:
    string plateNumber;
    string date;
    vector<Violation> violations;

    int totalAmount() const {
        int total = 0;
        for (const auto& v : violations) total += v.fee;
        return total;
    }

    void print() const {
        cout << "Traffic for car " << plateNumber << "\n";
        cout << "Total amount: " << totalAmount() << " EGP\n";
        cout << "Violations:\n";
        for (const auto& v : violations) {
            cout << "- " << v.description << " : " << v.fee << " EGP\n";
        }
    }
};

class Radar {
public:

    void addRule(IRule* rule) {
        rules_.push_back(rule);
    }

    void evaluate(const Observation& obs, vector<pair<string, Violation>>& outViolations) const {
        for (IRule* rule : rules_) {
            Violation v;
            if (rule->check(obs, v)) {
                outViolations.push_back(make_pair(rule->name(), v));
            }
        }
    }

private:
    vector<IRule*> rules_;
};

class RadarSystem {
public:
    ~RadarSystem() {
        for (IRule* rule : ownedRules_) {
            delete rule;
        }
    }

    void addRule(IRule* rule) {
        ownedRules_.push_back(rule);
        radar_.addRule(rule);
    }

    bool processObservation(const Observation& obs, Fine& outFine) {
        vector<pair<string, Violation>> hits;
        radar_.evaluate(obs, hits);

        if (hits.empty()) {
            return false;
        }

        outFine.plateNumber = obs.plateNumber;
        outFine.date = obs.date;

        for (const auto& hit : hits) {
            const string& ruleName = hit.first;
            const Violation& violation = hit.second;
            outFine.violations.push_back(violation);
            ruleViolationCounts_[ruleName]++;
        }

        fines_.push_back(outFine);
        return true;
    }

    void printAllFines() const {
        cout << "=== All Fines ===\n";
        for (const auto& fine : fines_) {
            cout << fine.plateNumber << " : " << fine.totalAmount() << " EGP\n";
        }
    }

    void printAllViolatedRules() const {
        cout << "=== Violated Rules (count) ===\n";
        for (const auto& entry : ruleViolationCounts_) {
            cout << entry.first << " : " << entry.second << "\n";
        }
    }

private:
    Radar radar_;
    vector<IRule*> ownedRules_;
    vector<Fine> fines_;
    map<string, int> ruleViolationCounts_;
};

int main() {
    RadarSystem system;

    system.addRule(new SpeedLimitRule(CarType::Truck, 60, 300));
    system.addRule(new SpeedLimitRule(CarType::Private, 80, 300));
    system.addRule(new SpeedLimitRule(CarType::Bus, 70, 300));
    system.addRule(new SeatbeltRule(100));

    vector<Observation> observations = {
        {"ABC1234", "2026-07-20", CarType::Private, 94, false},
        {"XYZ5678", "2026-07-21", CarType::Truck,    55, true},
        {"LMN9999", "2026-07-23", CarType::Bus,      85, true},
        {"QRS4321", "2026-07-23", CarType::Private,  60, true},
        {"TRK0007", "2026-07-23", CarType::Truck,    75, false},
    };

    for (const auto& obs : observations) {
        Fine fine;
        if (system.processObservation(obs, fine)) {
            fine.print();
            cout << "\n";
        }
    }

    system.printAllFines();
    cout << "\n";
    system.printAllViolatedRules();

    return 0;
}