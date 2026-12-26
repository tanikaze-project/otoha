set(OTOHA_VERSION 0.0.1)

# A release sets OTOHA_PRODUCT_VERSION, the version of Tanikaze, and OTOHA_COMMIT.
if(NOT OTOHA_PRODUCT_VERSION)
  set(OTOHA_PRODUCT_VERSION 0.0.0-dev)
endif()
if(OTOHA_COMMIT)
  set(OTOHA_COMMENTS "otoha ${OTOHA_COMMIT}")
else()
  set(OTOHA_COMMENTS "development build")
endif()
foreach(v OTOHA_VERSION OTOHA_PRODUCT_VERSION)
  string(REGEX MATCH "^[0-9]+\\.[0-9]+\\.[0-9]+" _numbers "${${v}}")
  string(REPLACE "." "," ${v}_NUMBERS "${_numbers}")
endforeach()

# The number of the interface is in the DLL's name: Windows gives a process one DLL of a name, and
# parts of a program built with different interfaces would get the same one.
set(_header ${PROJECT_SOURCE_DIR}/include/otoha.hpp)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${_header})
file(STRINGS ${_header} _interface REGEX "^#define OTOHA_INTERFACE otoha_interface_[0-9]+$")
if(_interface STREQUAL "")
  message(FATAL_ERROR "no OTOHA_INTERFACE in ${_header}")
endif()
string(REGEX MATCH "[0-9]+$" OTOHA_INTERFACE_NUMBER "${_interface}")

configure_file(otoha.rc.in otoha.rc @ONLY)
add_library(otoha SHARED otoha.cpp ${CMAKE_CURRENT_BINARY_DIR}/otoha.rc)
set_target_properties(otoha PROPERTIES RUNTIME_OUTPUT_NAME otoha${OTOHA_INTERFACE_NUMBER})
target_include_directories(otoha PUBLIC ${PROJECT_SOURCE_DIR}/include ${PROJECT_SOURCE_DIR}/aoarashi/include)
target_link_libraries(otoha PRIVATE d3d11 dxgi gdi32 setupapi)
target_compile_options(otoha PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W4> $<$<COMPILE_LANGUAGE:CXX>:${NANOHA_NO_AMP}>)
