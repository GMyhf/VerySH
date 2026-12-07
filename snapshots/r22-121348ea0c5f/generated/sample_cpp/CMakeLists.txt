add_library(sample_cpp SHARED binding.cpp)
set_target_properties(sample_cpp PROPERTIES RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/bin/lib")
