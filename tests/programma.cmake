# Esegue il programma leggendo i comandi da INPUT al posto della tastiera e
# controlla che: termini senza errori, stampi tutte le righe elencate in
# ATTESO (una per riga, nell'ordine) e non segnali problemi di memoria.

execute_process(COMMAND "${EXE}"
                INPUT_FILE "${INPUT}"
                OUTPUT_VARIABLE uscita
                ERROR_VARIABLE errori
                RESULT_VARIABLE codice
                TIMEOUT 120)

if(NOT codice STREQUAL "0")
  message(FATAL_ERROR "Il programma e' terminato con codice ${codice}\n${errori}")
endif()

foreach(segnale "Detected memory leaks" "AddressSanitizer" "HEAP CORRUPTION" "Assertion failed")
  string(FIND "${errori}${uscita}" "${segnale}" trovato)
  if(NOT trovato EQUAL -1)
    message(FATAL_ERROR "Problema di memoria segnalato (${segnale}):\n${errori}")
  endif()
endforeach()

file(STRINGS "${ATTESO}" attesi)
set(da 0)
foreach(atteso IN LISTS attesi)
  if(atteso STREQUAL "")
    continue()
  endif()
  string(REPLACE "<TAB>" "\t" atteso "${atteso}")
  string(SUBSTRING "${uscita}" ${da} -1 resto)
  string(FIND "${resto}" "${atteso}" posizione)
  if(posizione EQUAL -1)
    message(FATAL_ERROR "Nell'uscita del programma manca (o e' fuori ordine): ${atteso}\n--- uscita ---\n${uscita}")
  endif()
  string(LENGTH "${atteso}" lunghezza)
  math(EXPR da "${da} + ${posizione} + ${lunghezza}")
endforeach()

message(STATUS "Programma eseguito correttamente")
