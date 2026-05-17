#include "logger.h"
#include <iostream>

Logger& Logger::get()
{
    static Logger instance;
    return instance;
}

Logger::Logger() {}

void Logger::log(const std::string& msg)
{
    std::cout << "[LOG] " << msg << std::endl;
}
