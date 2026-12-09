# ---- configuration ---------------------------------------------------------
CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic

TARGET   := repl
SRCS     := repl.cpp lib.cpp
OBJS     := $(SRCS:.cpp=.o)
HEADERS  := regex.h lib.h

IMAGE    := atticus76/docker-ec
TAG      := latest

# Targets that are commands, not files.
.PHONY: all run debug clean docker-build docker-run docker-push

# ---- building --------------------------------------------------------------

# Default target: `make` with no arguments builds the REPL.
all: $(TARGET)

# Link: combine the object files into the executable.
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@

# Compile: each .cpp becomes a .o. Rebuild if the .cpp or any header changes.
%.o: %.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Build (if needed) and start the REPL.
run: $(TARGET)
	./$(TARGET)

# Rebuild from scratch with debug info and AddressSanitizer, which reports
# double frees, use-after-free and leaks with the exact line.
debug: clean
	$(MAKE) CXXFLAGS="$(CXXFLAGS) -g -fsanitize=address"

# Remove build output.
clean:
	rm -f $(OBJS) $(TARGET)

# ---- docker ----------------------------------------------------------------

docker-build:
	docker build -t $(IMAGE):$(TAG) .

docker-run:
	docker run -it --rm $(IMAGE):$(TAG)

docker-push: docker-build
	docker push $(IMAGE):$(TAG)
