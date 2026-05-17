#pragma once

#include <string>

bool permission_is_root(int user_id);
void permission_set_owner(const std::string& path, int user_id);
int permission_get_owner(const std::string& path);
bool permission_can_modify(const std::string& path, int user_id);
bool permission_can_write_in_dir(const std::string& dir_path, int user_id);
void permission_remove_path_recursive(const std::string& path);
void permission_rename_path(const std::string& old_path, const std::string& new_path);

using perm_t = int;
constexpr perm_t PERM_OTHER_WRITE = 0x1;
void permission_set_mode(const std::string& path, perm_t mode);
perm_t permission_get_mode(const std::string& path);

void permission_register_user(int user_id, const std::string& name);
std::string permission_get_username(int user_id);

void permission_set_metadata(const std::string& path, int creator_uid, long creation_time);
int permission_get_creator(const std::string& path);
long permission_get_creation_time(const std::string& path);
