#pragma once
#include <string>

class Logger {
public:
    static Logger& get();
    void log(const std::string& msg);
private:
    Logger();
    ~Logger() = default;
};
