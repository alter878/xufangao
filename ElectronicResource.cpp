#include "ElectronicResource.h"

#include <iostream>
#include <ostream>
#include <utility>

ElectronicResource::ElectronicResource(std::string i, std::string n, int t,
                                       std::string f, std::string u)
    : Resource(std::move(i), std::move(n), t),
      format(std::move(f)),
      url(std::move(u)) {
}

void ElectronicResource::display() const {
    std::cout << "【" << typeName() << "】\n";
    printCommon();
    std::cout << "格式：" << format << "\n"
              << "链接：" << url << "\n"
              << "----------------------\n";
}

void ElectronicResource::saveExtra(std::ostream& os) const {
    os << '|' << format << '|' << url;
}
