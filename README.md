# 高性能 HTTP 并发 Web 服务器

## 一、项目简介

本项目基于 Linux 环境，使用 C++11 实现了一个轻量级高性能 HTTP Web 服务器。

服务器采用 epoll IO 多路复用技术和非阻塞 IO 模型，实现了对多客户端连接的高效管理；同时引入线程池，将主线程事件监听与工作线程业务处理分离，提高服务器并发处理能力。

项目支持基础 HTTP GET 请求解析、静态资源访问、404/403/405 响应处理，能够通过浏览器、curl 以及 ab 压测工具进行访问和并发测试。

---

## 二、技术栈

- C++11
- Linux
- Socket 网络编程
- epoll IO 多路复用
- 非阻塞 IO
- 线程池
- Reactor 模型
- HTTP 协议基础解析
- Makefile

---

## 三、项目功能

- 支持 TCP 连接建立与关闭
- 支持 epoll 事件驱动模型
- 支持非阻塞 IO
- 支持多客户端并发连接
- 支持 HTTP GET 请求解析
- 支持访问静态资源
- 支持 `/` 自动映射到 `/index.html`
- 支持 404 Not Found 响应
- 支持 403 Forbidden 响应，防止路径穿越
- 支持 405 Method Not Allowed 响应
- 使用线程池处理客户端请求任务
- 支持 ab 工具并发压测

---

## 四、项目目录结构

```text
WebServer/
├── main.cpp
├── Makefile
├── README.md
├── net/
│   ├── Epoller.h
│   └── Epoller.cpp
├── http/
│   ├── HttpRequest.h
│   ├── HttpRequest.cpp
│   ├── HttpResponse.h
│   ├── HttpResponse.cpp
│   ├── HttpConnection.h
│   └── HttpConnection.cpp
├── server/
│   ├── WebServer.h
│   └── WebServer.cpp
├── threadpool/
│   └── ThreadPool.h
└── www/
    └── index.html
    

```

---
    
## 五、模块说明

### 1. main.cpp

程序入口，负责创建 `WebServer` 对象并启动服务器。

```cpp
#include "server/WebServer.h"

int main()
{
    WebServer server(8080, 4);
    server.start();

    return 0;
}
```

### 2. WebServer

负责服务器整体流程，包括：

- 创建监听 socket
- 绑定端口
- 开始监听
- 设置非阻塞
- 注册 epoll 事件
- 处理新连接
- 将客户端请求任务提交给线程池

### 3. Epoller

对 Linux epoll 进行封装，包括：

- `epoll_create`
- `epoll_ctl` 添加事件
- `epoll_ctl` 修改事件
- `epoll_ctl` 删除事件
- `epoll_wait` 等待事件

### 4. HttpRequest

负责解析 HTTP 请求行。

例如将：

```http
GET /index.html HTTP/1.1
```

解析为：

```text
method  = GET
url     = /index.html
version = HTTP/1.1
```

### 5. HttpResponse

负责根据请求生成 HTTP 响应，支持：

- 200 OK
- 403 Forbidden
- 404 Not Found
- 405 Method Not Allowed

同时会根据文件后缀设置对应的 `Content-Type`。

### 6. HttpConnection

负责处理一个客户端连接的完整请求响应流程：

```text
recv 读取请求
HttpRequest 解析请求
HttpResponse 生成响应
sendAll 完整发送响应
close 关闭连接
```

### 7. ThreadPool

线程池模块负责管理工作线程和任务队列。

主线程只负责监听事件，具体请求处理交给线程池中的工作线程完成。

---

## 六、编译方式

进入项目根目录：

```bash
cd ~/projects/WebServer
```

### 1. 编译项目

```bash
make
```

### 2. 清理编译文件

```bash
make clean
```

### 3. 运行服务器

```bash
./webserver
```

如果运行成功，终端会看到类似输出：

```text
WebServer start at port 8080
```

说明服务器已经成功启动，并监听在 `8080` 端口。

## 七、访问测试

### 1. curl 测试首页

```bash
curl http://127.0.0.1:8080/
```

预期返回：

```html
<!DOCTYPE html>
<html>
...
</html>
```

### 2. curl 测试 index.html

```bash
curl http://127.0.0.1:8080/index.html
```

### 3. curl 测试 404

```bash
curl http://127.0.0.1:8080/abc.html
```

预期返回：

```html
<h1>404 Not Found</h1>
```

### 4. 浏览器访问

如果服务器运行在虚拟机中，可以在 Windows 浏览器访问：

```text
http://虚拟机IP:8080/
```

例如：

```text
http://192.168.110.128:8080/
```

---

## 八、并发压测

安装 ab 工具：

```bash
sudo apt install apache2-utils -y
```

压测命令：

```bash
ab -n 1000 -c 100 http://127.0.0.1:8080/
```

参数说明：

```text
-n 1000：总请求数 1000
-c 100：并发数 100
```

测试结果示例：

```text
Concurrency Level:      100
Complete requests:      1000
Failed requests:        0
Requests per second:    6821.84 [#/sec]
Time per request:       14.659 [ms]
```

说明服务器在 100 并发、1000 请求下能够稳定处理请求，失败请求数为 0。

---

## 九、项目亮点

1. 基于 epoll 实现 IO 多路复用，提高多连接管理效率。
2. 使用非阻塞 IO，避免单个连接阻塞服务器。
3. 使用线程池处理客户端请求，减少频繁创建和销毁线程的开销。
4. 按模块封装 `Epoller`、`HttpRequest`、`HttpResponse`、`HttpConnection`、`WebServer`，提高代码可维护性。
5. 实现基础 HTTP GET 请求解析和静态资源访问。
6. 支持 ab 工具并发压测，具备一定并发处理能力。

---

## 十、当前不足与后续优化

当前版本主要用于学习 Linux 网络编程和 Web 服务器基本原理，仍有以下可优化点：

- 暂未实现 keep-alive 长连接
- 暂未实现完整 HTTP 请求头解析
- 暂未实现 POST 请求处理
- 暂未使用 mmap 或 sendfile 优化大文件发送
- 暂未实现日志系统
- 暂未实现定时器处理超时连接
- 暂未实现 EPOLLONESHOT 复用长连接场景

后续可以继续优化为更完整的高性能 Web 服务器。
