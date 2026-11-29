add_library(api STATIC
    CbrCurrencyClient.h
    CbrCurrencyClient.cpp
    CbrIndicatorsClient.h
    CbrIndicatorsClient.cpp
    BybitClient.h
    BybitClient.cpp
)
target_include_directories(api PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(api PUBLIC Qt6::Network core_model)
