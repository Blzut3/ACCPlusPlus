add_executable(acc++
	assembler.cpp
	compiler.cpp
	disassembler.cpp
	expression.cpp
	main.cpp
	preprocessor.cpp
	scanner.cpp
	type.cpp
)

set_target_properties(acc++ PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${OUTPUT_DIR})
