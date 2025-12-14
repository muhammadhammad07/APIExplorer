cmake_minimum_required(VERSION 3.16)

project(APIExplorerPro LANGUAGES CXX)

# C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qt packages
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Network)

# Source files
set(SOURCES
    main.cpp
    APIExplorerPro.cpp
    widgets/WeatherWidget.cpp
    widgets/GeocodingWidget.cpp
    widgets/CurrencyWidget.cpp
    widgets/BooksWidget.cpp
    widgets/GitHubWidget.cpp
    widgets/ImagesWidget.cpp
    widgets/AIWidget.cpp
)

# Header files
set(HEADERS
    APIExplorerPro.h
    widgets/WeatherWidget.h
    widgets/GeocodingWidget.h
    widgets/CurrencyWidget.h
    widgets/BooksWidget.h
    widgets/GitHubWidget.h
    widgets/ImagesWidget.h
    widgets/AIWidget.h
)

# Executable
qt6_add_executable(APIExplorerPro
    ${SOURCES}
    ${HEADERS}
)

# Link Qt libraries
target_link_libraries(APIExplorerPro PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
)

# Enable automatic MOC, UIC, and RCC
set_target_properties(APIExplorerPro PROPERTIES
    AUTOMOC ON
    AUTOUIC ON
    AUTORCC ON
)
