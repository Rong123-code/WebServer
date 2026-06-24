#ifndef HTTP_REQUEST_H
#define HTTP_REQUEST_H

#include <string>

class HttpRequest
{
public:
    HttpRequest();

    bool parse(const std::string& request);

    bool isValid() const;

    std::string getMethod() const;
    std::string getUrl() const;
    std::string getVersion() const;

private:
    bool valid;

    std::string method;
    std::string url;
    std::string version;
};

#endif