cmake_minimum_required(VERSION 3.16.0)

project(ProductionLineSimulator VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find Qt components
find_package(Qt6 REQUIRED COMPONENTS Core Widgets Concurrent)

# Enable Qt's automatic MOC, UIC, and RCC processing
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)

# Source files
set(SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/ProductionController.cpp
    src/Station.cpp
    src/Assembler.cpp
    src/Tester.cpp
    src/Packager.cpp
    src/Inspector.cpp
    src/Finisher.cpp
    src/Buffer.cpp
    src/Product.cpp
    src/ThreadManager.cpp
    src/PipeManager.cpp
    src/Logger.cpp
    src/GeneralCleanThreads.cpp
    src/GeneralLogs.cpp
    src/GeneralStats.cpp
)

# Header files
set(HEADERS
    include/MainWindow.h
    include/ProductionController.h
    include/Station.h
    include/Assembler.h
    include/Tester.h
    include/Packager.h
    include/Inspector.h
    include/Finisher.h
    include/Buffer.h
    include/Product.h
    include/ThreadManager.h
    include/PipeManager.h
    include/Logger.h
    include/GeneralCleanThreads.h
    include/GeneralLogs.h
    include/GeneralStats.h
)

# UI files
set(UI_FILES
    ui/MainWindow.ui
)

# Create executable
add_executable(ProductionLineSimulator ${SOURCES} ${HEADERS} ${UI_FILES})

# Link Qt libraries
target_link_libraries(ProductionLineSimulator 
    Qt6::Core 
    Qt6::Widgets 
    Qt6::Concurrent
)

# Set output directory
set_target_properties(ProductionLineSimulator PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
