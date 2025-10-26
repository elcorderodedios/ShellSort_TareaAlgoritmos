cmake_minimum_required(VERSION 3.16.0)

project(ProductionLineSimulator VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

set(SOURCES
    src/main.cpp
    src/mainwindow.cpp
    src/product.cpp
    src/buffer.cpp
    src/station.cpp
    src/assembler.cpp
    src/tester.cpp
    src/packager.cpp
    src/qualityinspector.cpp
    src/finalizer.cpp
    src/productioncontroller.cpp
    src/threadmanager.cpp
    src/logger.cpp
    src/pipemanager.cpp
)

set(HEADERS
    include/mainwindow.h
    include/product.h
    include/buffer.h
    include/station.h
    include/assembler.h
    include/tester.h
    include/packager.h
    include/qualityinspector.h
    include/finalizer.h
    include/productioncontroller.h
    include/threadmanager.h
    include/logger.h
    include/pipemanager.h
)

set(UI_FILES
    ui/mainwindow.ui
)

qt_add_executable(ProductionLineSimulator
    ${SOURCES}
    ${HEADERS}
)

qt_add_resources(ProductionLineSimulator "resources"
    PREFIX "/"
    FILES
        resources/icons/start.png
        resources/icons/pause.png
        resources/icons/stop.png
)

target_include_directories(ProductionLineSimulator PRIVATE include)

target_link_libraries(ProductionLineSimulator Qt6::Core Qt6::Widgets)

# Enable Qt MOC, UIC, and RCC
set_target_properties(ProductionLineSimulator PROPERTIES
    AUTOMOC ON
    AUTOUIC ON
    AUTORCC ON
)
