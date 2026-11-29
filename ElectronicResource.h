#ifndef ELECTRONICRESOURCE_H
#define ELECTRONICRESOURCE_H

#include "Resource.h"

class ElectronicResource : public Resource {
private:
    std::string format;
    std::string url;

public:
    ElectronicResource(std::string id, std::string name, int total,
                       std::string format, std::string url);

    void display() const override;
    std::string typeName() const override { return "电子资源"; }
    std::string typeTag() const override { return "ERES"; }
    void saveExtra(std::ostream& os) const override;

    const std::string& getFormat() const { return format; }
    const std::string& getUrl() const { return url; }
};

#endif
