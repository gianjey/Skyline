# Interrompe il programma in ogni punto possibile: lo esegue una volta per
# ogni riga di INPUT, fermando l'input dopo 0, 1, 2... righe, fino all'input
# intero.
# Il programma si trova cosi' a dover uscire a meta' di ogni operazione
# (citta' in memoria, skyline calcolata, finestra grafica aperta, esperimento
# in corso...) e ogni volta deve terminare senza errori e senza lasciare
# memoria allocata. Nelle compilazioni Debug di Visual C++ la libreria C
# elenca su stderr i blocchi non deallocati; con AddressSanitizer vengono
# segnalati anche gli accessi errati alla memoria.

file(READ "${INPUT}" tutto)
string(LENGTH "${tutto}" lunghezza)

set(fine 0)             # quanti caratteri dell'input passare al programma
set(prove 0)
while(TRUE)                 # l'ultima prova usa l'input intero
  file(WRITE "${LAVORO}/interrotto.txt" "")
  if(fine GREATER 0)
    string(SUBSTRING "${tutto}" 0 ${fine} parte)
    file(WRITE "${LAVORO}/interrotto.txt" "${parte}")
  endif()

  execute_process(COMMAND "${EXE}"
                  INPUT_FILE "${LAVORO}/interrotto.txt"
                  OUTPUT_VARIABLE uscita
                  ERROR_VARIABLE errori
                  RESULT_VARIABLE codice
                  TIMEOUT 60)
  math(EXPR prove "${prove} + 1")

  if(NOT codice STREQUAL "0")
    message(FATAL_ERROR "Input interrotto dopo ${fine} caratteri: codice di uscita ${codice}\n${errori}")
  endif()
  foreach(segnale "Detected memory leaks" "AddressSanitizer" "HEAP CORRUPTION" "Assertion failed")
    string(FIND "${errori}${uscita}" "${segnale}" trovato)
    if(NOT trovato EQUAL -1)
      message(FATAL_ERROR "Input interrotto dopo ${fine} caratteri: ${segnale}\n${errori}")
    endif()
  endforeach()

  if(fine EQUAL lunghezza)
    break()
  endif()
  # la prossima prova si ferma alla fine della riga successiva
  string(SUBSTRING "${tutto}" ${fine} -1 resto)
  string(FIND "${resto}" "\n" a_capo)
  if(a_capo EQUAL -1)
    set(fine ${lunghezza})
  else()
    math(EXPR fine "${fine} + ${a_capo} + 1")
  endif()
endwhile()

message(STATUS "Programma interrotto in ${prove} punti diversi: sempre uscito senza errori")
