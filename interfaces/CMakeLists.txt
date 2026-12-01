add_library(interfaces STATIC
    LedgerInterface.h
    LedgerInterface.cpp

    LedgerHistory.cpp

    LedgerAssets.cpp

    LedgerInterfaceCommands.cpp

    LedgerPresentation.h
    LedgerPresentation.cpp

    ReadListModel.h
    ReadListModel.cpp

    UpdateInterface.h
    UpdateInterface.cpp

    EconomicIndicatorsInterface.h
    EconomicIndicatorsInterface.cpp

    BybitInterface.h
    BybitInterface.cpp
)

target_include_directories(interfaces PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(interfaces PUBLIC Qt6::Core services PRIVATE Qt6::Gui PRIVATE core_model)
