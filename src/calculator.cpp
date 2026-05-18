#include "date_fisier.h"
#include "comenzi.h"
#include "calculator.h"
#include "director.h"
#include "permissions.h"
#include "command_factory.h"
#include "logger.h"
#include "box.h"
#include <stdexcept>
#include <iostream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <cerrno>
#include <filesystem>
#include <optional>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

namespace
{
    namespace fs = std::filesystem;

    bool is_executable(const fs::path& path)
    {
        std::error_code ec;
        fs::file_status status = fs::status(path, ec);
        if (ec || !fs::exists(path, ec) || !fs::is_regular_file(path, ec))
            return false;

        fs::perms p = status.permissions();
        return (p & fs::perms::owner_exec) != fs::perms::none
            || (p & fs::perms::group_exec) != fs::perms::none
            || (p & fs::perms::others_exec) != fs::perms::none;
    }

    // Cautarea executabilului in PATH, poate returna calea completa sau std::nullopt daca nu a fost gasit
    std::optional<fs::path> find_in_path(const std::string& command)
    {
        if (command.find('/') != std::string::npos)
        {
            fs::path direct_path = command;
            if (is_executable(direct_path))
                return direct_path;
            return std::nullopt;
        }

        const char* path_env = std::getenv("PATH");
        if (!path_env)
            return std::nullopt;

        std::string path_string(path_env);
        size_t start = 0;
        while (start < path_string.size())
        {
            size_t end = path_string.find(':', start);
            if (end == std::string::npos)
                end = path_string.size();

            std::string dir = path_string.substr(start, end - start);
            if (dir.empty())
                dir = ".";

            fs::path candidate = fs::path(dir) / command;
            if (is_executable(candidate))
                return candidate;

            start = end + 1;
        }

        return std::nullopt;
    }

    // Functie pentru a scapa corect argumentele in shell (pentru a preveni interpretarea gresita a caracterelor speciale)
    std::string shell_quote(const std::string& arg)
    {
        if (arg.empty())
            return "''";

        std::string escaped = "'";
        for (char c : arg)
        {
            if (c == '\'')
                escaped += "'\"'\"'";
            else
                escaped += c;
        }
        escaped += "'";
        return escaped;
    }

    // Verifica daca bash este disponibil in sistem si returneaza calea catre el
    bool bash_available(std::string& bash_path)
    {
        auto path = find_in_path("bash");
        if (path)
        {
            bash_path = path->string();
            return true;
        }
        return false;
    }

    // Ruleaza o comanda folosind popen si returneaza output-ul sau eroarea
    std::string run_popen_command(const std::string& command)
    {
        FILE* pipe = popen(command.c_str(), "r");
        if (!pipe)
            return "Eroare la deschiderea comenzii.\n";

        char buffer[256];
        std::string result;
        while (fgets(buffer, sizeof(buffer), pipe))
            result += buffer;

        int status = pclose(pipe);
        if (status == -1)
            result += "Eroare la inchiderea procesului.\n";

        return result;
    }

    // Daca tokenul incepe cu '/', il inlocuieste cu root_dir pentru a asigura ca toate caile sunt relative la root
    std::string rootify_path_token(const std::string& token, const std::string& root_dir)
    {
        if (token.empty() || token[0] != '/')
            return token;

        if (token == "/")
            return root_dir;

        return root_dir + token;
    }

    // Imparte linia de comanda in argumente, respectand ghilimelele si caracterele de escape
    std::vector<std::string> split_command_line(const std::string& input)
    {
        std::vector<std::string> parts;
        std::string token;
        bool in_single = false;
        bool in_double = false;
        bool escaping = false;

        for (char ch : input)
        {
            if (escaping)
            {
                token += ch;
                escaping = false;
                continue;
            }
            if (ch == '\\')
            {
                escaping = true;
                continue;
            }
            if (!in_double && ch == '\'')
            {
                in_single = !in_single;
                continue;
            }
            if (!in_single && ch == '"')
            {
                in_double = !in_double;
                continue;
            }
            if (!in_single && !in_double && isspace(static_cast<unsigned char>(ch)))
            {
                if (!token.empty())
                {
                    parts.push_back(token);
                    token.clear();
                }
                continue;
            }
            token += ch;
        }

        if (!token.empty())
            parts.push_back(token);

        return parts;
    }

