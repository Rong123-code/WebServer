#include "HttpResponse.h"

#include <fstream>
#include <sstream>
#include <sys/stat.h>

HttpResponse::HttpResponse()
    : rootDir("./www")
{
}

std::string HttpResponse::makeResponse(const HttpRequest& request)
{
    if (!request.isValid())
    {
        return makeErrorResponse(
            "HTTP/1.1 400 Bad Request\r\n",
            "text/plain",
            "Bad Request"
        );
    }

    if (request.getMethod() != "GET")
    {
        return makeErrorResponse(
            "HTTP/1.1 405 Method Not Allowed\r\n",
            "text/plain",
            "Only GET method is supported"
        );
    }

    std::string url = request.getUrl();

    if (url == "/")
    {
        url = "/index.html";
    }

    if (url.find("..") != std::string::npos)
    {
        return makeErrorResponse(
            "HTTP/1.1 403 Forbidden\r\n",
            "text/html",
            "<h1>403 Forbidden</h1>"
        );
    }

    std::string filePath = rootDir + url;

    if (!fileExists(filePath))
    {
        return makeErrorResponse(
            "HTTP/1.1 404 Not Found\r\n",
            "text/html",
            "<h1>404 Not Found</h1>"
        );
    }

    std::string body = readFile(filePath);
    std::string contentType = getContentType(filePath);

    std::string response =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: " + contentType + "\r\n" +
        "Content-Length: " + std::to_string(body.size()) + "\r\n" +
        "Connection: close\r\n"
        "\r\n" +
        body;

    return response;
}

bool HttpResponse::fileExists(const std::string& path)
{
    struct stat st;
    return stat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}

std::string HttpResponse::readFile(const std::string& path)
{
    std::ifstream file(path.c_str(), std::ios::in | std::ios::binary);

    if (!file.is_open())
    {
        return "";
    }

    std::stringstream buffer;
    buffer << file.rdbuf();

    return buffer.str();
}

std::string HttpResponse::getContentType(const std::string& path)
{
    if (path.find(".html") != std::string::npos)
    {
        return "text/html";
    }
    else if (path.find(".css") != std::string::npos)
    {
        return "text/css";
    }
    else if (path.find(".js") != std::string::npos)
    {
        return "application/javascript";
    }
    else if (path.find(".png") != std::string::npos)
    {
        return "image/png";
    }
    else if (path.find(".jpg") != std::string::npos ||
             path.find(".jpeg") != std::string::npos)
    {
        return "image/jpeg";
    }
    else if (path.find(".gif") != std::string::npos)
    {
        return "image/gif";
    }
    else if (path.find(".ico") != std::string::npos)
    {
        return "image/x-icon";
    }

    return "text/plain";
}

std::string HttpResponse::makeErrorResponse(
    const std::string& statusLine,
    const std::string& contentType,
    const std::string& body
)
{
    std::string response =
        statusLine +
        "Content-Type: " + contentType + "\r\n" +
        "Content-Length: " + std::to_string(body.size()) + "\r\n" +
        "Connection: close\r\n"
        "\r\n" +
        body;

    return response;
}