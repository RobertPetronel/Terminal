#include "calculator.h"
#include "comenzi.h"
#include "permissions.h"
#include "logger.h"
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <filesystem>
#include <fstream>
#include <chrono>

namespace fs = std::filesystem;

namespace
{
    fs::path get_current_dir(const std::string& root_path,
        const std::string& pwd)
    {
        fs::path current(root_path);
        if (!pwd.empty() && pwd != "/")
            current /= pwd.substr(1);
        return current;
    }

    fs::path resolve_path(const std::string& root_path,
        const std::string& pwd, const std::string& target)
    {
        if (target.empty() || target == ".")
            return get_current_dir(root_path, pwd);

        fs::path target_path(target);
        if (target_path.is_absolute())
            return fs::path(root_path) / target_path.relative_path();

        return get_current_dir(root_path, pwd) / target_path;
    }

    bool is_inside_root(const fs::path& root_path,
        const fs::path& full_path)
    {
        fs::path normalized_root = root_path.lexically_normal();
        fs::path normalized_full = full_path.lexically_normal();

        auto root_it = normalized_root.begin();
        auto full_it = normalized_full.begin();

        for (; root_it != normalized_root.end() && full_it != normalized_full.end(); ++root_it, ++full_it)
        {
            if (*root_it != *full_it)
                return false;
        }

        return root_it == normalized_root.end();
    }

    std::string to_logical_pwd(const std::string& root_path,
        const fs::path& full_path)
    {
        fs::path normalized_root = fs::path(root_path).lexically_normal();
        fs::path normalized_full = full_path.lexically_normal();
        fs::path relative = normalized_full.lexically_relative(normalized_root);

        if (relative.empty() || relative == ".")
            return "/";

        std::string result = "/" + relative.generic_string();
        if (result.size() > 1 && result.back() == '/')
            result.pop_back();
        return result;
    }

    int get_current_user_id(const std::vector<std::string>& args)
    {
        if (args.size() < 4)
            return -1;
        try
        {
            return std::stoi(args[3]);
        }
        catch (...)
        {
            return -1;
        }
    }

    fs::path get_parent_dir(const fs::path& path)
    {
        if (path.has_parent_path())
            return path.parent_path();
        return path;
    }
}

std::string mkdir::run(const std::vector<std::string>& args)
{
    if (args.size() < 5)
        throw std::invalid_argument("Argumente insuficiente: trebuie sa specifici numele directorului.");

    const std::string root_path = args[0];
    const std::string pwd = args[1];
    const int uid = get_current_user_id(args);
    const std::string dir_name = args[5];
    fs::path dir_path = resolve_path(root_path, pwd, dir_name);
    fs::path parent = get_parent_dir(dir_path);

    if (!permission_is_root(uid) && !permission_can_write_in_dir(parent.string(), uid))
    {
        std::cout << "Permisiune refuzata: nu ai dreptul sa creezi in acest director." << "\n";
        return pwd;
    }

    if (fs::exists(dir_path))
        throw std::runtime_error("Directorul deja exista.");

    try
    {
        fs::create_directories(dir_path);
        permission_set_owner(dir_path.string(), uid);

        long creation_time = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        permission_set_metadata(dir_path.string(), uid, creation_time);
        Logger::get().log(std::string("mkdir ") + dir_name);
        std::cout << "Directorul \"" << dir_name << "\" a fost creat cu succes." << "\n";
    }
    catch (const std::exception& e)
    {
        throw std::runtime_error("Eroare la crearea directorului: " + std::string(e.what()));
    }
    return pwd;
}

mkdir::~mkdir() = default;

std::string ls::run(const std::vector<std::string>& args)
{
    const std::string root_path = args[0];
    const std::string pwd = args[1];
    const std::string target = (args.size() > 5) ? args[5] : ".";
    fs::path dir = resolve_path(root_path, pwd, target);

    if (fs::exists(dir) && fs::is_directory(dir))
    {
        std::cout << "Listarea continutului directorului: " << to_logical_pwd(root_path, dir) << "\n";
        for (const auto& entry : fs::directory_iterator(dir))
        {
            const auto filename = entry.path().filename().string();
            std::string owner_name = "unknown";
            int owner_uid = permission_get_owner(entry.path().string());
            if (owner_uid != -1)
                owner_name = permission_get_username(owner_uid);

            if (fs::is_directory(entry.status()))
                std::cout << "[DIR]  " << owner_name << "\t" << filename << "\n";
            else if (fs::is_regular_file(entry.status()))
                std::cout << "[FILE] " << owner_name << "\t" << filename << "\n";
            else
                std::cout << "[OTHER] " << owner_name << "\t" << filename << "\n";
        }
    }
    else
    {
        std::cout << "Directorul nu exista: " << target << "\n";
    }
    return pwd;
}
ls::~ls() {}

std::string touch::run(const std::vector<std::string>& args)
{
    if (args.size() < 5)
    {
        std::cout << "Nu a fost specificat niciun fisier.\n";
        return args[1];
    }

    const std::string root_path = args[0];
    const std::string pwd = args[1];
    const int uid = get_current_user_id(args);
    const std::string file_name = args[5];
    fs::path file_path = resolve_path(root_path, pwd, file_name);
    fs::path parent = get_parent_dir(file_path);

    if (!permission_is_root(uid) && !permission_can_write_in_dir(parent.string(), uid))
    {
        std::cout << "Permisiune refuzata: nu ai dreptul sa creezi fisierul in acest director." << "\n";
        return pwd;
    }

    if (fs::exists(file_path))
    {
        std::cout << "Fisierul deja exista.\n";
    }
    else
    {
        std::cout << "Creare fisier: " << file_name << "\n";
        std::ofstream(file_path, std::ios::trunc).close();
        permission_set_owner(file_path.string(), uid);

        long creation_time = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        permission_set_metadata(file_path.string(), uid, creation_time);
        Logger::get().log(std::string("touch ") + file_name);
    }
    return pwd;
}
touch::~touch() {}

