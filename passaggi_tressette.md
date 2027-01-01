# Tressette
Il progetto Tressette è integrato nei sorgenti che originariamente erano solo per il Solitario.
L'idea è quella di riutilizzare il codice della App centrale, di SDL e di cambiare il codice specifico 
per avere il tressette assieme al Solitario e  all'Invido.

## Compilazione con target Windows (MySys2) con Visual Studio Code (C/C++ extension)
Nota che i comandi vanno messi nel terminal di Visual Code previo il settings del path dove si trova cmake (vedi start_code.ps1)

    rm -r buildtressette
    cmake -S app/jni/ -B buildtressette  -DSDL_WAYLAND=OFF -DTRESSETTEPRJ=ON -DBUILD_TRESSETTE_TESTS=ON
    cmake --build buildtressette
    cd buildtressette
    .\tressette.exe
    .\TressetteTests.exe
Quando poi cambi un sorgente usa:

    .\ninja

## Unit test
Le unit test si trovano nella sottodirectory tests. Esse vengono compilati con

    -DBUILD_TRESSETTE_TESTS=ON
E in buildtressette subdir ci sarà il file TressetteTests.exe.

## Sorgenti e selezione
L'idea è quella di avere tutti i files compilati (Solitario, Invido e Tressette) e poi attraverso
la classe GameSelector si esegue lo switch del gioco. 
Quindi genero singoli giochi che hanno delle parti esclusive e in una sola istanza. Questo per facilitare la distribuzione
dei file singoli (web, itch, android). 