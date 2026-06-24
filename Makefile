CXX = g++
CXXFLAGS = -std=c++11 -Wall -g -pthread

TARGET = webserver

SRC = main.cpp \
      net/Epoller.cpp \
      http/HttpRequest.cpp \
      http/HttpResponse.cpp \
      http/HttpConnection.cpp \
      server/WebServer.cpp

$(TARGET): $(SRC)
	$(CXX) $(SRC) -o $(TARGET) $(CXXFLAGS)

clean:
	rm -f $(TARGET)