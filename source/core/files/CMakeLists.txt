cmake_minimum_required(VERSION 3.16)
project(FilesWork VERSION 1.0.0 LANGUAGES CXX)
# Проект для  работы с файлами проекта и файлами страниц
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt5 REQUIRED COMPONENTS Widgets Xml)

set(SOURCES
    project_file.cpp
	folder_storage.cpp
	map_file.cpp
	workspace_file.cpp
	project_controller.cpp
)

set(HEADERS
    folder_storage.h
	map_file.h
	project_data.h
	project_file.h
	storage.h
	TopicDocument.h
	workspace_file.h
	zip_storage.h
	project_controller.h
)

add_library(${PROJECT_NAME} SHARED ${SOURCES} ${HEADERS})

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/source
    ${CMAKE_SOURCE_DIR}/source/interfaces
)

target_link_libraries(${PROJECT_NAME} PRIVATE BookCore)

set_target_properties(${PROJECT_NAME} PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/core/files"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/core/files"
    PREFIX ""
)

