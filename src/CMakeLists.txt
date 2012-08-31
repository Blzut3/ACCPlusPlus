if(MSVC)
	add_definitions(-D_CRT_SECURE_NO_DEPRECATE)
endif(MSVC)

add_executable(accpp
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
