cmake_minimum_required(VERSION 3.16)
project(SmartFireStationRfidTests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Sql Network SerialPort Test)

add_executable(tst_rfid
    tst_rfid.cpp
    ../rfidmanager.cpp
    ../rfidmanager.h
    ../rfidprotocol.h
    ../rfidservice.cpp
    ../rfidservice.h
)
target_include_directories(tst_rfid PRIVATE ..)
target_link_libraries(tst_rfid PRIVATE Qt6::Core Qt6::Sql Qt6::SerialPort Qt6::Test)

add_executable(smoke_vehicules
    smoke_main.cpp
    ../gsmartfirestation.cpp
    ../gsmartfirestation.h
    ../gsmartfirestation.ui
    ../maintenancemail.cpp
    ../maintenancemail.h
    ../rfidmanager.cpp
    ../rfidmanager.h
    ../rfidprotocol.h
    ../rfidservice.cpp
    ../rfidservice.h
    ../rfiddialog.cpp
    ../rfiddialog.h
    ../resources.qrc
)
target_include_directories(smoke_vehicules PRIVATE ..)
target_compile_definitions(smoke_vehicules PRIVATE STANDALONE_VEHICULES)
target_link_libraries(smoke_vehicules PRIVATE
    Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Sql Qt6::Network Qt6::SerialPort)

enable_testing()
add_test(NAME rfid_unit COMMAND tst_rfid)
add_test(NAME vehicule_crud_smoke COMMAND smoke_vehicules --no-serial)
set_tests_properties(vehicule_crud_smoke PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
