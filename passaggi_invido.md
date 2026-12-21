# Invido
Il progetto invido è integrato nei sorgenti che originariamente erano solo per il Solitario.
L'idea è quella di riutilizzare il codice della App centrale, di SDL e di cambiare il codice specifico 
per avere l'invido.

## Compilazione con target Windows (MySys2) con Visual Studio Code (C/C++ extension)
Nota che i comandi vanno messi nel terminal di Visual Code previo il settings del path dove si trova cmake (vedi start_code.ps1)

    rm -r buildinvido
    cmake -S app/jni/ -B buildinvido  -DSDL_WAYLAND=OFF -DINVIDOPRJ=ON -DBUILD_INVIDO_TESTS=ON
    cmake --build buildinvido
    cd buildinvido 
    .\invido.exe
    .\InvidoTest.exe
Quando poi cambi un sorgente usa:

    .\ninja

### Creare una versione Windows (release setup)
Per la versione release, bisogna prima creare il target release:

    rm -r build_invido_release
    cmake -S app/jni/ -B build_invido_release  -DSDL_WAYLAND=OFF -DCMAKE_BUILD_TYPE=Release -DINVIDOPRJ=ON
    cmake --build build_invido_release --config Release

Per creare il setup basta adattare il file mysys/installer_invido.iss (cambiare la versione) e con il programma 
Inno Setup (vedi https://jrsoftware.org/isdl.php) dopo la compilazione viene creato il setup, per esempio Invido_3_0_7_setup.exe. Inno Setup è molto semplice da usare, meglio di nsis col quale ho creato la versione 2.0.1.
Bisogna cambiare le versioni nel Config.h, installer_invido.iss e CmakeList.txt.
Per far partire Inno, basta in file explorer con il taso destro del mouse e selezionare Open. Nel programma poi uso Compile.
Nella dir buildrelease\Installer compare ora il nuovo setup.

## Unit test
Le unit test si trovano nella sottodirectory tests. Esse vengono compilati con

    -DBUILD_INVIDO_TESTS=ON
E in buildinvido subdir ci sarà il file InvidoTest.exe.
Nell'esecuzione di InvidoTest.exe al primo errore o assertion error si pianta. 

    .\InvidoTest.exe
Nota che è possibile eseguire il debug di InvidoTest in Visual Code in windows.
Basta fare partire il Debugger su "Windows Debug MySys2 - InvidoTESTS".

## Compilazione con WSL2 target Linux
Nota che con WSL2 non è possibile usare Copilot in agent mode, solo in chat mode.

    rm -r -R buildinvido
    mkdir buildinvido && cd buildinvido
    cmake ../app/jni/  -DSDL_WAYLAND=OFF -DINVIDOPRJ=ON -DBUILD_INVIDO_TESTS=ON
    cmake --build .

## Sorgenti e selezione
L'idea è quella di avere tutti i files compilati (Solitario e Invido) e poi attraverso
la classe GameSelector si esegue lo switch del gioco. Lo switch avviene usando 
GameSettings. 
Però non mi convince. Se compilo il gioco invido, ho il file invido.exe. Per il solitario
solitario.exe. Non sono nomi di programmi che vanno bene per entrambi i giochi con
uno switcher.
Quindi genero singoli giochi che hanno delle parti esclusive e in una sola istanza. Questo per facilitare la distribuzione
dei file singoli (web, itch, android). Una collezione di tutti i giochi si portrebbe 
fare alla fine cambiando però la struttura.
Per esempio il menu HighScore in Invido è molto diverso da quello del solitario. 
Le opzioni sono diverse, nell'invido ci sono delle opzioni in più. 
Allora ho messo nella main App solo gli header
con le implementazioni cpp per i vari giochi nelle varie sottodirectory 
(attenzione che non è più possibile avere invido e solitario nello stesso exe).
