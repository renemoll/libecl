#
# SPDX-FileCopyrightText: 2025-2026 René Moll
# SPDX-License-Identifier: CC0-1.0
#

.PHONY: clean
clean: ## Remove the build directory
	rm -rf build

.PHONY: analyze
analyze: ## Run static analysis using the analysis preset
	cmake --workflow --preset analysis-gcc-debug

.PHONY: format-check
format-check: ## Check code formatting with clang-format
	@find libecl test benchmark -type f \( -name '*.hpp' -o -name '*.cpp' \) -print0 \
		| xargs -0 clang-format --dry-run --Werror
	@echo "Formatting OK"

.PHONY: clang-coverage
clang-coverage: ## Generate a code coverage report using Clang
	cmake --workflow --preset coverage-clang-debug

.PHONY: clang-unittest
clang-unittest: ## Run unit tests using Clang in debug mode
	cmake --workflow --preset unittest-clang-debug

.PHONY: clang-unittest-release
clang-unittest-release: ## Run unit tests using Clang in release mode
	cmake --workflow --preset unittest-clang-release

.PHONY: gcc-coverage
gcc-coverage: ## Generate a code coverage report using GCC
	cmake --workflow --preset coverage-gcc-debug

.PHONY: gcc-unittest
gcc-unittest: ## Run unit tests using GCC in debug mode
	cmake --workflow --preset unittest-gcc-debug

.PHONY: gcc-unittest-release
gcc-unittest-release: ## Run unit tests using GCC in release mode
	cmake --workflow --preset unittest-gcc-release

.PHONY: gcc-m7
gcc-m7: ## Build for GCC Cortex-M7 in debug mode
	cmake --workflow --preset build-gcc-cortex-m7-debug

.PHONY: benchmark
benchmark: ## Run benchmarks using GCC in release mode
	cmake --workflow --preset benchmark-gcc-release

.PHONY: help
help:
	@echo "Usage make <target>"
	@echo
	@echo "Targets:"
	@grep -E '^[a-zA-Z0-9_-]+:.*?## .*$$' ${MAKEFILE_LIST} \
		| sort \
		| awk 'BEGIN{FS=":.*?## "}{printf "  - %-30s %s\n", $$1, $$2}'
