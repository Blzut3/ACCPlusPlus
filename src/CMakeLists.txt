add_executable(acc++
	main.cpp
	preprocessor.cpp
	scanner.cpp
)

set_target_properties(acc++ PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${OUTPUT_DIR})
