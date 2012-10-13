if(MSVC)
	add_definitions(-D_CRT_SECURE_NO_DEPRECATE)
endif(MSVC)

include_directories(${ACCPP_SOURCE_DIR}/src)

include(CheckFunctionExists)
check_function_exists(stricmp STRICMP_EXISTS)
check_function_exists(strnicmp STRNICMP_EXISTS)
if(NOT STRICMP_EXISTS)
	add_definitions(-Dstricmp=strcasecmp)
endif(NOT STRICMP_EXISTS)
if(NOT STRNICMP_EXISTS)
	add_definitions(-Dstrnicmp=strncasecmp)
endif(NOT STRNICMP_EXISTS)

add_executable(accpp
	lib/hashmap.cpp
	lib/stream.cpp
	lib/string.cpp
	assembler.cpp
	compiler.cpp
	disassembler.cpp
	expression.cpp
	labelgen.cpp
	main.cpp
	preprocessor.cpp
	scanner.cpp
	type.cpp
)

set_target_properties(accpp PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${OUTPUT_DIR})