    // Ruleaza o comanda folosind bash pentru a beneficia de functionalitatile shell-ului (expansiune de variabile, redirectionare, etc.)
    std::string run_bash_command(const std::string& bash_path,
        const std::string& root_dir, const std::string& pwd, const std::string& command_line)
    {
        std::vector<std::string> tokens = split_command_line(command_line);
        for (std::string& token : tokens)
        {
            if (!token.empty() && token[0] == '/')
                token = rootify_path_token(token, root_dir);
        }

        std::string reconstructed;
        for (size_t i = 0; i < tokens.size(); ++i)
        {
            if (i > 0)
                reconstructed += " ";
            reconstructed += shell_quote(tokens[i]);
        }

        std::string cwd = root_dir + pwd;

        std::string shell_command = "cd " + shell_quote(cwd)
            + " && export HOME=" + shell_quote(root_dir)
            + " && export PWD=" + shell_quote(cwd)
            + " && " + reconstructed;
        
        std::string full_command = shell_quote(bash_path) +
            " -lc " + shell_quote(shell_command) + " 2>&1";
        
        return run_popen_command(full_command);
    }

    // Expandeaza variabilele de mediu din token folosind root_dir pentru ~ si PWD, si valorile din getenv pentru celelalte variabile
    std::string expand_env_vars(const std::string& token, const std::string& root_dir, const std::string& pwd)
    {
        std::string result;
        size_t i = 0;

        if (!token.empty() && token[0] == '~')
        {
            result += root_dir;
            i = 1;
        }

        while (i < token.size())
        {
            if (token[i] == '$')
            {
                i++;
                std::string name;
                if (i < token.size() && token[i] == '{')
                {
                    i++;
                    while (i < token.size() && token[i] != '}')
                        name += token[i++];
                    if (i < token.size() && token[i] == '}')
                        i++;
                }
                else
                {
                    while (i < token.size() &&
                        (std::isalnum(static_cast<unsigned char>(token[i])) ||
                        token[i] == '_'))
                        name += token[i++];
                }

                const char* value = nullptr;
                if (name == "HOME")
                    value = root_dir.c_str();
                else if (name == "PWD")
                    value = (root_dir + pwd).c_str();
                else
                    value = std::getenv(name.c_str());

                if (value)
                    result += value;
            }
            else
            {
                result += token[i++];
            }
        }

        return result;
    }

    // Ruleaza un executabil extern folosind fork si exec, redirectionand output-ul catre un pipe pentru a-l captura
    std::string run_external_executable(const fs::path& executable,
        const std::vector<std::string>& args, const std::string& root_dir,
        const std::string& pwd)
    {
        int pipefd[2];
        if (pipe(pipefd) != 0)
            return "Eroare la crearea pipe-ului: " +
                std::string(std::strerror(errno)) + "\n";

        pid_t pid = fork();
        if (pid == -1)
        {
            close(pipefd[0]);
            close(pipefd[1]);
            return "Eroare la fork: " +
                std::string(std::strerror(errno)) + "\n";
        }

        if (pid == 0)
        {
            close(pipefd[0]);
            dup2(pipefd[1], STDOUT_FILENO);
            dup2(pipefd[1], STDERR_FILENO);
            close(pipefd[1]);

            std::string cwd = root_dir + pwd;
            if (chdir(cwd.c_str()) != 0)
                _exit(127);

            setenv("PWD", cwd.c_str(), 1);
            setenv("HOME", root_dir.c_str(), 1);

            std::vector<char*> argv;
            argv.reserve(args.size() + 1);
            for (const std::string& arg : args)
                argv.push_back(const_cast<char*>(arg.c_str()));
            argv.push_back(nullptr);

            execv(executable.c_str(), argv.data());
            _exit(127);
        }

        close(pipefd[1]);
        std::string result;
        char buffer[256];
        ssize_t count;
        while ((count = read(pipefd[0], buffer, sizeof(buffer))) > 0)
            result.append(buffer, static_cast<size_t>(count));
        close(pipefd[0]);

        int status = 0;
        waitpid(pid, &status, 0);
        if (status == -1)
            result += "Eroare la inchiderea procesului.\n";

        return result;
    }
}

