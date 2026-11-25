if(ANDROID OR IOS)
    return()
endif()

qt_add_executable(android_ui_test AndroidUiTest.cpp ../ui/mobile/android/AndroidUi.cpp ../ui/mobile/android/AndroidUi.h)
target_include_directories(android_ui_test PRIVATE ../ui/mobile/android)
target_link_libraries(android_ui_test PRIVATE interfaces services Qt6::Test Qt6::Gui)
add_test(NAME android_ui COMMAND android_ui_test)
set_tests_properties(android_ui PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME android_packaging COMMAND "${CMAKE_COMMAND}"
    "-DVEXA_SOURCE_DIR=${CMAKE_SOURCE_DIR}"
    "-DVEXA_TEST_DIR=${CMAKE_CURRENT_BINARY_DIR}/android-packaging"
    "-DVEXA_TEST_GENERATOR=${CMAKE_GENERATOR}"
    "-DVEXA_TEST_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/AndroidPackagingTest.cmake"
)
