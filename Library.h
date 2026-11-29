#ifndef LIBRARY_H
#define LIBRARY_H

#include <memory>
#include <string>
#include <vector>

#include "Resource.h"
#include "User.h"

// 业务操作结果：界面层据此给出具体提示，业务层不再直接打印。
enum class OpResult {
    Ok,
    NotFound,          // 资源不存在
    NotFoundUser,      // 用户不存在
    DuplicateId,       // 编号重复
    InvalidCount,      // 数量 <= 0
    NotEnoughStock,    // 库存不足（借阅）
    NotEnoughBorrowed, // 归还数量超过借阅数量
    HasActiveLoans,    // 资源仍有未归还借阅，不能删除
    IoError            // 数据文件读写失败
};

// 资源与用户的聚合根。
// 这是不可拷贝类型：资源、用户均由 unique_ptr 独占管理。
class Library {
private:
    std::vector<std::unique_ptr<Resource>> resources;
    std::vector<std::unique_ptr<User>> users;

public:
    Library() = default;
    Library(const Library&) = delete;
    Library& operator=(const Library&) = delete;

    OpResult addResource(std::unique_ptr<Resource> r);
    OpResult addUser(std::unique_ptr<User> u);

    Resource* findResource(const std::string& id);
    const Resource* findResource(const std::string& id) const;
    User* findUser(const std::string& id);
    const User* findUser(const std::string& id) const;

    void showAll() const;
    bool showOne(const std::string& id) const;

    OpResult addQty(const std::string& id, int n);
    OpResult reduceQty(const std::string& id, int n);
    OpResult deleteResource(const std::string& id);

    // 借阅/归还是唯一入口：同时更新资源库存和用户借阅记录。
    OpResult borrow(const std::string& userId, const std::string& resourceId, int n);
    OpResult returnLoan(const std::string& userId, const std::string& resourceId, int n);

    void showUserBorrowed(const User& user) const;

    // 纯文本持久化，UTF-8。
    bool save(const std::string& path) const;
    bool load(const std::string& path);
};

#endif
