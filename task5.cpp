#include <iostream>
#include <string>
#include <deque>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

enum LogLevel {
    LOG_NORMAL,
    LOG_WARNING,
    LOG_ERROR
};

class Log {
public:
    static Log* Instance() {
        static Log instance;
        return &instance;
    }

    Log(const Log&)            = delete;
    Log& operator=(const Log&) = delete;

    void message(LogLevel level, const std::string& text) {
        Event e;
        e.level = level;
        e.text  = text;
        e.time  = std::chrono::system_clock::now();

        if (m_events.size() == kCapacity) m_events.pop_front();
        m_events.push_back(std::move(e));
    }

    void print() const {
        std::cout << "----- last " << m_events.size() << " events -----\n";
        for (const auto& e : m_events) {
            auto t = std::chrono::system_clock::to_time_t(e.time);
            std::tm tm{};
        #ifdef _WIN32
            localtime_s(&tm, &t);
        #else
            localtime_r(&t, &tm);
        #endif
            std::cout << '[' << std::put_time(&tm, "%Y-%m-%d %H:%M:%S") << "] "
                      << levelStr(e.level) << ": " << e.text << '\n';
        }
        std::cout << "------------------------------\n";
    }

private:
    Log() = default;

    struct Event {
        std::chrono::system_clock::time_point time;
        LogLevel                              level;
        std::string                           text;
    };

    static constexpr std::size_t kCapacity = 10;
    std::deque<Event> m_events;

    static const char* levelStr(LogLevel l) {
        switch (l) {
            case LOG_NORMAL:  return "NORMAL ";
            case LOG_WARNING: return "WARNING";
            case LOG_ERROR:   return "ERROR  ";
        }
        return "?      ";
    }
};

int main() {
    Log* log = Log::Instance();

    log->message(LOG_NORMAL,  "program loaded");
    log->message(LOG_NORMAL,  "config read from file");
    log->message(LOG_WARNING, "memory usage is high");
    log->message(LOG_NORMAL,  "user signed in");
    log->message(LOG_ERROR,   "error happens! help me!");

    for (int i = 0; i < 8; ++i)
        log->message(LOG_NORMAL, "event #" + std::to_string(i));

    log->print();
    return 0;
}
