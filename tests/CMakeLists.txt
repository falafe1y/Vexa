qt_add_executable(tst_economic_indicators tst_economic_indicators.cpp)
target_link_libraries(tst_economic_indicators PRIVATE interfaces Qt6::Test Qt6::Gui)
add_test(NAME economic_indicators COMMAND tst_economic_indicators)
set_tests_properties(economic_indicators PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

qt_add_executable(tst_deposits tst_deposits.cpp)
target_link_libraries(tst_deposits PRIVATE services core_db Qt6::Test Qt6::Sql)
add_test(NAME deposits COMMAND tst_deposits)
