#pragma once
#include <memory>
#include <string>
#include "exec.h"

class CommandFactory {
public:
    static std::unique_ptr<Executabil> create(const std::string& name);
};
