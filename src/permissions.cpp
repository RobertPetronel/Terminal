#include "permissions.h"
#include <filesystem>
#include <unordered_map>
#include <vector>

namespace {
    std::unordered_map<std::string, int> owner_map;
    std::unordered_map<std::string, perm_t> mode_map;
    std::unordered_map<int, std::string> user_map;
    std::unordered_map<std::string, int> creator_map;
    std::unordered_map<std::string, long> creation_time_map;

    std::string normalize_path(const std::string& path)
    {
        return std::filesystem::path(path).lexically_normal().string();
    }
}

bool permission_is_root(int user_id)
{
    return user_id == 0;
}

void permission_set_owner(const std::string& path, int user_id)
{
    owner_map[normalize_path(path)] = user_id;
}

int permission_get_owner(const std::string& path)
{
    auto it = owner_map.find(normalize_path(path));
    return it == owner_map.end() ? -1 : it->second;
}

bool permission_can_modify(const std::string& path, int user_id)
{
    if (permission_is_root(user_id))
        return true;

    int owner = permission_get_owner(path);
    if (owner == user_id)
        return true;
    perm_t m = permission_get_mode(path);
    if ((m & PERM_OTHER_WRITE) != 0)
        return true;
    return false;
}

bool permission_can_write_in_dir(const std::string& dir_path, int user_id)
{
    if (permission_is_root(user_id))
        return true;

    int owner = permission_get_owner(dir_path);
    if (owner == user_id)
        return true;
    perm_t m = permission_get_mode(dir_path);
    if ((m & PERM_OTHER_WRITE) != 0)
        return true;
    return false;
}

void permission_remove_path_recursive(const std::string& path)
{
    std::string normalized = normalize_path(path);
    std::vector<std::string> to_remove;
    for (const auto& entry : owner_map)
    {
        const std::string& key = entry.first;
        if (key == normalized || (key.size() > normalized.size() &&
            key.substr(0, normalized.size()) == normalized && key[normalized.size()] == '/'))
            to_remove.push_back(key);
    }
    for (const std::string& key : to_remove)
        owner_map.erase(key);
}

void permission_rename_path(const std::string& old_path, const std::string& new_path)
{
    std::string normalized_old = normalize_path(old_path);
    std::string normalized_new = normalize_path(new_path);
    std::vector<std::pair<std::string, int>> updated;

    for (auto it = owner_map.begin(); it != owner_map.end(); )
    {
        const std::string& key = it->first;
        if (key == normalized_old || (key.size() > normalized_old.size() &&
            key.substr(0, normalized_old.size()) == normalized_old && key[normalized_old.size()] == '/'))
        {
            std::string suffix = key.substr(normalized_old.size());
            std::string new_key = normalized_new + suffix;
            updated.emplace_back(new_key, it->second);
            it = owner_map.erase(it);
        }
        else
        {
            ++it;
        }
    }

    for (auto& entry : updated)
        owner_map.emplace(std::move(entry.first), entry.second);
    std::vector<std::pair<std::string, perm_t>> updated_modes;
    for (auto it = mode_map.begin(); it != mode_map.end(); )
    {
        const std::string& key = it->first;
        if (key == normalized_old || (key.size() > normalized_old.size() && key.substr(0, normalized_old.size()) == normalized_old && key[normalized_old.size()] == '/'))
        {
            std::string suffix = key.substr(normalized_old.size());
            std::string new_key = normalized_new + suffix;
            updated_modes.emplace_back(new_key, it->second);
            it = mode_map.erase(it);
        }
        else
        {
            ++it;
        }
    }
    for (auto& entry : updated_modes)
        mode_map.emplace(std::move(entry.first), entry.second);
}

void permission_set_mode(const std::string& path, perm_t mode)
{
    mode_map[normalize_path(path)] = mode;
}

perm_t permission_get_mode(const std::string& path)
{
    auto it = mode_map.find(normalize_path(path));
    return it == mode_map.end() ? 0 : it->second;
}

void permission_register_user(int user_id, const std::string& name)
{
    user_map[user_id] = name;
}

std::string permission_get_username(int user_id)
{
    auto it = user_map.find(user_id);
    return it == user_map.end() ? std::string("unknown") : it->second;
}

void permission_set_metadata(const std::string& path, int creator_uid, long creation_time)
{
    std::string normalized = normalize_path(path);
    creator_map[normalized] = creator_uid;
    creation_time_map[normalized] = creation_time;
}

int permission_get_creator(const std::string& path)
{
    auto it = creator_map.find(normalize_path(path));
    return it == creator_map.end() ? -1 : it->second;
}

long permission_get_creation_time(const std::string& path)
{
    auto it = creation_time_map.find(normalize_path(path));
    return it == creation_time_map.end() ? -1 : it->second;
}
