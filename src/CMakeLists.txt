add_executable(accpp
	assembler.cpp
	compiler.cpp
	disassembler.cpp
	expression.cpp
	main.cpp
	preprocessor.cpp
	scanner.cpp
	type.cpp
)

set_target_properties(accpp PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${OUTPUT_DIR})
