#include "command_factory.h"
#include "comenzi.h"
#include <algorithm>

std::unique_ptr<Executabil> CommandFactory::create(const std::string& name)
{
    std::string n = name;
    std::transform(n.begin(), n.end(), n.begin(), ::tolower);
    if (n == "mkdir") return std::make_unique<mkdir>();
    if (n == "ls") return std::make_unique<ls>();
    if (n == "cd") return std::make_unique<cd>();
    if (n == "pwd") return std::make_unique<pwd_command>();
    if (n == "whoami") return std::make_unique<whoami>();
    if (n == "rm") return std::make_unique<rm>();
    if (n == "touch") return std::make_unique<touch>();
    if (n == "mv") return std::make_unique<mv>();
    if (n == "help") return std::make_unique<help>();
    return nullptr;
}
