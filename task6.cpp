#include <iostream>
#include <string>
#include <vector>
#include <iomanip>

struct Checkpoint {
    std::string name;
    double      latitude;
    double      longitude;
    bool        mandatory;
    double      penalty;
};

class CheckpointBuilder {
public:
    virtual ~CheckpointBuilder() = default;
    virtual void begin()                                = 0;
    virtual void add(int index, const Checkpoint& cp)   = 0;
    virtual void end()                                  = 0;
};

class TextReportBuilder : public CheckpointBuilder {
public:
    void begin() override {
        std::cout << "=== Список КП (текстовый отчёт) ===\n";
    }
    void add(int index, const Checkpoint& cp) override {
        std::cout << index << ". " << cp.name
                  << "  (lat=" << std::fixed << std::setprecision(4) << cp.latitude
                  << ", lon="  << cp.longitude << ")  ";
        if (cp.mandatory) std::cout << "незачёт СУ";
        else              std::cout << "штраф: " << cp.penalty << " ч.";
        std::cout << '\n';
    }
    void end() override {
        std::cout << "===================================\n\n";
    }
};

class TotalPenaltyBuilder : public CheckpointBuilder {
public:
    void begin() override            { m_total = 0.0; }
    void add(int, const Checkpoint& cp) override {
        if (!cp.mandatory) m_total += cp.penalty;
    }
    void end() override              {}
    double total() const             { return m_total; }
private:
    double m_total = 0.0;
};

class CheckpointDirector {
public:
    void setBuilder(CheckpointBuilder* b) { m_builder = b; }

    void process(const std::vector<Checkpoint>& cps) {
        if (!m_builder) return;
        m_builder->begin();
        for (std::size_t i = 0; i < cps.size(); ++i)
            m_builder->add(static_cast<int>(i + 1), cps[i]);
        m_builder->end();
    }
private:
    CheckpointBuilder* m_builder = nullptr;
};

int main() {
    std::vector<Checkpoint> route = {
        { "Старт",      55.7558,  37.6173, true,  0.0 },
        { "КП-1 лес",   55.7600,  37.6200, false, 0.5 },
        { "КП-2 брод",  55.7700,  37.6300, true,  0.0 },
        { "КП-3 болото",55.7800,  37.6400, false, 1.5 },
        { "КП-4 гора",  55.7850,  37.6450, false, 0.75},
        { "Финиш",      55.7900,  37.6500, true,  0.0 },
    };

    CheckpointDirector director;

    TextReportBuilder tb;
    director.setBuilder(&tb);
    director.process(route);

    TotalPenaltyBuilder pb;
    director.setBuilder(&pb);
    director.process(route);
    std::cout << "Суммарный штраф по необязательным КП: "
              << pb.total() << " ч.\n";

    return 0;
}
