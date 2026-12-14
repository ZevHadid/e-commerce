cmake_minimum_required(VERSION 3.16)

project(e-commerce LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Sql)

qt_standard_project_setup()

add_executable(e-commerce
    src/main.cpp
    src/database/DatabaseManager.cpp
    src/database/DatabaseManager.h
    src/windows/login/LoginDialog.cpp
    src/windows/login/LoginDialog.h
    src/windows/register/RegisterDialog.cpp
    src/windows/register/RegisterDialog.h
    src/dialogs/new_order/NewOrderDialog.cpp
    src/dialogs/new_order/NewOrderDialog.h
    src/dialogs/product/ProductDialog.cpp
    src/dialogs/product/ProductDialog.h
    src/dialogs/category/CategoryDialog.cpp
    src/dialogs/category/CategoryDialog.h
    src/dialogs/warehouse/WarehouseDialog.cpp
    src/dialogs/warehouse/WarehouseDialog.h
    src/windows/customer/CustomerWindow.cpp
    src/windows/customer/CustomerWindow.h
    src/windows/main/MainWindow.cpp
    src/windows/main/MainWindow.h
)

target_link_libraries(e-commerce PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
)