cmake_minimum_required(VERSION 3.16)

project(e-commerce LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Sql)

qt_standard_project_setup()

add_executable(e-commerce
    src/main.cpp
    src/DatabaseManager.cpp
    src/DatabaseManager.h
    src/LoginDialog.cpp
    src/LoginDialog.h
    src/RegisterDialog.cpp
    src/RegisterDialog.h
    src/NewOrderDialog.cpp
    src/NewOrderDialog.h
    src/ProductDialog.cpp
    src/ProductDialog.h
    src/CategoryDialog.cpp
    src/CategoryDialog.h
    src/WarehouseDialog.cpp
    src/WarehouseDialog.h
    src/CustomerWindow.cpp
    src/CustomerWindow.h
    src/MainWindow.cpp
    src/MainWindow.h
)

target_link_libraries(e-commerce PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
)