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


g:
	@echo "digraph G {" > deps.dot
	@$(CXX) $(CXXFLAGS) -MM $(SRCS) | tr -d '\\\n' | awk -F: '{ \
		target=$$1; \
		split($$2, deps, " "); \
		for (i in deps) if (deps[i] != "") print "  \"" target "\" -> \"" deps[i] "\";" \
	}' >> deps.dot
	@echo "}" >> deps.dot
	dot -Tpng deps.dot -o deps.png
	@rm -f deps.dot
	@echo "Generated deps.png"

cg:
	( echo "PROJECT_NAME = $(TARGET)"; \
	  echo "EXTRACT_ALL = YES"; \
	  echo "EXTRACT_PRIVATE = YES"; \
	  echo "EXTRACT_STATIC = YES"; \
	  echo "HAVE_DOT = YES"; \
	  echo "CALL_GRAPH = YES"; \
	  echo "CALLER_GRAPH = YES"; \
	  echo "EXCLUDE_PATTERNS = *miniaudio*"; \
	  echo "GENERATE_LATEX = NO"; \
	  echo "OUTPUT_DIRECTORY = docs"; ) | doxygen -


.PHONY: all clean run