calculator::calculator()
    : root(), root_path(std::filesystem::current_path().string() + "/root"),
        pwd("/"), curent_user_id(0)
{
    Utilizator root_user("root", "admin");
    users[users.size()] = root_user;
    user_activ.push_back(true);

    permission_register_user(0, "root");

    root = Director("root", "root", static_cast<size_t>(std::chrono::duration_cast<std::chrono::seconds>
        (std::chrono::system_clock::now().time_since_epoch()).count()), &users[0]);
    std::filesystem::create_directory(root_path);
    permission_set_owner(root_path, 0);

    for (const std::string& name : {"mkdir","ls","cd","pwd","whoami","rm","touch","mv","help"}) {
        auto ptr = CommandFactory::create(name);
        if (ptr) comenzi[name] = std::move(ptr);
    }
}

// Navigheaza in structura de directoare pentru a gasi directorul corespunzator caii specificate,
// returnand un pointer catre el sau nullptr daca nu a fost gasit
Director* calculator::get_directory(const std::string& path)
{
    if (path == "/")
        return &root;

    Director* current_dir = &root;
    size_t pos = 0;
    size_t next_pos = path.find("/");

    while (next_pos != std::string::npos)
    {
        std::string dir_name = path.substr(pos, next_pos - pos);
        current_dir = current_dir->find_subdirectory(dir_name);
        
        if (current_dir == nullptr)
        {
            std::cout << "Directorul " << dir_name << " nu a fost găsit!" << "\n";
            return nullptr;
        }

        pos = next_pos + 1;
        next_pos = path.find("/", pos);
    }

    std::string final_dir = path.substr(pos);
    current_dir = current_dir->find_subdirectory(final_dir);

    if (current_dir == nullptr)
    {
        std::cout << "Directorul final " << final_dir << " nu a fost găsit!" << "\n";
        return nullptr;
    }

    return current_dir;
}

// Logare
void calculator::login(const char* nume)
{
    for (const auto& p : users)
    {
        int id = p.first;
        const char* uname = p.second.get_nume();
        if (uname && strcmp(uname, nume) == 0)
        {
            curent_user_id = id;
            Logger::get().log(std::string("User login: ") + nume);
            std::cout << "Logare cu success\n";
            return;
        }
    }
    Logger::get().log(std::string("Failed login attempt: ") + (nume ? nume : "(null)"));
    throw std::invalid_argument("Logare esuata, nu exista utilizator cu acel nume");
}
// Creare utilizator
void calculator::create_user(const char* nume, const char* grupa)
{
    int key = static_cast<int>(users.size());
    users[key] = Utilizator(nume, grupa);
    user_activ.push_back(true);

    permission_register_user(key, std::string(nume));

    Logger::get().log(std::string("Created user: ") + (nume ? nume : "(null)"));

    Box<std::string> b(nume ? std::string(nume) : std::string(""));
    (void)b;
}

// Rularea buclei principale a calculatorului, care citeste comenzi de la utilizator, le executa si afiseaza rezultatele
void calculator::run()
{
    std::string command_line;
    std::cout << "Bine ai venit! Introdu comenzi. Tipul 'exit' pentru a incheia.\n";
    while (true)
    {
        std::cout << this->pwd << "> ";
        std::getline(std::cin, command_line);
        std::string output = execute_command_line(command_line);
        if (!output.empty())
            std::cout << output;
        if (command_line == "exit")
            break;
    }
}

