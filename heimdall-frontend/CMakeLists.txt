find_package(Qt6 REQUIRED COMPONENTS Widgets)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_package(Qt6 REQUIRED COMPONENTS DBus)
endif()

add_executable(heimdall-frontend
    source/main.cpp
    source/commandwindow.cpp
    resources.qrc)

target_compile_features(heimdall-frontend PRIVATE cxx_std_17)
target_link_libraries(heimdall-frontend PRIVATE Qt6::Widgets)
target_compile_definitions(heimdall-frontend PRIVATE HEIMDALL_FRONTEND_VERSION="${Heimdall_VERSION}")
set_target_properties(heimdall-frontend PROPERTIES AUTORCC ON)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_sources(heimdall-frontend PRIVATE source/systemtheme.cpp source/systemtheme.h)
    target_link_libraries(heimdall-frontend PRIVATE Qt6::DBus)
    set_target_properties(heimdall-frontend PROPERTIES AUTOMOC ON)

    if(BUILD_TESTING)
        find_package(Qt6 QUIET COMPONENTS Test)
        find_program(DBUS_RUN_SESSION dbus-run-session)
        if(TARGET Qt6::Test AND DBUS_RUN_SESSION)
            add_executable(systemtheme-test
                tests/systemtheme_test.cpp source/systemtheme.cpp source/systemtheme.h)
            target_link_libraries(systemtheme-test PRIVATE Qt6::Widgets Qt6::DBus Qt6::Test)
            set_target_properties(systemtheme-test PROPERTIES AUTOMOC ON)
            add_test(NAME systemtheme
                COMMAND ${DBUS_RUN_SESSION} -- $<TARGET_FILE:systemtheme-test>)
            set_tests_properties(systemtheme PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
        else()
            message(STATUS "Theme tests require Qt6 Test and dbus-run-session")
        endif()
    endif()
endif()

file(GENERATE OUTPUT "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/heimdall-frontend.version"
    CONTENT "${Heimdall_VERSION}\n")

install(TARGETS heimdall-frontend
    RUNTIME DESTINATION ${CMAKE_INSTALL_PREFIX}/bin
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})

