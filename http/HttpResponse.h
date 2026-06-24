#ifndef HTTP_RESPONSE_H
#define HTTP_RESPONSE_H

#include <string>

#include "HttpRequest.h"

class HttpResponse
{
public:
    HttpResponse();

    std::string makeResponse(const HttpRequest& request);

private:
    std::string rootDir;

    bool fileExists(const std::string& path);
    std::string readFile(const std::string& path);
    std::string getContentType(const std::string& path);

    std::string makeErrorResponse(
        const std::string& statusLine,
        const std::string& contentType,
        const std::string& body
    );
};

#endif