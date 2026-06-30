CXX      = g++
CXXFLAGS = -std=c++17 -O2
LIBS     = -lpthread -lssl -lcrypto
TARGET   = server
SRCS     = server.cpp Tasks/Tasks.cpp

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRCS) $(LIBS)

clean:
	rm -f $(TARGET)
