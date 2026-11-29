#include "Library.h"

#include "Book.h"
#include "ElectronicResource.h"
#include "Magazine.h"

#include <algorithm>
#include <climits>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <utility>

namespace {

std::vector<std::string> splitFields(const std::string& line) {
    std::vector<std::string> fields;
    std::size_t start = 0;
    while (true) {
        std::size_t pos = line.find('|', start);
        if (pos == std::string::npos) {
            fields.push_back(line.substr(start));
            break;
        }
        fields.push_back(line.substr(start, pos - start));
        start = pos + 1;
    }
    return fields;
}

// 只接受非负整数，且必须整串都是数字。
bool parseInt(const std::string& text, int& value) {
    try {
        std::size_t used = 0;
        long long x = std::stoll(text, &used);
        if (used != text.size() || x < 0 || x > INT_MAX) return false;
        value = static_cast<int>(x);
        return true;
    }
    catch (...) {
        return false;
    }
}

struct LoanRecord {
    std::string userId;
    std::string resourceId;
    int count;
};

} // namespace

Resource* Library::findResource(const std::string& id) {
    return const_cast<Resource*>(
        static_cast<const Library*>(this)->findResource(id));
}

const Resource* Library::findResource(const std::string& id) const {
    for (const auto& p : resources) {
        if (p->getId() == id) return p.get();
    }
    return nullptr;
}

User* Library::findUser(const std::string& id) {
    return const_cast<User*>(
        static_cast<const Library*>(this)->findUser(id));
}

const User* Library::findUser(const std::string& id) const {
    for (const auto& u : users) {
        if (u->getId() == id) return u.get();
    }
    return nullptr;
}

OpResult Library::addResource(std::unique_ptr<Resource> r) {
    if (!r) return OpResult::InvalidCount;
    if (findResource(r->getId())) return OpResult::DuplicateId;
    resources.push_back(std::move(r));
    return OpResult::Ok;
}

OpResult Library::addUser(std::unique_ptr<User> u) {
    if (!u) return OpResult::InvalidCount;
    if (findUser(u->getId())) return OpResult::DuplicateId;
    users.push_back(std::move(u));
    return OpResult::Ok;
}

void Library::showAll() const {
    if (resources.empty()) {
        std::cout << "当前没有任何资源！\n";
        return;
    }
    for (const auto& p : resources) {
        p->display();
    }
}

bool Library::showOne(const std::string& id) const {
    const Resource* p = findResource(id);
    if (!p) return false;
    p->display();
    return true;
}

OpResult Library::addQty(const std::string& id, int n) {
    if (n <= 0) return OpResult::InvalidCount;
    Resource* p = findResource(id);
    if (!p) return OpResult::NotFound;
    p->addStock(n);
    return OpResult::Ok;
}

OpResult Library::reduceQty(const std::string& id, int n) {
    if (n <= 0) return OpResult::InvalidCount;
    Resource* p = findResource(id);
    if (!p) return OpResult::NotFound;
    if (!p->reduceStock(n)) return OpResult::NotEnoughStock;
    return OpResult::Ok;
}

OpResult Library::deleteResource(const std::string& id) {
    auto it = std::find_if(resources.begin(), resources.end(),
        [&id](const std::unique_ptr<Resource>& p) {
            return p->getId() == id;
        });
    if (it == resources.end()) return OpResult::NotFound;

    // 资源自身还有借出，或任何用户仍持有该资源的借阅记录，都不允许删除。
    if ((*it)->getBorrowed() > 0) return OpResult::HasActiveLoans;
    for (const auto& u : users) {
        if (u->getBorrowedCount(id) > 0) return OpResult::HasActiveLoans;
    }

    resources.erase(it);
    return OpResult::Ok;
}

OpResult Library::borrow(const std::string& userId,
                         const std::string& resourceId, int n) {
    if (n <= 0) return OpResult::InvalidCount;

    User* u = findUser(userId);
    if (!u) return OpResult::NotFoundUser;

    Resource* r = findResource(resourceId);
    if (!r) return OpResult::NotFound;

    if (!r->borrow(n)) return OpResult::NotEnoughStock;

    // 只有库存扣减成功后才写用户记录，保证两边同步。
    u->addBorrowed(resourceId, n);
    return OpResult::Ok;
}

OpResult Library::returnLoan(const std::string& userId,
                             const std::string& resourceId, int n) {
    if (n <= 0) return OpResult::InvalidCount;

    User* u = findUser(userId);
    if (!u) return OpResult::NotFoundUser;

    Resource* r = findResource(resourceId);
    if (!r) return OpResult::NotFound;

    if (u->getBorrowedCount(resourceId) < n) {
        return OpResult::NotEnoughBorrowed;
    }
    // 防御：理论上用户记录与资源库存一致，不一致时不要破坏资源状态。
    if (!r->returnRes(n)) {
        return OpResult::NotEnoughBorrowed;
    }
    u->removeBorrowed(resourceId, n);
    return OpResult::Ok;
}

