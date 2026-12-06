project(ShardScript.Interpreter)

# cppdap backs the deferred Debug Adapter Protocol server (see VirtualMachine.hpp)
include("cmake/cppdap.cmake")

set(INTERPRETER_SOURCES
	ShardScript.Interpreter.cpp
	InteractiveConsole.cpp
	StandardLibrary.cpp
	utilities/impls/console.cpp
	utilities/impls/flag.cpp
	utilities/impls/glob.cpp
	utilities/impls/whereami.cpp
)

set(INTERPRETER_HEADERS
	InteractiveConsole.hpp
	StandardLibrary.hpp
	utilities/console.hpp
	utilities/flag.h
	utilities/glob.h
	utilities/whereami.h
)

if(WIN32 AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
	set(INTERPRETER_RESOURCES "${CMAKE_CURRENT_SOURCE_DIR}/res/resources.rc")
endif()

add_executable(ShardScript.Interpreter
	${INTERPRETER_SOURCES}
	${INTERPRETER_HEADERS}
	${INTERPRETER_RESOURCES}
	${CPPDAP_SOURCES}
)

set_target_properties(ShardScript.Interpreter PROPERTIES OUTPUT_NAME "shard")

if(ENABLE_ASAN)
	if(MSVC)
		# the compile flag is set globally; clang-cl carries the runtime in the objects'
		# directives, and lld-link has no /fsanitize switch (it would read it as a file)
	else()
		target_link_options(${PROJECT_NAME} PRIVATE -fsanitize=address)
	endif()
endif()

target_include_directories(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/res")
target_include_directories(${PROJECT_NAME} SYSTEM PRIVATE ${CPPDAP_INCLUDE_DIRS})
target_compile_definitions(${PROJECT_NAME} PRIVATE ${CPPDAP_DEFINES})

set(TARGET_OUTPUT_DIR "${CMAKE_BINARY_DIR}/bin")
set_target_properties(ShardScript.Interpreter PROPERTIES
	RUNTIME_OUTPUT_DIRECTORY "${TARGET_OUTPUT_DIR}"
	RUNTIME_OUTPUT_DIRECTORY_DEBUG "${TARGET_OUTPUT_DIR}"
	RUNTIME_OUTPUT_DIRECTORY_RELEASE "${TARGET_OUTPUT_DIR}"
	RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${TARGET_OUTPUT_DIR}"
	RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${TARGET_OUTPUT_DIR}"
	LIBRARY_OUTPUT_DIRECTORY "${TARGET_OUTPUT_DIR}"
	LIBRARY_OUTPUT_DIRECTORY_DEBUG "${TARGET_OUTPUT_DIR}"
	LIBRARY_OUTPUT_DIRECTORY_RELEASE "${TARGET_OUTPUT_DIR}"
	LIBRARY_OUTPUT_DIRECTORY_RELWITHDEBINFO "${TARGET_OUTPUT_DIR}"
	LIBRARY_OUTPUT_DIRECTORY_MINSIZEREL "${TARGET_OUTPUT_DIR}"
	WINDOWS_EXPORT_ALL_SYMBOLS ON
	VS_GLOBAL_KEYWORD "Win32Proj"
)

target_link_libraries(ShardScript.Interpreter PRIVATE
	ShardScript
	${CPPDAP_LIBRARIES}
)

if(WIN32)
	add_custom_command(TARGET ShardScript.Interpreter POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy_if_different
			$<TARGET_FILE:ShardScript>
			$<TARGET_FILE_DIR:ShardScript.Interpreter>
	)
endif()
