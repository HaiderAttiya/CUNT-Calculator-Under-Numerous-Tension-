# CMake generated Testfile for 
# Source directory: C:/Projects/Calculator
# Build directory: C:/Projects/Calculator/build
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
if(CTEST_CONFIGURATION_TYPE MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
  add_test([=[CalculatorTests]=] "C:/Projects/Calculator/build/Release/CalculatorTests.exe")
  set_tests_properties([=[CalculatorTests]=] PROPERTIES  _BACKTRACE_TRIPLES "C:/Projects/Calculator/CMakeLists.txt;37;add_test;C:/Projects/Calculator/CMakeLists.txt;0;")
else()
  add_test([=[CalculatorTests]=] NOT_AVAILABLE)
endif()
