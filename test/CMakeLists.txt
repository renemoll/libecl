#
# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at https://mozilla.org/MPL/2.0/.
#
# SPDX-FileCopyrightText: 2025 René Moll
# SPDX-License-Identifier: MPL-2.0
#

find_package(Catch2 3 REQUIRED)
include(Catch)

add_executable(unittests)

target_sources(unittests
	PRIVATE
		test_aligned_storage.cpp
		test_byte_reader.cpp
		test_byte_writer.cpp
		test_checksum.cpp
		test_queue_spsc.cpp
		test_maybe.cpp
)

target_link_libraries(unittests
	PRIVATE
		libecl::libecl
		Catch2::Catch2WithMain
)

catch_discover_tests(unittests)
bob_configure_target(unittests
	ENABLE_CLANG_TIDY Off
)
bob_generate_coverage_report(
	TARGET_NAME
		libecl-coverage
	RUNNER
		unittests
)

add_executable(unittests-tsan)

target_sources(unittests-tsan
	PRIVATE
		test_queue_spsc_tsan.cpp
)

target_link_libraries(unittests-tsan
	PRIVATE
		libecl::libecl
		Catch2::Catch2WithMain
)

catch_discover_tests(unittests-tsan)
bob_configure_target(unittests-tsan
	ENABLE_CPPCHECK Off
	ENABLE_CLANG_TIDY Off
	ENABLE_FLAWFINDER Off
	#
	# The idea was this test should run with ThreadSanitizer, however there is some kind of  issue
	# with it. There are some workarounds regarding the address space layout randomization (ASLR),
	# but that also does not seem to work within this container, so for now I disable ThreadSanitizer.
	#
	# https://stackoverflow.com/questions/77850769/fatal-threadsanitizer-unexpected-memory-mapping-when-running-on-linux-kernels
	#
	ENABLE_THREAD_SANITIZER Off
	ENABLE_ADDRESS_SANITIZER Off
	ENABLE_LEAK_SANITIZER Off
)
