cmake_minimum_required(VERSION 3.10)

project(Fase3_Engine_Generator LANGUAGES CXX)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# C++11
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Saída de binários
# Se quiser os executáveis diretamente em ${CMAKE_BINARY_DIR} (ex: build/), use:
# set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
# Se estiver OK com ${CMAKE_BINARY_DIR}/${CMAKE_BUILD_TYPE} (ex: build/Debug/), comente a linha acima.
# Para a sua imagem, parece que ${CMAKE_BINARY_DIR} (a pasta 'build') é o desejado.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")


# Include diretório raiz
include_directories(${CMAKE_CURRENT_SOURCE_DIR})

# OpenGL sempre requerido
find_package(OpenGL REQUIRED)
if(NOT OPENGL_FOUND)
    message(FATAL_ERROR "OpenGL não encontrado!")
endif()

# Fontes comuns
set(TINYXML2_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/tinyxml2.cpp
)
set(COMMON_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/EngineCore.cpp
    ${TINYXML2_SOURCES}
)

# --- Executável engine ---
add_executable(engine ${COMMON_SOURCES})

# Configurações específicas por plataforma
if(WIN32)
    # Toolkits locais (GLUT, GLEW, DevIL)
    set(TOOLKITS "${CMAKE_CURRENT_SOURCE_DIR}/../toolkits") # Assumindo que 'toolkits' está um nível acima de 'scr'
    include_directories(
        ${TOOLKITS}/glut
        ${TOOLKITS}/glew
        ${TOOLKITS}/devil
        ${CMAKE_CURRENT_SOURCE_DIR}
    )
    file(GLOB TOOLKIT_DLLS
        "${TOOLKITS}/glut/*.dll"
        "${TOOLKITS}/glew/*.dll"
        "${TOOLKITS}/devil/*.dll"
    )
    file(GLOB TOOLKIT_LIBS
        "${TOOLKITS}/glut/*.lib"
        "${TOOLKITS}/glew/*.lib"
        "${TOOLKITS}/devil/*.lib"
    )
    target_link_libraries(engine PRIVATE
        ${OPENGL_LIBRARIES}
        ${TOOLKIT_LIBS}
    )
    # Copiar DLLs para o mesmo diretório do executável 'engine'
    add_custom_command(TARGET engine POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${TOOLKIT_DLLS}
            "$<TARGET_FILE_DIR:engine>/" # Este será ${CMAKE_BINARY_DIR}
    )
else()
    # Packages do sistema (GLUT, GLEW, DevIL)
    find_package(GLUT REQUIRED)
    find_package(GLEW REQUIRED)
    find_package(DevIL REQUIRED)

    foreach(pkg GLUT GLEW DevIL)
        if(NOT ${pkg}_FOUND)
            message(FATAL_ERROR "${pkg} não encontrado! Instale o pacote de desenvolvimento correspondente.")
        endif()
    endforeach()

    target_include_directories(engine PRIVATE
        ${GLUT_INCLUDE_DIRS}
        ${GLEW_INCLUDE_DIRS}
        ${IL_INCLUDE_DIRS}
    )
    target_link_libraries(engine PRIVATE
        ${OPENGL_LIBRARIES}
        ${GLUT_LIBRARIES}
        ${GLEW_LIBRARIES}
        ${IL_LIBRARIES}
    )
endif()

# --- Optional: generator tool ---
set(GENERATOR_SRC "${CMAKE_CURRENT_SOURCE_DIR}/generator.cpp")
if(EXISTS ${GENERATOR_SRC})
    add_executable(generator ${GENERATOR_SRC})
    # O generator também será colocado em CMAKE_RUNTIME_OUTPUT_DIRECTORY
    if(UNIX)
        target_link_libraries(generator PRIVATE m)
    endif()
    # Se o generator precisar das DLLs dos toolkits (improvável, mas se precisar):
    if(WIN32)
         add_custom_command(TARGET generator POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${TOOLKIT_DLLS}
                "$<TARGET_FILE_DIR:generator>/"
        )
    endif()
else()
    message(STATUS "generator.cpp não encontrado; pulando target generator.")
endif()

# --- Copiar assets (XML, modelos .3d, teapot.patch) ---
# Lista de assets a serem copiados
set(ASSETS_TO_COPY
    ${CMAKE_CURRENT_SOURCE_DIR}/config.xml
    ${CMAKE_CURRENT_SOURCE_DIR}/Sistema_solar.xml
    ${CMAKE_CURRENT_SOURCE_DIR}/Sistema_solar_fase3.xml
    ${CMAKE_CURRENT_SOURCE_DIR}/teapot.patch 
 ${CMAKE_CURRENT_SOURCE_DIR}/box.jpg
 ${CMAKE_CURRENT_SOURCE_DIR}/cone.jpg
 ${CMAKE_CURRENT_SOURCE_DIR}/earth.jpg
 ${CMAKE_CURRENT_SOURCE_DIR}/relva.jpg
 ${CMAKE_CURRENT_SOURCE_DIR}/teapot.jpg

    # Adicione outros ficheiros .patch ou de configuração aqui se necessário
)
file(GLOB MODEL_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.3d")
list(APPEND ASSETS_TO_COPY ${MODEL_FILES})

file(GLOB TEXTURE_FILES # Opcional: copiar texturas também, se estiverem na pasta scr
    "${CMAKE_CURRENT_SOURCE_DIR}/*.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.jpg"
)
list(APPEND ASSETS_TO_COPY ${TEXTURE_FILES})


# O destino da cópia será o mesmo diretório dos executáveis
set(ASSETS_DESTINATION_DIR "$<TARGET_FILE_DIR:engine>") # Este será ${CMAKE_BINARY_DIR}

# Adicionar comandos de cópia para cada asset
# Estes comandos serão executados após a compilação do target 'engine'
# Se 'generator' também precisar dos assets, pode adicionar um loop semelhante para ele
# ou criar um target customizado para os assets.
foreach(asset_path IN LISTS ASSETS_TO_COPY)
    get_filename_component(asset_filename ${asset_path} NAME)
    add_custom_command(TARGET engine POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${asset_path}"
            "${ASSETS_DESTINATION_DIR}/${asset_filename}"
        COMMENT "Copiando asset ${asset_filename} para ${ASSETS_DESTINATION_DIR}"
    )
    # Se o generator também precisar dos assets, e for compilado:
    if(TARGET generator)
        add_custom_command(TARGET generator POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${asset_path}"
                "$<TARGET_FILE_DIR:generator>/${asset_filename}"
            COMMENT "Copiando asset ${asset_filename} para $<TARGET_FILE_DIR:generator>"
        )
    endif()
endforeach()