std::string rm::run(const std::vector<std::string>& args)
{
    if (args.size() < 5)
    {
        std::cout << "Nu a fost specificat niciun fisier sau director.\n";
        return args[1];
    }

    const std::string root_path = args[0];
    const std::string pwd = args[1];
    const int uid = get_current_user_id(args);
    const std::string target_name = args[5];
    fs::path target = resolve_path(root_path, pwd, target_name);

    if (!fs::exists(target))
    {
        std::cout << "Fisierul sau directorul nu exista: " << target_name << "\n";
        return pwd;
    }

    if (!permission_can_modify(target.string(), uid))
    {
        std::cout << "Permisiune refuzata: nu ai dreptul sa stergi acest fisier sau director." << "\n";
        return pwd;
    }

    if (fs::is_directory(target))
    {
        std::cout << "Stergere director: " << target_name << "\n";
        fs::remove_all(target);
        Logger::get().log(std::string("rm -r ") + target_name);
    }
    else
    {
        std::cout << "Stergere fisier: " << target_name << "\n";
        fs::remove(target);
        Logger::get().log(std::string("rm ") + target_name);
    }

    permission_remove_path_recursive(target.string());
    return pwd;
}
rm::~rm() {}

std::string mv::run(const std::vector<std::string>& args)
{
    if (args.size() < 6)
    {
        std::cout << "Trebuie să specifici atat sursa cat și destinatia.\n";
        return args[1];
    }

    const std::string root_path = args[0];
    const std::string pwd = args[1];
    const int uid = get_current_user_id(args);
    const std::string source_name = args[5];
    const std::string dest_name = args[6];
    fs::path source = resolve_path(root_path, pwd, source_name);
    fs::path destination = resolve_path(root_path, pwd, dest_name);
    fs::path dest_parent = get_parent_dir(destination);

    if (!fs::exists(source))
    {
        std::cout << "Fisierul sursa nu exista: " << source_name << "\n";
        return pwd;
    }

    if (!permission_can_modify(source.string(), uid))
    {
        std::cout << "Permisiune refuzata: nu ai dreptul sa muti acest fisier sau director." << "\n";
        return pwd;
    }

    if (!permission_is_root(uid) && !permission_can_write_in_dir(dest_parent.string(), uid))
    {
        std::cout << "Permisiune refuzata: nu ai dreptul sa creezi in directorul destinatie." << "\n";
        return pwd;
    }

    try
    {
        fs::rename(source, destination);
        permission_rename_path(source.string(), destination.string());
        Logger::get().log(std::string("mv ") + source_name + " " + dest_name);
        std::cout << "Mutare/Redenumire fisier: " << source_name << " -> " << dest_name << "\n";
    }
    catch (const std::exception& e)
    {
        std::cout << "Eroare la mutare: " << e.what() << "\n";
    }

    return pwd;
}
mv::~mv() {}

std::string cd::run(const std::vector<std::string>& args)
{
    const std::string root_path = args[0];
    const std::string pwd = args[1];

    if (args.size() < 4)
    {
        std::cout << "Schimb directorul curent in radacina: /\n";
        return "/";
    }

    const std::string target = args[3];
    fs::path destination = resolve_path(root_path, pwd, target);
    destination = destination.lexically_normal();

    if (!fs::exists(destination) || !fs::is_directory(destination))
    {
        std::cout << "Nu am putut schimba directorul: " << target << "\n";
        return pwd;
    }

    if (!is_inside_root(root_path, destination))
    {
        std::cout << "Acces interzis: directorul este in afara radacinii." << "\n";
        return pwd;
    }

    std::string logical_pwd = to_logical_pwd(root_path, destination);
    std::cout << "Ai schimbat directorul curent in: " << logical_pwd << "\n";
    return logical_pwd;
}
cd::~cd() {}

std::string pwd_command::run(const std::vector<std::string>& args)
{
    std::cout << args[1] << "\n";
    return args[1];
}
pwd_command::~pwd_command() = default;

std::string whoami::run(const std::vector<std::string>& args)
{
    if (args.size() < 5)
        return "Utilizare: whoami\n";

    std::cout << args[4] << "\n";
    return args[1];
}

whoami::~whoami() = default;

std::string help::run(const std::vector<std::string>& args)
{
    std::cout << "Comenzi disponibile:" << "\n"
              << "  mkdir <nume>      - creeaza un director" << "\n"
              << "  ls [director]     - listeaza un director" << "\n"
              << "  cd <director>     - schimba directorul curent" << "\n"
              << "  pwd               - afiseaza directorul curent" << "\n"
              << "  whoami            - afiseaza utilizatorul curent" << "\n"
              << "  adduser <nume>    - creeaza un utilizator nou" << "\n"
              << "  su <utilizator>   - seteaza utilizatorul curent" << "\n"
              << "  chown <utilizator> <cale> - schimba proprietarul" << "\n"
              << "  chmod <a+w|a-w> <cale> - seteaza permisiuni (world write)" << "\n"
              << "  touch <fisier>    - creeaza un fisier nou" << "\n"
              << "  rm <cale>         - sterge un fisier sau director" << "\n"
              << "  mv <sursa> <dest> - muta sau redenumeste un fisier" << "\n"
              << "  help              - afiseaza aceasta lista" << "\n"
              << "  exit              - inchide aplicatia" << "\n";
    return args[1];
}
help::~help() = default;
