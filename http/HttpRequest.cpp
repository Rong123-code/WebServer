#include "HttpRequest.h"

#include <sstream>

HttpRequest::HttpRequest()
    : valid(false)
{
}

bool HttpRequest::parse(const std::string& request)
{
    valid = false;
    method.clear();
    url.clear();
    version.clear();

    size_t pos = request.find("\r\n");

    if (pos == std::string::npos)
    {
        pos = request.find('\n');
    }

    if (pos == std::string::npos)
    {
        return false;
    }

    std::string requestLine = request.substr(0, pos);

    if (!requestLine.empty() && requestLine[requestLine.size() - 1] == '\r')
    {
        requestLine.pop_back();
    }

    std::stringstream ss(requestLine);

    ss >> method >> url >> version;

    if (method.empty() || url.empty() || version.empty())
    {
        return false;
    }

    valid = true;
    return true;
}

bool HttpRequest::isValid() const
{
    return valid;
}

std::string HttpRequest::getMethod() const
{
    return method;
}

std::string HttpRequest::getUrl() const
{
    return url;
}

std::string HttpRequest::getVersion() const
{
    return version;
}