void Library::showUserBorrowed(const User& user) const {
    if (user.getBorrowed().empty()) {
        std::cout << "当前用户没有借阅记录。\n";
        return;
    }

    std::cout << "用户 " << user.getName() << "（" << user.getType()
              << "） 已借阅：\n";
    for (const auto& entry : user.getBorrowed()) {
        const Resource* r = findResource(entry.first);
        std::cout << "  " << entry.first << " "
                  << (r ? r->getName() : std::string("（资源已删除）"))
                  << "  数量: " << entry.second << "\n";
    }
}

bool Library::save(const std::string& path) const {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) return false;

    out << "# Library system 3 data v1\n";
    for (const auto& r : resources) {
        r->save(out);
    }
    for (const auto& u : users) {
        u->save(out);
    }
    // 借阅记录以用户侧为准，加载时据此重建资源已借出数量。
    for (const auto& u : users) {
        for (const auto& entry : u->getBorrowed()) {
            out << "LOAN|" << u->getId() << '|' << entry.first
                << '|' << entry.second << '\n';
        }
    }

    out.flush();
    return static_cast<bool>(out);
}

bool Library::load(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;

    std::vector<std::unique_ptr<Resource>> loadedResources;
    std::vector<std::unique_ptr<User>> loadedUsers;
    std::vector<LoanRecord> loans;

    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;

        std::vector<std::string> f = splitFields(line);
        const std::string& tag = f[0];

        try {
            if (tag == "BOOK") {
                if (f.size() != 6) return false;
                int total = 0;
                if (!parseInt(f[3], total)) return false;
                if (std::any_of(loadedResources.begin(), loadedResources.end(),
                        [&](const std::unique_ptr<Resource>& p) {
                            return p->getId() == f[1];
                        })) return false;
                loadedResources.push_back(
                    std::make_unique<Book>(f[1], f[2], total, f[4], f[5]));
            }
            else if (tag == "MAGAZINE") {
                if (f.size() != 6) return false;
                int total = 0;
                if (!parseInt(f[3], total)) return false;
                if (std::any_of(loadedResources.begin(), loadedResources.end(),
                        [&](const std::unique_ptr<Resource>& p) {
                            return p->getId() == f[1];
                        })) return false;
                loadedResources.push_back(
                    std::make_unique<Magazine>(f[1], f[2], total, f[4], f[5]));
            }
            else if (tag == "ERES") {
                if (f.size() != 6) return false;
                int total = 0;
                if (!parseInt(f[3], total)) return false;
                if (std::any_of(loadedResources.begin(), loadedResources.end(),
                        [&](const std::unique_ptr<Resource>& p) {
                            return p->getId() == f[1];
                        })) return false;
                loadedResources.push_back(
                    std::make_unique<ElectronicResource>(f[1], f[2], total, f[4], f[5]));
            }
            else if (tag == "STUDENT") {
                if (f.size() != 4) return false;
                if (std::any_of(loadedUsers.begin(), loadedUsers.end(),
                        [&](const std::unique_ptr<User>& u) {
                            return u->getId() == f[1];
                        })) return false;
                loadedUsers.push_back(
                    std::make_unique<Student>(f[1], f[2], f[3]));
            }
            else if (tag == "TEACHER") {
                if (f.size() != 4) return false;
                if (std::any_of(loadedUsers.begin(), loadedUsers.end(),
                        [&](const std::unique_ptr<User>& u) {
                            return u->getId() == f[1];
                        })) return false;
                loadedUsers.push_back(
                    std::make_unique<Teacher>(f[1], f[2], f[3]));
            }
            else if (tag == "LOAN") {
                int n = 0;
                if (f.size() != 4 || !parseInt(f[3], n) || n <= 0) return false;
                loans.push_back(LoanRecord{ f[1], f[2], n });
            }
            else {
                return false;   // 未知行类型，视为文件损坏
            }
        }
        catch (const std::exception&) {
            return false;       // 构造校验失败（空编号、负总量等）
        }
    }

    // 借阅记录最后应用，确保资源与用户都已存在。
    for (const LoanRecord& loan : loans) {
        Resource* r = nullptr;
        for (const auto& p : loadedResources) {
            if (p->getId() == loan.resourceId) { r = p.get(); break; }
        }
        User* u = nullptr;
        for (const auto& p : loadedUsers) {
            if (p->getId() == loan.userId) { u = p.get(); break; }
        }
        if (!r || !u) return false;
        if (!r->borrow(loan.count)) return false;  // 超出总量，文件不一致
        u->addBorrowed(loan.resourceId, loan.count);
    }

    resources.swap(loadedResources);
    users.swap(loadedUsers);
    return true;
}