// Executa o linie de comanda, returnand output-ul sau mesajele de eroare
std::string calculator::execute_command_line(const std::string& command_line)
{
    // Curatarea inputului si normalizarea cailor.
    std::vector<std::string> tokens = split_command_line(command_line);
    for (std::string& token : tokens)
        token = expand_env_vars(token, root_path, pwd);

    if (tokens.empty())
        return std::string();

    this->history.push(command_line);

    std::string command = tokens[0];
    std::string normalized_command = command;
    std::transform(normalized_command.begin(),
        normalized_command.end(), normalized_command.begin(), ::tolower);

    // Comenzi speciale
    if (normalized_command == "exit")
        return "Iesire din aplicatie...\n";

    if (normalized_command == "su")
    {
        if (tokens.size() < 2)
            return "Utilizare: su <utilizator>\n";
        try
        {
            login(tokens[1].c_str());
            return std::string("Cont curent: ") + tokens[1] + "\n";
        }
        catch (const std::invalid_argument& e)
        {
            return std::string(e.what()) + "\n";
        }
    }

    if (normalized_command == "adduser" || normalized_command == "useradd")
    {
        if (tokens.size() < 2)
            return "Utilizare: adduser <nume> [grupa]\n";
        const char* grupa = (tokens.size() > 2) ? tokens[2].c_str() : "users";
        try
        {
            create_user(tokens[1].c_str(), grupa);
            return std::string("Utilizator creat: ") + tokens[1] + "\n";
        }
        catch (const std::exception& e)
        {
            return std::string("Eroare la creare utilizator: ") + e.what() + "\n";
        }
    }

    if (normalized_command == "chown")
    {
        if (tokens.size() < 3)
            return "Utilizare: chown <utilizator> <cale>\n";

        if (!permission_is_root(curent_user_id))
            return "Permisiune refuzata: doar root poate schimba proprietarul.\n";
        std::string owner_name = tokens[1];
        std::string path = tokens[2];

        namespace fs = std::filesystem;
        fs::path full_path;
        if (!path.empty() && path[0] == '/')
            full_path = fs::path(root_path) / fs::path(path).relative_path();
        else
            full_path = fs::path(root_path) / fs::path(pwd).relative_path() / fs::path(path);

        int target_uid = -1;
        for (const auto& p : users)
            if (p.second.get_nume() && owner_name == p.second.get_nume())
                target_uid = p.first;
        if (target_uid == -1)
            return std::string("Utilizator nu gasit: ") + owner_name + "\n";
        permission_set_owner(full_path.lexically_normal().string(), target_uid);
        Logger::get().log(std::string("chown ") + owner_name + " " + path);
        return std::string("Proprietar schimbat: ") + owner_name + "\n";
    }

    if (normalized_command == "chmod")
    {
        if (tokens.size() < 3)
            return "Utilizare: chmod <a+w|a-w> <cale>\n";
        std::string mode = tokens[1];
        std::string path = tokens[2];
        namespace fs = std::filesystem;
        fs::path full_path;
        if (!path.empty() && path[0] == '/')
            full_path = fs::path(root_path) / fs::path(path).relative_path();
        else
            full_path = fs::path(root_path) / fs::path(pwd).relative_path() / fs::path(path);

        if (!permission_is_root(curent_user_id) && permission_get_owner(full_path.lexically_normal().string()) != curent_user_id)
            return "Permisiune refuzata: nu esti proprietar.\n";
        if (mode == "a+w")
        {
            perm_t m = permission_get_mode(full_path.lexically_normal().string());
            m |= PERM_OTHER_WRITE;
            permission_set_mode(full_path.lexically_normal().string(), m);
            Logger::get().log(std::string("chmod a+w ") + path);
            return "Permisiuni actualizate: a+w\n";
        }
        else if (mode == "a-w")
        {
            perm_t m = permission_get_mode(full_path.lexically_normal().string());
            m &= ~PERM_OTHER_WRITE;
            permission_set_mode(full_path.lexically_normal().string(), m);
            Logger::get().log(std::string("chmod a-w ") + path);
            return "Permisiuni actualizate: a-w\n";
        }
        return "Mod necunoscut. Foloseste a+w sau a-w.\n";
    }

    // Comenzile normale
    std::vector<std::string> args;
    args.push_back(root_path);
    args.push_back(pwd);
    args.push_back(command);
    args.push_back(std::to_string(curent_user_id));
    const char* uname = nullptr;
    if (users.find(curent_user_id) != users.end())
        uname = users[curent_user_id].get_nume();
    args.push_back(uname ? std::string(uname) : std::string("unknown"));
    for (size_t i = 1; i < tokens.size(); ++i)
        args.push_back(tokens[i]);

    if (comenzi.find(normalized_command) != comenzi.end())
    {
        std::ostringstream captured_output;
        auto* old_buf = std::cout.rdbuf(captured_output.rdbuf());
        pwd = comenzi[normalized_command]->run(args);
        std::cout.rdbuf(old_buf);
        return captured_output.str();
    }

    std::string bash_path;
    if (bash_available(bash_path))
        return run_bash_command(bash_path, root_path, pwd, command_line);

    std::optional<fs::path> external = find_in_path(tokens[0]);
    if (external)
        return run_external_executable(*external, tokens, root_path, pwd);

    return "Comanda nu este recunoscuta: " + command + "\n";
}

calculator::~calculator()
{
    comenzi.clear();
}