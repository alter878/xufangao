#ifndef USER_H
#define USER_H

#include <iosfwd>
#include <map>
#include <string>

// 用户抽象基类：学生、教师共用借阅记录。
class User {
protected:
    std::string id;
    std::string name;
    std::map<std::string, int> borrowed;   // 资源编号 -> 借阅数量

public:
    User(std::string id, std::string name);
    virtual ~User() = default;

    virtual std::string getType() const = 0;
    virtual std::string typeTag() const = 0;
    virtual void saveExtra(std::ostream& os) const = 0;

    const std::string& getId() const;
    const std::string& getName() const;

    bool addBorrowed(const std::string& resourceId, int n);
    bool removeBorrowed(const std::string& resourceId, int n);
    int getBorrowedCount(const std::string& resourceId) const;
    const std::map<std::string, int>& getBorrowed() const;

    void save(std::ostream& os) const;
};

class Student : public User {
private:
    std::string className;

public:
    Student(std::string id, std::string name, std::string className);

    std::string getType() const override { return "学生"; }
    std::string typeTag() const override { return "STUDENT"; }
    void saveExtra(std::ostream& os) const override;

    const std::string& getClassName() const;
};

class Teacher : public User {
private:
    std::string department;

public:
    Teacher(std::string id, std::string name, std::string department);

    std::string getType() const override { return "教师"; }
    std::string typeTag() const override { return "TEACHER"; }
    void saveExtra(std::ostream& os) const override;

    const std::string& getDepartment() const;
};

#endif
