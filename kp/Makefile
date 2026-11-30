CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic
TARGET ?= allocator_bench
SOURCES = main.cpp allocators.cpp mckusick.cpp buddy.cpp

$(TARGET): $(SOURCES) allocators.hpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SOURCES) $(LDFLAGS) -o $@

.PHONY: check clean
check: $(TARGET)
	"$(abspath $(TARGET))" --check

clean:
	rm -f $(TARGET)
