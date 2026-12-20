CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2

# Cross-platform link flags
# - Linux: needs -ldl for dlopen/dlsym (libdl)
# - Windows/MinGW: no libdl; Win32 LoadLibrary lives in kernel32 (linked by default)
# - pthread and math are in the runtime on MinGW, harmless to list
ifeq ($(OS),Windows_NT)
    LDFLAGS = -lpthread -lm
    TARGET = multi-audio-broadcast.exe
    RM = rm -f
    RUN = ./$(TARGET)
    EXEEXT = .exe
else
    UNAME_S := $(shell uname -s 2>/dev/null)
    ifeq ($(UNAME_S),Linux)
        LDFLAGS = -lpthread -ldl -lm
    else
        # macOS and other Unix-likes: no -ldl (dlopen is in libSystem)
        LDFLAGS = -lpthread -lm
    endif
    TARGET = multi-audio-broadcast
    RM = rm -f
    RUN = ./$(TARGET)
    EXEEXT =
endif

# Source files
SRCS = main.cpp
OBJS = $(SRCS:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	$(RM) $(OBJS) $(TARGET)

run: $(TARGET)
	$(RUN)

.PHONY: all clean run