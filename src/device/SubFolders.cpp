#include "SubFolders.h"

#include <algorithm>
#include <strings.h>

namespace {

bool startsWith(const std::string &text, const std::string &with) {
    return text.size() >= with.size() && strncasecmp(text.c_str(), with.c_str(), with.size()) == 0;
}

}  // namespace

SubFolders::SubFolders(const GameSystem &system, const std::vector<Game> &games) {
    for (const std::string &dir : system.romDirs) dirs_.push_back(dir + "/");

    std::map<std::string, const Game *> first;
    for (const Game &game : games) {
        std::vector<std::string> seen;
        auto note = [&](const std::string &path) {
            for (const std::string &folder : foldersOf(path)) {
                if (std::find(seen.begin(), seen.end(), folder) != seen.end()) continue;
                seen.push_back(folder);
                ++counts_[folder];
                first.emplace(folder, &game);
            }
        };
        note(game.path);
        for (const Game::Variant &version : game.versions) note(version.path);
    }
    // In the order of the map a folder comes before its subfolders, so what is taken out here takes those along.
    for (auto it = counts_.begin(); it != counts_.end();) {
        const size_t slash = it->first.find('/');
        const std::string own = slash == std::string::npos ? it->first : it->first.substr(slash + 1);
        const std::string &name = first[it->first]->name;
        bool drop = it->second == 1 && (startsWith(name, own) || startsWith(own, name));
        if (slash != std::string::npos) {
            const auto parent = counts_.find(it->first.substr(0, slash));
            drop = drop || parent == counts_.end() || parent->second == it->second;
        }
        if (drop) it = counts_.erase(it);
        else ++it;
    }

    int loose = 0;
    for (const Game &game : games) loose += foldersOf(game).empty() ? 1 : 0;
    for (const auto &entry : counts_) {
        const size_t slash = entry.first.find('/');
        if (slash == std::string::npos) folders_.push_back({entry.first, entry.first, entry.second, std::string()});
        else folders_.push_back({entry.first, entry.first.substr(slash + 1), entry.second, entry.first.substr(0, slash)});
    }
    std::sort(folders_.begin(), folders_.end(), [](const Folder &a, const Folder &b) {
        const std::string &topA = a.parent.empty() ? a.key : a.parent, &topB = b.parent.empty() ? b.key : b.parent;
        if (topA != topB) {
            const int order = strcasecmp(topA.c_str(), topB.c_str());
            return order != 0 ? order < 0 : topA < topB;
        }
        if (a.parent.empty() != b.parent.empty()) return a.parent.empty();
        const int order = strcasecmp(a.label.c_str(), b.label.c_str());
        return order != 0 ? order < 0 : a.key < b.key;
    });
    if (!folders_.empty() && loose > 0) folders_.insert(folders_.begin(), {kLoose, std::string(), loose, std::string()});
    if (folders_.size() < 2) folders_.clear();
}

std::vector<std::string> SubFolders::foldersOf(const std::string &path) const {
    std::vector<std::string> out;
    for (const std::string &dir : dirs_) {
        if (path.compare(0, dir.size(), dir) != 0) continue;
        size_t at = dir.size();
        while (out.size() < 2) {
            const size_t end = path.find('/', at);
            if (end == std::string::npos) break;
            const std::string folder = path.substr(at, end - at);
            if (folder.size() > 4 && strcasecmp(folder.c_str() + folder.size() - 4, ".zip") == 0) break;   // "<archive>.zip/<game>"
            out.push_back(out.empty() ? label(folder) : out.front() + "/" + label(folder));
            at = end + 1;
        }
        break;
    }
    return out;
}

std::vector<std::string> SubFolders::foldersOf(const Game &game) const {
    std::vector<std::string> out;
    auto note = [&](const std::string &path) {
        for (const std::string &folder : foldersOf(path))
            if (counts_.count(folder) && std::find(out.begin(), out.end(), folder) == out.end()) out.push_back(folder);
    };
    note(game.path);
    for (const Game::Variant &version : game.versions) note(version.path);
    return out;
}

bool SubFolders::contains(const std::string &key, const Game &game) const {
    const std::vector<std::string> in = foldersOf(game);
    return key == kLoose ? in.empty() : std::find(in.begin(), in.end(), key) != in.end();
}

std::string SubFolders::label(const std::string &folder) {
    std::string out = folder;
    // Signs in front only sort a folder to the top: "_Japan", "@Mods", "#Aftermarket".
    const size_t name = out.find_first_not_of("_@# ");
    if (name != std::string::npos) out.erase(0, name);
    return out;
}
