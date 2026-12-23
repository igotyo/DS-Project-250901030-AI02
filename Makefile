CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic
PYTHON ?= python3
ifeq ($(OS),Windows_NT)
PYTHON := python
EXT := .exe
LDLIBS += -lpsapi
else
EXT :=
endif
.PHONY: all test sanitize clean data benchmark plots
all: otp_bench$(EXT) otp_tests$(EXT)
otp_bench$(EXT): src/main.cpp $(wildcard src/*.h)
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDLIBS)
otp_tests$(EXT): tests/test_stores.cpp $(wildcard src/*.h)
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDLIBS)
test: otp_tests$(EXT)
	./otp_tests$(EXT)
sanitize:
	$(CXX) -std=c++17 -O1 -g -Wall -Wextra -Wpedantic -fsanitize=address,undefined -fno-omit-frame-pointer tests/test_stores.cpp -o otp_tests_san$(EXT) $(LDLIBS)
	ASAN_OPTIONS=$${ASAN_OPTIONS:-detect_leaks=1} ./otp_tests_san$(EXT)
data:
	$(PYTHON) data_scripts/generate_otps.py
benchmark: otp_bench$(EXT)
	$(PYTHON) benchmarks/run.py --exe ./otp_bench$(EXT)
plots:
	$(PYTHON) benchmarks/plot.py
clean:
	$(PYTHON) -c "from pathlib import Path; [p.unlink() for p in Path('.').glob('otp_*') if p.is_file()]"
.PHONY: allocation-test
allocation-test:
	$(CXX) $(CXXFLAGS) tests/test_allocations.cpp -o otp_alloc_tests$(EXT)
	./otp_alloc_tests$(EXT)
