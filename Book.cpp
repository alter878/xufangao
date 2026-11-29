#include "Book.h"

#include <iostream>
#include <ostream>
#include <utility>

Book::Book(std::string i, std::string n, int t, std::string a, std::string s)
    : Resource(std::move(i), std::move(n), t),
      author(std::move(a)),
      isbn(std::move(s)) {
}

void Book::display() const {
    std::cout << "【" << typeName() << "】\n";
    printCommon();
    std::cout << "作者：" << author << "\n"
              << "ISBN：" << isbn << "\n"
              << "----------------------\n";
}

void Book::saveExtra(std::ostream& os) const {
    os << '|' << author << '|' << isbn;
}
