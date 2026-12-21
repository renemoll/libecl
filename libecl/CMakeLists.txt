#
# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at https://mozilla.org/MPL/2.0/.
#
# SPDX-FileCopyrightText: 2025 René Moll
# SPDX-License-Identifier: MPL-2.0
#

add_library(libecl)
add_library(libecl::libecl ALIAS libecl)

target_sources(libecl
	PUBLIC
		FILE_SET
			libecl_headers
		TYPE
			HEADERS
		BASE_DIRS
			"${CMAKE_CURRENT_LIST_DIR}/include"
		FILES
			"include/libecl/containers/aligned_storage.hpp"
			"include/libecl/containers/queue_spsc.hpp"
			"include/libecl/types/maybe.hpp"
			"include/libecl/utilities/byte_reader.hpp"
			"include/libecl/utilities/byte_writer.hpp"
			"include/libecl/utilities/checksum.hpp"
)

target_sources(libecl
	PRIVATE
		"src/checksum.cpp"
)

set_target_properties(libecl
	PROPERTIES
		LINKER_LANGUAGE CXX
)

target_compile_features(libecl
	PUBLIC
		cxx_std_20
)

if(PROJECT_IS_TOP_LEVEL)
	bob_configure_target(libecl)

	install(
		TARGETS
			libecl
		EXPORT
			libeclTargets
		FILE_SET
			libecl_headers
	)

	install(
		EXPORT
			libeclTargets
		DESTINATION
			"share/cmake/libecl"
		NAMESPACE
			libecl::
	)

	install(
		FILES
			"${CMAKE_CURRENT_LIST_DIR}/cmake/libeclConfig.cmake"
		DESTINATION
			"share/cmake/libecl"
	)

	#
	# Install the generated config header as it is exposed by the public headers.
	#
	install(
		FILES
			"${CMAKE_BINARY_DIR}/include/libecl/bob_config_options.hpp"
		DESTINATION
			"include/libecl"
	)
endif()
