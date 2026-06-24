#include <iostream>
#include <cstring>
#include <sstream>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/epoll.h>
#include <fstream>
#include <sys/stat.h>

using namespace std;

const int PORT = 8080;
const int MAX_EVENTS = 1024;
const int BUFFER_SIZE = 4096;

// 设置文件描述符为非阻塞
int setNonBlocking(int fd)
{
    int oldFlag = fcntl(fd, F_GETFL);
    int newFlag = oldFlag | O_NONBLOCK;
    fcntl(fd, F_SETFL, newFlag);
    return oldFlag;
}

// 把 fd 添加到 epoll 中
void addFd(int epollfd, int fd)
{
    epoll_event event;
    event.data.fd = fd;
    event.events = EPOLLIN;

    epoll_ctl(epollfd, EPOLL_CTL_ADD, fd, &event);
    setNonBlocking(fd);
}

bool parseRequestLine(const string& request, string& method, string& url, string& version)
{
    // 找到第一行的结束位置
    size_t pos = request.find("\r\n");

    if (pos == string::npos)
    {
        return false;
    }

    // 取出第一行，例如：GET / HTTP/1.1
    string requestLine = request.substr(0, pos);

    // 用字符串流拆分
    stringstream ss(requestLine);

    ss >> method >> url >> version;

    if (method.empty() || url.empty() || version.empty())
    {
        return false;
    }

    return true;
}

bool fileExists(const string& path)
{
    struct stat st;
    return stat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}

string readFile(const string& path)
{
    ifstream file(path.c_str(), ios::in | ios::binary);

    if (!file.is_open())
    {
        return "";
    }

    stringstream buffer;
    buffer << file.rdbuf();

    return buffer.str();
}

string getContentType(const string& path)
{
    if (path.find(".html") != string::npos)
    {
        return "text/html";
    }
    else if (path.find(".css") != string::npos)
    {
        return "text/css";
    }
    else if (path.find(".js") != string::npos)
    {
        return "application/javascript";
    }
    else if (path.find(".png") != string::npos)
    {
        return "image/png";
    }
    else if (path.find(".jpg") != string::npos || path.find(".jpeg") != string::npos)
    {
        return "image/jpeg";
    }

    return "text/plain";
}

bool sendAll(int sockfd, const string& data)
{
    size_t totalSent = 0;
    size_t dataSize = data.size();

    while (totalSent < dataSize)
    {
        ssize_t sent = send(
            sockfd,
            data.c_str() + totalSent,
            dataSize - totalSent,
            0
        );

        if (sent < 0)
        {
            if (errno == EAGAIN || errno == EWOULDBLOCK)
            {
                continue;
            }

            perror("send");
            return false;
        }
        else if (sent == 0)
        {
            return false;
        }

        totalSent += sent;
    }

    return true;
}

int main()
{
    // 1. 创建监听 socket
    int listenfd = socket(AF_INET, SOCK_STREAM, 0);
    if (listenfd == -1)
    {
        perror("socket");
        return -1;
    }

    // 2. 设置端口复用
    int opt = 1;
    setsockopt(listenfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    // 3. 绑定 IP 和端口
    sockaddr_in address;
    memset(&address, 0, sizeof(address));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    int ret = bind(listenfd, (sockaddr*)&address, sizeof(address));
    if (ret == -1)
    {
        perror("bind");
        close(listenfd);
        return -1;
    }

    // 4. 开始监听
    ret = listen(listenfd, 5);
    if (ret == -1)
    {
        perror("listen");
        close(listenfd);
        return -1;
    }

    cout << "WebServer start at port " << PORT << endl;

    // 5. 创建 epoll
    int epollfd = epoll_create(5);
    if (epollfd == -1)
    {
        perror("epoll_create");
        close(listenfd);
        return -1;
    }

    // 6. 把监听 socket 加入 epoll
    addFd(epollfd, listenfd);

    epoll_event events[MAX_EVENTS];

    while (true)
    {
        // 7. 等待事件发生
        int number = epoll_wait(epollfd, events, MAX_EVENTS, -1);

        if (number < 0)
        {
            perror("epoll_wait");
            break;
        }

        // 8. 处理所有发生的事件
        for (int i = 0; i < number; ++i)
        {
            int sockfd = events[i].data.fd;

            // 9. 如果是 listenfd，说明有新客户端连接
            if (sockfd == listenfd)
            {
                sockaddr_in clientAddress;
                socklen_t clientLength = sizeof(clientAddress);

                int connfd = accept(
                    listenfd,
                    (sockaddr*)&clientAddress,
                    &clientLength
                );

                if (connfd < 0)
                {
                    perror("accept");
                    continue;
                }

                cout << "New client connected, fd = " << connfd << endl;

                addFd(epollfd, connfd);
            }
            // 10. 如果是普通客户端 fd，说明客户端发来了数据
            else if (events[i].events & EPOLLIN)
            {
                char buffer[BUFFER_SIZE];
                memset(buffer, 0, sizeof(buffer));

                int len = recv(sockfd, buffer, sizeof(buffer) - 1, 0);

                if (len <= 0)
                {
                    cout << "Client closed, fd = " << sockfd << endl;
                    close(sockfd);
                    continue;
                }

                cout << "Request from client:" << endl;
                cout << buffer << endl;

                string request(buffer);

                string method;
                string url;
                string version;

                bool ok = parseRequestLine(request, method, url, version);

                string body;
                string statusLine;
                string contentType;

                if (!ok)
                {
                    statusLine = "HTTP/1.1 400 Bad Request\r\n";
                    contentType = "text/plain";
                    body = "Bad Request";
                }
                else if (method != "GET")
                {
                    statusLine = "HTTP/1.1 405 Method Not Allowed\r\n";
                    contentType = "text/plain";
                    body = "Only GET method is supported";
                }
                else
                {
                    if (url == "/")
                    {
                        url = "/index.html";
                    }

                    string filePath = "./www" + url;

                    if (!fileExists(filePath))
                    {
                        statusLine = "HTTP/1.1 404 Not Found\r\n";
                        contentType = "text/html";
                        body = "<h1>404 Not Found</h1>";
                    }
                    else
                    {
                        statusLine = "HTTP/1.1 200 OK\r\n";
                        contentType = getContentType(filePath);
                        body = readFile(filePath);
                    }
                }

                string response =
                    statusLine +
                    "Content-Type: " + contentType + "\r\n" +
                    "Content-Length: " + to_string(body.size()) + "\r\n" +
                    "Connection: close\r\n"
                    "\r\n" +
                    body;

                sendAll(sockfd, response);

                close(sockfd);
            }
        }
    }

    close(listenfd);
    close(epollfd);

    return 0;
}