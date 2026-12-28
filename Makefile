# - Short commands over CMake. Run `make` to list them.
# - Build logic stays in CMakeLists.txt and cmake/; build/<name>/ holds what you run.

export EMSDK_PYTHON ?= $(firstword $(wildcard /opt/homebrew/bin/python3) python3)

FLAGS_dev := --preset bfrost-develop
FLAGS_release := --preset bfrost-release
FLAGS_web := --preset bfrost-develop
FLAGS_memcheck := --preset bfrost-develop -DBFROST_KIND=sanitize -DCMAKE_BUILD_TYPE=RelWithDebInfo
WRAP_web := emcmake

define build
@test -f build/.cache/$1/build.ninja || $(WRAP_$1) cmake $(FLAGS_$1) -B build/.cache/$1 -DBFROST_OUTPUT=$(CURDIR)/build/$1 -DCMAKE_MESSAGE_LOG_LEVEL=ERROR >/dev/null
@cmake --build build/.cache/$1 --target all all_verify_interface_header_sets -- --quiet
@echo "built build/$1/"
endef

define test
@ctest --test-dir build/.cache/$1 --parallel 8 --output-on-failure --no-tests=error >build/.cache/$1/test.log 2>&1 || { cat build/.cache/$1/test.log; exit 1; }
@echo "$1: $$(grep 'tests passed' build/.cache/$1/test.log)"
endef

.PHONY: help dev release web all test run run-web memcheck check format clean

help:
	@sed -n 's/^\([a-z -]*[a-z]\):.*## /make \1|/p' Makefile | column -t -s '|'

dev: ## build for daily work, and redraw docs/diagrams/ if code changed
	$(call build,dev)
	@python3 .github/scripts/diagrams.py

release web: ## build the optimised or the browser version
	$(call build,$@)

all: dev release web ## build and test all three
	$(call test,dev)
	$(call test,release)
	$(call test,web)

test: dev ## build dev and run its tests
	$(call test,dev)

run: dev ## start the jet fighter game
	@cd build/dev && ./jetFighter

run-web: web ## serve the game on http://localhost:8000/jetFighter.html
	@python3 -m http.server --bind 127.0.0.1 --directory build/web 8000

memcheck: ## run the tests while watching for memory mistakes
	$(call build,memcheck)
	$(call test,memcheck)

check: dev ## check the repository's own rules
	@python3 .github/scripts/check.py
	@.github/scripts/lint.sh

format: ## format the C++ code
	@.github/scripts/format.sh

clean: ## remove compiled files
	@for dir in build/.cache/*/; do if test -f $$dir/build.ninja; then cmake --build $$dir --target clean -- --quiet; fi; done
