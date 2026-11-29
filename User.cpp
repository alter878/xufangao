#include "User.h"

#include <ostream>
#include <stdexcept>
#include <utility>

User::User(std::string i, std::string n)
    : id(std::move(i)), name(std::move(n)) {
    if (id.empty()) {
        throw std::invalid_argument("用户编号不能为空");
    }
}

const std::string& User::getId() const { return id; }
const std::string& User::getName() const { return name; }

bool User::addBorrowed(const std::string& resourceId, int n) {
    if (resourceId.empty() || n <= 0) return false;
    borrowed[resourceId] += n;
    return true;
}

bool User::removeBorrowed(const std::string& resourceId, int n) {
    auto it = borrowed.find(resourceId);
    if (it == borrowed.end()) return false;
    if (n <= 0 || n > it->second) return false;   // 不允许悄悄吞掉超量归还

    it->second -= n;
    if (it->second == 0) {
        borrowed.erase(it);
    }
    return true;
}

int User::getBorrowedCount(const std::string& resourceId) const {
    auto it = borrowed.find(resourceId);
    return it == borrowed.end() ? 0 : it->second;
}

const std::map<std::string, int>& User::getBorrowed() const {
    return borrowed;
}

void User::save(std::ostream& os) const {
    os << typeTag() << '|' << id << '|' << name;
    saveExtra(os);
    os << '\n';
}

Student::Student(std::string i, std::string n, std::string c)
    : User(std::move(i), std::move(n)), className(std::move(c)) {
}

void Student::saveExtra(std::ostream& os) const {
    os << '|' << className;
}

const std::string& Student::getClassName() const { return className; }

Teacher::Teacher(std::string i, std::string n, std::string d)
    : User(std::move(i), std::move(n)), department(std::move(d)) {
}

void Teacher::saveExtra(std::ostream& os) const {
    os << '|' << department;
}

const std::string& Teacher::getDepartment() const { return department; }
