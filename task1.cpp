#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <sstream>
#include <algorithm>

class Group;

class User {
public:
    User(int id, const std::string& name, const std::string& info)
        : m_id(id), m_name(name), m_info(info), m_group(nullptr) {}

    int                 id()     const { return m_id; }
    const std::string&  name()   const { return m_name; }
    const std::string&  info()   const { return m_info; }
    Group*              group()  const { return m_group; }

    void setGroup(Group* g) { m_group = g; }

    void print() const;

private:
    int         m_id;
    std::string m_name;
    std::string m_info;
    Group*      m_group;
};

class Group {
public:
    explicit Group(int id) : m_id(id) {}

    int                       id()      const { return m_id; }
    const std::vector<int>&   userIds() const { return m_userIds; }

    void addUser(int userId) {
        if (std::find(m_userIds.begin(), m_userIds.end(), userId) == m_userIds.end())
            m_userIds.push_back(userId);
    }

    void removeUser(int userId) {
        m_userIds.erase(std::remove(m_userIds.begin(), m_userIds.end(), userId),
                        m_userIds.end());
    }

private:
    int              m_id;
    std::vector<int> m_userIds;
};

void User::print() const {
    std::cout << "User { id = " << m_id
              << ", name = " << m_name
              << ", info = \"" << m_info << "\""
              << ", group = ";
    if (m_group) std::cout << m_group->id();
    else         std::cout << "none";
    std::cout << " }\n";
}

class UserSystem {
public:
    ~UserSystem() {
        for (auto& p : m_users)  delete p.second;
        for (auto& p : m_groups) delete p.second;
    }

    void createUser(int id, const std::string& name, const std::string& info) {
        if (m_users.count(id)) {
            std::cout << "Error: user " << id << " already exists\n";
            return;
        }
        m_users[id] = new User(id, name, info);
        std::cout << "User " << id << " created\n";
    }

    void deleteUser(int id) {
        auto it = m_users.find(id);
        if (it == m_users.end()) {
            std::cout << "Error: no user " << id << "\n";
            return;
        }
        if (it->second->group())
            it->second->group()->removeUser(id);
        delete it->second;
        m_users.erase(it);
        std::cout << "User " << id << " deleted\n";
    }

    void allUsers() const {
        if (m_users.empty()) { std::cout << "(no users)\n"; return; }
        for (const auto& p : m_users) p.second->print();
    }

    void getUser(int id) const {
        auto it = m_users.find(id);
        if (it == m_users.end()) {
            std::cout << "Error: no user " << id << "\n";
            return;
        }
        it->second->print();
    }

    void createGroup(int id) {
        if (m_groups.count(id)) {
            std::cout << "Error: group " << id << " already exists\n";
            return;
        }
        m_groups[id] = new Group(id);
        std::cout << "Group " << id << " created\n";
    }

    void deleteGroup(int id) {
        auto it = m_groups.find(id);
        if (it == m_groups.end()) {
            std::cout << "Error: no group " << id << "\n";
            return;
        }
        for (int uid : it->second->userIds()) {
            auto u = m_users.find(uid);
            if (u != m_users.end()) u->second->setGroup(nullptr);
        }
        delete it->second;
        m_groups.erase(it);
        std::cout << "Group " << id << " deleted\n";
    }

    void allGroups() const {
        if (m_groups.empty()) { std::cout << "(no groups)\n"; return; }
        for (const auto& p : m_groups) printGroup(p.second);
    }

    void getGroup(int id) const {
        auto it = m_groups.find(id);
        if (it == m_groups.end()) {
            std::cout << "Error: no group " << id << "\n";
            return;
        }
        printGroup(it->second);
    }

    void joinGroup(int userId, int groupId) {
        auto u = m_users.find(userId);
        auto g = m_groups.find(groupId);
        if (u == m_users.end() || g == m_groups.end()) {
            std::cout << "Error: user or group not found\n";
            return;
        }
        if (u->second->group()) u->second->group()->removeUser(userId);
        u->second->setGroup(g->second);
        g->second->addUser(userId);
        std::cout << "User " << userId << " joined group " << groupId << "\n";
    }

private:
    std::unordered_map<int, User*>  m_users;
    std::unordered_map<int, Group*> m_groups;

    void printGroup(const Group* g) const {
        std::cout << "Group " << g->id() << " {\n";
        for (int uid : g->userIds()) {
            auto u = m_users.find(uid);
            std::cout << "  ";
            if (u != m_users.end()) u->second->print();
            else                    std::cout << "(missing user " << uid << ")\n";
        }
        std::cout << "}\n";
    }
};

int main() {
    UserSystem sys;
    std::string line;

    std::cout << "Доступные команды:\n"
                 "  createUser <id> <name> <info...>\n"
                 "  deleteUser <id>\n"
                 "  allUsers\n"
                 "  getUser <id>\n"
                 "  createGroup <id>\n"
                 "  deleteGroup <id>\n"
                 "  allGroups\n"
                 "  getGroup <id>\n"
                 "  joinGroup <userId> <groupId>\n"
                 "  exit\n";

    while (std::cout << "> ", std::getline(std::cin, line)) {
        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;
        if (cmd.empty()) continue;

        if (cmd == "exit" || cmd == "quit") break;
        else if (cmd == "createUser") {
            int id; std::string name; iss >> id >> name;
            std::string info, w;
            while (iss >> w) { if (!info.empty()) info += ' '; info += w; }
            sys.createUser(id, name, info);
        }
        else if (cmd == "deleteUser") { int id; iss >> id; sys.deleteUser(id); }
        else if (cmd == "allUsers")   { sys.allUsers(); }
        else if (cmd == "getUser")    { int id; iss >> id; sys.getUser(id); }
        else if (cmd == "createGroup"){ int id; iss >> id; sys.createGroup(id); }
        else if (cmd == "deleteGroup"){ int id; iss >> id; sys.deleteGroup(id); }
        else if (cmd == "allGroups")  { sys.allGroups(); }
        else if (cmd == "getGroup")   { int id; iss >> id; sys.getGroup(id); }
        else if (cmd == "joinGroup")  { int u, g; iss >> u >> g; sys.joinGroup(u, g); }
        else std::cout << "Unknown command: " << cmd << "\n";
    }
    return 0;
}
