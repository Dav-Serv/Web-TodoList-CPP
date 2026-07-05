CXX      = g++
CXXFLAGS = -std=c++14 -O2
TARGET   = server.exe
SRCS     = server.cpp Tasks/Tasks.cpp
LIBS     = -lws2_32

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET) $(LIBS)

clean:
	del /Q $(TARGET)

.PHONY: all clean
