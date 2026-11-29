#include "Resource.h"

#include <iostream>
#include <ostream>
#include <stdexcept>
#include <utility>

Resource::Resource(std::string i, std::string n, int t)
    : id(std::move(i)), name(std::move(n)), total(t), borrowed(0) {
    if (id.empty()) {
        throw std::invalid_argument("资源编号不能为空");
    }
    if (t < 0) {
        throw std::invalid_argument("资源总量不能为负数");
    }
}

const std::string& Resource::getId() const { return id; }
const std::string& Resource::getName() const { return name; }
int Resource::getTotal() const { return total; }
int Resource::getBorrowed() const { return borrowed; }
int Resource::getAvailable() const { return total - borrowed; }

bool Resource::addStock(int n) {
    if (n <= 0) return false;
    total += n;
    return true;
}

bool Resource::reduceStock(int n) {
    // 关键不变量：已借出的副本不能再被“减少库存”扣掉
    if (n <= 0 || n > total - borrowed) return false;
    total -= n;
    return true;
}

bool Resource::borrow(int n) {
    if (n <= 0 || n > getAvailable()) return false;
    borrowed += n;
    return true;
}

bool Resource::returnRes(int n) {
    if (n <= 0 || n > borrowed) return false;
    borrowed -= n;
    return true;
}

void Resource::printCommon() const {
    std::cout << "编号：" << id << "\n"
              << "名称：" << name << "\n"
              << "总量：" << total << "\n"
              << "已借出：" << borrowed << "\n"
              << "可借：" << getAvailable() << "\n";
}

void Resource::save(std::ostream& os) const {
    os << typeTag() << '|' << id << '|' << name << '|' << total;
    saveExtra(os);
    os << '\n';
}
