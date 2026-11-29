#include "Magazine.h"

#include <iostream>
#include <ostream>
#include <utility>

Magazine::Magazine(std::string i, std::string n, int t,
                   std::string is, std::string p)
    : Resource(std::move(i), std::move(n), t),
      issue(std::move(is)),
      publisher(std::move(p)) {
}

void Magazine::display() const {
    std::cout << "【" << typeName() << "】\n";
    printCommon();
    std::cout << "期号：" << issue << "\n"
              << "出版社：" << publisher << "\n"
              << "----------------------\n";
}

void Magazine::saveExtra(std::ostream& os) const {
    os << '|' << issue << '|' << publisher;
}
