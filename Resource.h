#ifndef RESOURCE_H
#define RESOURCE_H

#include <iosfwd>
#include <string>

// 所有馆藏资源的抽象基类。
// 维护不变量：0 <= borrowed <= total。
class Resource {
protected:
    std::string id;
    std::string name;
    int total;
    int borrowed;

public:
    Resource(std::string id, std::string name, int total);
    virtual ~Resource() = default;

    virtual void display() const = 0;
    virtual std::string typeName() const = 0;   // 用于显示，如“图书”
    virtual std::string typeTag() const = 0;    // 用于持久化，如“BOOK”
    virtual void saveExtra(std::ostream& os) const = 0;  // 派生类的额外字段

    const std::string& getId() const;
    const std::string& getName() const;
    int getTotal() const;
    int getBorrowed() const;
    int getAvailable() const;

    bool addStock(int n);
    bool reduceStock(int n);   // 不允许减到低于已借出数量
    bool borrow(int n);
    bool returnRes(int n);

    void printCommon() const;
    void save(std::ostream& os) const;
};

#endif
