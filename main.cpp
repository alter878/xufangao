#include <windows.h>

#include <climits>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

#include "Book.h"
#include "ElectronicResource.h"
#include "Library.h"
#include "Magazine.h"

namespace {

const char* kDataFile = "library_data.txt";

bool readLine(std::string& line) {
    if (!std::getline(std::cin, line)) return false;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return true;
}

// 整行读取后严格解析，失败时清掉这一行，绝不会留下失效的流状态。
bool readInt(int& value) {
    std::string text;
    while (true) {
        if (!readLine(text)) return false;
        if (text.empty()) {
            std::cout << "输入不能为空，请重新输入：";
            continue;
        }
        try {
            std::size_t used = 0;
            long long x = std::stoll(text, &used);
            if (used != text.size() || x < INT_MIN || x > INT_MAX) {
                throw std::invalid_argument("out of range");
            }
            value = static_cast<int>(x);
            return true;
        }
        catch (...) {
            std::cout << "请输入有效的整数：";
        }
    }
}

bool promptText(const char* prompt, std::string& value) {
    while (true) {
        std::cout << prompt;
        if (!readLine(value)) return false;
        if (value.empty()) {
            std::cout << "输入不能为空！\n";
            continue;
        }
        if (value.find('|') != std::string::npos) {
            std::cout << "内容不能包含字符 |，请重新输入！\n";
            continue;
        }
        return true;
    }
}

bool promptNonNegative(const char* prompt, int& value) {
    std::cout << prompt;
    while (true) {
        if (!readInt(value)) return false;
        if (value < 0) {
            std::cout << "数量不能为负数，请重新输入：";
            continue;
        }
        return true;
    }
}

bool promptPositive(const char* prompt, int& value) {
    std::cout << prompt;
    while (true) {
        if (!readInt(value)) return false;
        if (value <= 0) {
            std::cout << "数量必须大于 0，请重新输入：";
            continue;
        }
        return true;
    }
}

void printMenu() {
    std::cout << "\n"
              << "1. 添加图书\n"
              << "2. 添加杂志\n"
              << "3. 添加电子资源\n"
              << "4. 显示全部资源\n"
              << "5. 显示某个资源\n"
              << "6. 增加库存\n"
              << "7. 减少库存\n"
              << "8. 用户借阅资源\n"
              << "9. 用户归还资源\n"
              << "10. 查看用户借阅记录\n"
              << "11. 删除资源\n"
              << "12. 切换用户（学生/教师）\n"
              << "0. 退出系统\n";
}

// 通用失败提示；具体场景在调用处补充更精确的信息。
void printError(OpResult r, const std::string& resourceId = std::string()) {
    switch (r) {
    case OpResult::NotFound:
        std::cout << "未找到编号为 " << resourceId << " 的资源！\n";
        break;
    case OpResult::NotFoundUser:      std::cout << "未找到该用户！\n"; break;
    case OpResult::DuplicateId:       std::cout << "该编号已存在，添加失败！\n"; break;
    case OpResult::InvalidCount:      std::cout << "数量必须大于 0！\n"; break;
    case OpResult::NotEnoughStock:    std::cout << "库存不足！\n"; break;
    case OpResult::NotEnoughBorrowed: std::cout << "归还数量超过该用户的借阅数量！\n"; break;
    case OpResult::HasActiveLoans:    std::cout << "该资源仍有未归还的借阅，不能删除！\n"; break;
    case OpResult::IoError:           std::cout << "数据文件读写失败！\n"; break;
    case OpResult::Ok:                break;
    }
}

User* ensureUser(Library& library, const std::string& id,
                 const std::string& name, const std::string& extra,
                 bool isStudent) {
    User* existing = library.findUser(id);
    if (existing) return existing;

    std::unique_ptr<User> user;
    if (isStudent) {
        user = std::make_unique<Student>(id, name, extra);
    }
    else {
        user = std::make_unique<Teacher>(id, name, extra);
    }
    User* raw = user.get();
    library.addUser(std::move(user));
    return raw;
}

} // namespace

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    std::cout << "============================\n"
              << "       图书馆资源管理系统       \n"
              << "============================\n";

    Library library;

    bool hasDataFile = std::ifstream(kDataFile).good();
    if (hasDataFile && !library.load(kDataFile)) {
        std::cout << "警告：数据文件无法解析，将从空库开始。\n";
    }

    User* currentUser =
        ensureUser(library, "S001", "张三", "计算机科学与技术2024级", true);
    ensureUser(library, "T001", "李老师", "计算机学院", false);

    auto saveData = [&library]() {
        if (!library.save(kDataFile)) {
            std::cout << "警告：数据保存失败（" << kDataFile << "）！\n";
        }
    };

    bool run = true;
    while (run) {
        printMenu();
        std::cout << "请选择：";

        int choice = -1;
        if (!readInt(choice)) {
            std::cout << "\n输入结束，退出系统！\n";
            break;
        }

        switch (choice) {
        case 0:
            run = false;
            break;

        case 1: {
            std::string id, name, author, isbn;
            int total = 0;
            if (!promptText("编号：", id) ||
                !promptText("名称：", name) ||
                !promptText("作者：", author) ||
                !promptText("ISBN：", isbn) ||
                !promptNonNegative("总数量：", total)) {
                run = false;
                break;
            }
            try {
                OpResult r = library.addResource(
                    std::make_unique<Book>(id, name, total, author, isbn));
                if (r == OpResult::Ok) {
                    std::cout << "图书添加成功！\n";
                    saveData();
                }
                else {
                    printError(r, id);
                }
            }
            catch (const std::exception& e) {
                std::cout << "添加失败：" << e.what() << "\n";
            }
            break;
        }

        case 2: {
            std::string id, name, issue, publisher;
            int total = 0;
            if (!promptText("编号：", id) ||
                !promptText("名称：", name) ||
                !promptText("期号：", issue) ||
                !promptText("出版社：", publisher) ||
                !promptNonNegative("总数量：", total)) {
                run = false;
                break;
            }
            try {
                OpResult r = library.addResource(
                    std::make_unique<Magazine>(id, name, total, issue, publisher));
                if (r == OpResult::Ok) {
                    std::cout << "杂志添加成功！\n";
                    saveData();
                }
                else {
                    printError(r, id);
                }
            }
            catch (const std::exception& e) {
                std::cout << "添加失败：" << e.what() << "\n";
            }
            break;
        }

        case 3: {
            std::string id, name, format, url;
            int total = 0;
            if (!promptText("编号：", id) ||
                !promptText("名称：", name) ||
                !promptText("格式：", format) ||
                !promptText("链接：", url) ||
                !promptNonNegative("总数量：", total)) {
                run = false;
                break;
            }
            try {
                OpResult r = library.addResource(
                    std::make_unique<ElectronicResource>(id, name, total, format, url));
                if (r == OpResult::Ok) {
                    std::cout << "电子资源添加成功！\n";
                    saveData();
                }
                else {
                    printError(r, id);
                }
            }
            catch (const std::exception& e) {
                std::cout << "添加失败：" << e.what() << "\n";
            }
            break;
        }

        case 4:
            library.showAll();
            break;

        case 5: {
            std::string id;
            if (!promptText("资源编号：", id)) {
                run = false;
                break;
            }
            if (!library.showOne(id)) {
                std::cout << "未找到编号为 " << id << " 的资源！\n";
            }
            break;
        }

        case 6: {
            std::string id;
            int n = 0;
            if (!promptText("资源编号：", id) || !promptPositive("增加数量：", n)) {
                run = false;
                break;
            }
            OpResult r = library.addQty(id, n);
            if (r == OpResult::Ok) {
                std::cout << "增加库存成功！\n";
                saveData();
            }
            else {
                printError(r, id);
            }
            break;
        }

        case 7: {
            std::string id;
            int n = 0;
            if (!promptText("资源编号：", id) || !promptPositive("减少数量：", n)) {
                run = false;
                break;
            }
            OpResult r = library.reduceQty(id, n);
            if (r == OpResult::Ok) {
                std::cout << "减少库存成功！\n";
                saveData();
            }
            else if (r == OpResult::NotEnoughStock) {
                const Resource* res = library.findResource(id);
                std::cout << "减少失败：最多还能减少 "
                          << (res ? res->getAvailable() : 0)
                          << " 份（已借出的副本不能减少）！\n";
            }
            else {
                printError(r, id);
            }
            break;
        }

        case 8: {
            std::string id;
            int n = 0;
            if (!promptText("资源编号：", id) || !promptPositive("借阅数量：", n)) {
                run = false;
                break;
            }
            OpResult r = library.borrow(currentUser->getId(), id, n);
            if (r == OpResult::Ok) {
                std::cout << "用户 " << currentUser->getName() << "（"
                          << currentUser->getType() << "）借阅成功！\n";
                saveData();
            }
            else if (r == OpResult::NotEnoughStock) {
                const Resource* res = library.findResource(id);
                std::cout << "借阅失败：库存不足";
                if (res) std::cout << "（当前可借 " << res->getAvailable() << "）";
                std::cout << "！\n";
            }
            else {
                printError(r, id);
            }
            break;
        }

        case 9: {
            std::string id;
            int n = 0;
            if (!promptText("资源编号：", id) || !promptPositive("归还数量：", n)) {
                run = false;
                break;
            }
            OpResult r = library.returnLoan(currentUser->getId(), id, n);
            if (r == OpResult::Ok) {
                std::cout << "用户 " << currentUser->getName() << "（"
                          << currentUser->getType() << "）归还成功！\n";
                saveData();
            }
            else if (r == OpResult::NotEnoughBorrowed) {
                std::cout << "归还失败：该用户只借了 "
                          << currentUser->getBorrowedCount(id) << " 份！\n";
            }
            else {
                printError(r, id);
            }
            break;
        }

        case 10:
            library.showUserBorrowed(*currentUser);
            break;

        case 11: {
            std::string id;
            if (!promptText("资源编号：", id)) {
                run = false;
                break;
            }
            OpResult r = library.deleteResource(id);
            if (r == OpResult::Ok) {
                std::cout << "删除成功！\n";
                saveData();
            }
            else {
                printError(r, id);
            }
            break;
        }

        case 12: {
            int type = 0;
            std::cout << "请选择用户类型：1. 学生  2. 教师\n";
            if (!readInt(type)) {
                run = false;
                break;
            }
            User* next = nullptr;
            if (type == 1) {
                next = library.findUser("S001");
            }
            else if (type == 2) {
                next = library.findUser("T001");
            }
            else {
                std::cout << "输入错误！\n";
                break;
            }
            if (!next) {
                std::cout << "用户不存在！\n";
                break;
            }
            currentUser = next;
            std::cout << "当前用户： " << currentUser->getName()
                      << "（" << currentUser->getType() << "）\n";
            break;
        }

        default:
            std::cout << "输入错误，请重新选择！\n";
            break;
        }
    }

    saveData();
    std::cout << "退出系统！\n";
    return 0;
}
