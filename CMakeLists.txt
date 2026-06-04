cmake_minimum_required(VERSION 3.5)

project(engine)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)

add_executable(engine engine.cpp tinyxml2.cpp tinyxml2.h)
add_executable(generator generator.cpp)

find_package(OpenGL REQUIRED)
include_directories(${OPENGL_INCLUDE_DIRS})
link_directories(${OPENGL_LIBRARY_DIRS})
add_definitions(${OPENGL_DEFINITIONS})

if(NOT OPENGL_FOUND)
    message(FATAL_ERROR "OPENGL not found!")
endif()

if(WIN32)
    set(TOOLKITS_FOLDER "${CMAKE_BINARY_DIR}" CACHE PATH "Path to Toolkits folder")
    message(STATUS "Toolkits_DIR set to: ${TOOLKITS_FOLDER}")

    if(NOT EXISTS "${TOOLKITS_FOLDER}/glut/GL/glut.h" OR NOT EXISTS "${TOOLKITS_FOLDER}/glut/glut32.lib")
        message(FATAL_ERROR "GLUT not found in ${TOOLKITS_FOLDER}/glut")
    endif()

    include_directories(${TOOLKITS_FOLDER}/glut)
    target_link_libraries(engine ${OPENGL_LIBRARIES} ${TOOLKITS_FOLDER}/glut/glut32.lib)

    if(EXISTS "${TOOLKITS_FOLDER}/glut/glut32.dll")
        add_custom_command(
            TARGET engine POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${TOOLKITS_FOLDER}/glut/glut32.dll"
                "$<TARGET_FILE_DIR:engine>/glut32.dll"
            COMMENT "Copiando glut32.dll para o diretório de build..."
        )
    endif()

    set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT engine)

else() # Linux e Mac
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-deprecated")
    find_package(GLUT REQUIRED)
    include_directories(${GLUT_INCLUDE_DIR})
    link_directories(${GLUT_LIBRARY_DIRS})
    add_definitions(${GLUT_DEFINITIONS})

    target_link_libraries(engine ${OPENGL_LIBRARIES} ${GLUT_LIBRARIES})
    if(NOT GLUT_FOUND)
        message(FATAL_ERROR "GLUT not found!")
    endif()
endif()

# Regra para copiar o config.xml da pasta src para o diretório de saída do executável (ex.: build/Debug)
add_custom_command(TARGET engine POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/config.xml"
        "$<TARGET_FILE_DIR:engine>/config.xml"
    COMMENT "Copiando config.xml para o diretório de saída do engine..."
)

# Regra para copiar o Sistema_solar.xml para o diretório de saída do executável (ex.: build/Debug)
add_custom_command(TARGET engine POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/Sistema_solar.xml"
        "$<TARGET_FILE_DIR:engine>/Sistema_solar.xml"
    COMMENT "Copiando Sistema_solar.xml para o diretório de saída do engine..."
)

# Regra para copiar os ficheiros da pasta 3d para o diretório de saída do executável (ex.: build/Debug)
add_custom_command(TARGET engine POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/../3d"
        "$<TARGET_FILE_DIR:engine>"
    COMMENT "Copiando ficheiros da pasta 3d para o diretório de saída do engine..."
)

