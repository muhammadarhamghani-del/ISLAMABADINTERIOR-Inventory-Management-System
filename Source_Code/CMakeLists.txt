cmake_minimum_required(VERSION 3.16)
project(IslamabadInteriorIMS VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

set(CORE_SOURCES
    core/InventorySystem.cpp
    core/InventorySystem.h
    persistence/FileStorage.cpp
    persistence/FileStorage.h
    models/Models.h
    datastructures/DynamicArray.h
    datastructures/SinglyLinkedList.h
    datastructures/HashTable.h
    datastructures/OrderQueue.h
    datastructures/ProductBST.h
    datastructures/SortingAlgorithms.h
)

set(GUI_SOURCES
    ../GUI/Theme.h
    ../GUI/widgets/VisualWidgets.h
    ../GUI/MainWindow.h
    ../GUI/MainWindow.cpp
    ../GUI/pages/DashboardPage.h
    ../GUI/pages/DashboardPage.cpp
    ../GUI/pages/ProductsPage.h
    ../GUI/pages/ProductsPage.cpp
    ../GUI/pages/InventoryPage.h
    ../GUI/pages/InventoryPage.cpp
    ../GUI/pages/WarehousesPage.h
    ../GUI/pages/WarehousesPage.cpp
    ../GUI/pages/SuppliersCustomersPage.h
    ../GUI/pages/SuppliersCustomersPage.cpp
    ../GUI/pages/PurchasesPage.h
    ../GUI/pages/PurchasesPage.cpp
    ../GUI/pages/SalesPage.h
    ../GUI/pages/SalesPage.cpp
    ../GUI/pages/AlertsReportsPage.h
    ../GUI/pages/AlertsReportsPage.cpp
    ../GUI/pages/DataStructuresPage.h
    ../GUI/pages/DataStructuresPage.cpp
)

add_executable(IslamabadInteriorIMS WIN32
    main.cpp
    ${CORE_SOURCES}
    ${GUI_SOURCES}
)

target_include_directories(IslamabadInteriorIMS PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../GUI
)

target_link_libraries(IslamabadInteriorIMS PRIVATE Qt6::Widgets)

# Standalone Data Structures Unit Test Executable
add_executable(ds_tests
    tests/ds_tests.cpp
    core/InventorySystem.cpp
    persistence/FileStorage.cpp
)
target_compile_definitions(ds_tests PRIVATE I2_CMAKE_BUILD)
target_include_directories(ds_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
