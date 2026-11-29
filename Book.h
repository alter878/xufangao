#ifndef BOOK_H
#define BOOK_H

#include "Resource.h"

class Book : public Resource {
private:
    std::string author;
    std::string isbn;

public:
    Book(std::string id, std::string name, int total,
         std::string author, std::string isbn);

    void display() const override;
    std::string typeName() const override { return "图书"; }
    std::string typeTag() const override { return "BOOK"; }
    void saveExtra(std::ostream& os) const override;

    const std::string& getAuthor() const { return author; }
    const std::string& getIsbn() const { return isbn; }
};

#endif
