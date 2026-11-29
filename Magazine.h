#ifndef MAGAZINE_H
#define MAGAZINE_H

#include "Resource.h"

class Magazine : public Resource {
private:
    std::string issue;
    std::string publisher;

public:
    Magazine(std::string id, std::string name, int total,
             std::string issue, std::string publisher);

    void display() const override;
    std::string typeName() const override { return "杂志"; }
    std::string typeTag() const override { return "MAGAZINE"; }
    void saveExtra(std::ostream& os) const override;

    const std::string& getIssue() const { return issue; }
    const std::string& getPublisher() const { return publisher; }
};

#endif
