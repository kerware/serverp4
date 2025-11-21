cmake_minimum_required(VERSION 3.16)
project(WsBroadcastServer LANGUAGES CXX)


set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON )

# Option pour activer la couverture
option(CODE_COVERAGE "Enable coverage reporting" ON)
if(CODE_COVERAGE)
        message(STATUS "Code coverage enabled")
        set( CMAKE_BUILD_TYPE "Debug" CACHE STRING " " FORCE )
        add_compile_options(--coverage -O0 -g)
        add_link_options(--coverage)
endif()



find_package(Boost REQUIRED COMPONENTS system)


# Activer les tests avec CMake
enable_testing()

include(FetchContent)
FetchContent_Declare(
    googletest 
    URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip

)

FetchContent_MakeAvailable( googletest )

# Rechercher l'exécutable cppcheck
find_program(CPPCHECK_EXECUTABLE NAMES cppcheck)
if(CPPCHECK_EXECUTABLE)
    message(STATUS "Found cppcheck: ${CPPCHECK_EXECUTABLE}")

    # Créer une cible personnalisée pour lancer cppcheck et générer un rapport XML.
    # Notez que cppcheck écrit le rapport XML sur stderr.
    add_custom_target(run_cppcheck
        COMMAND ${CPPCHECK_EXECUTABLE} 
                --xml 
                --enable=all
                --std=c++17 
                ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/test 2> ${CMAKE_BINARY_DIR}/cppcheck.xml
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        COMMENT "Running cppcheck static analysis and generating XML report..."
    )
else()
    message(WARNING "cppcheck n'a pas été trouvé. Veuillez l'installer.")
endif()






add_executable( ws_broad_cast_server
    src/ws_broad_cast_server.cpp
)

target_link_libraries(ws_broad_cast_server PRIVATE Boost::system  )

add_executable( test_modele_puissance4 
    test/puissance4_test.cpp
)

target_link_libraries( test_modele_puissance4  gtest_main  )

