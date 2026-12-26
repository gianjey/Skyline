cmake_minimum_required(VERSION 3.16)
project(Skyline C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT WIN32)
  message(FATAL_ERROR "Skyline usa le API grafiche di Windows (Win32/GDI): va compilato su Windows 10 o 11.")
endif()

# AddressSanitizer: trova scritture fuori dai blocchi di memoria e uso di
# memoria gia' deallocata.   cmake -B build-asan -DSKYLINE_ASAN=ON
option(SKYLINE_ASAN "Compila con AddressSanitizer" OFF)

if(MSVC)
  add_compile_options(/W4)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
  if(SKYLINE_ASAN)
    # /RTC1 (attivo nelle compilazioni Debug) non e' compatibile con ASan
    string(REPLACE "/RTC1" "" CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")
    add_compile_options(/fsanitize=address)
  endif()
else()
  add_compile_options(-Wall -Wextra)
  if(SKYLINE_ASAN)
    add_compile_options(-fsanitize=address)
    add_link_options(-fsanitize=address)
  endif()
endif()

# Logica del progetto: edifici, skyline, lunghezza (nessun input/output)
add_library(skyline_logica STATIC src/skyline.c src/skyline.h)
target_include_directories(skyline_logica PUBLIC src)

# Grafica in stile Turbo C sopra Win32/GDI
add_library(tcgraph STATIC src/tcgraph.c src/tcgraph.h)
target_include_directories(tcgraph PUBLIC src)
target_link_libraries(tcgraph PUBLIC user32 gdi32)

# Disegno di citta' e skyline
add_library(skyline_vista STATIC src/vista.c src/vista.h)
target_link_libraries(skyline_vista PUBLIC skyline_logica tcgraph)

# Il programma a menu
add_executable(skyline src/main.c)
target_link_libraries(skyline PRIVATE skyline_vista)

# --- test:  ctest --test-dir build -C Debug --output-on-failure ------------
enable_testing()

add_executable(test_skyline tests/test_skyline.c)
target_link_libraries(test_skyline PRIVATE skyline_logica)
add_test(NAME logica COMMAND test_skyline)

add_executable(test_grafica tests/test_grafica.c)
target_link_libraries(test_grafica PRIVATE skyline_vista)
add_test(NAME grafica COMMAND test_grafica)

# Il programma vero, pilotato con un file al posto della tastiera
add_test(NAME programma COMMAND ${CMAKE_COMMAND}
         -DEXE=$<TARGET_FILE:skyline>
         -DINPUT=${CMAKE_SOURCE_DIR}/tests/programma_input.txt
         -DATTESO=${CMAKE_SOURCE_DIR}/tests/programma_atteso.txt
         -P ${CMAKE_SOURCE_DIR}/tests/programma.cmake)
add_test(NAME programma_input_interrotto COMMAND ${CMAKE_COMMAND}
         -DEXE=$<TARGET_FILE:skyline>
         -DINPUT=${CMAKE_SOURCE_DIR}/tests/interrotto_input.txt
         -DATTESO=${CMAKE_SOURCE_DIR}/tests/interrotto_atteso.txt
         -P ${CMAKE_SOURCE_DIR}/tests/programma.cmake)

# Lo stesso input, interrotto dopo ogni riga: uscita pulita in ogni punto
add_test(NAME programma_interrotto_ovunque COMMAND ${CMAKE_COMMAND}
         -DEXE=$<TARGET_FILE:skyline>
         -DINPUT=${CMAKE_SOURCE_DIR}/tests/programma_input.txt
         -DLAVORO=${CMAKE_BINARY_DIR}
         -P ${CMAKE_SOURCE_DIR}/tests/interrotto_ovunque.cmake)
set_tests_properties(programma_interrotto_ovunque PROPERTIES TIMEOUT 600)
