find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(heimdall-frontend
    source/main.cpp
    source/commandwindow.cpp)

target_compile_features(heimdall-frontend PRIVATE cxx_std_17)
target_link_libraries(heimdall-frontend PRIVATE Qt6::Widgets)

install(TARGETS heimdall-frontend
    RUNTIME DESTINATION ${CMAKE_INSTALL_PREFIX}/bin
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})

