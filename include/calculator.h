#pragma once
#include <vector>
#include <unordered_map>
#include <memory>
#include <string>
#include "director.h"
#include "exec.h"
#include "history.h"

class calculator
{
	static const int root_user, root_grup;
	std::unordered_map<int, Utilizator> users;
	std::vector<bool> user_activ;
	std::unordered_map<std::string, std::unique_ptr<Executabil>> comenzi;
	Director root;
	std::string root_path, pwd;
	int curent_user_id;
	History<std::string> history;
public:
	calculator();
	void login(const char*);
	void create_user(const char*, const char*);
	void run();
	std::string execute_command_line(const std::string& command_line);
    Director* get_directory(const std::string& path);
	~calculator();
};