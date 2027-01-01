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

### Nuova Versione (tutti i target)
Bisogna cambiare le versioni per l'Invido nei seguenti files:

    app\jni\CMakeLists.txt
    app\jni\src\App\Config.h
    mysys\installer_invido.iss
    app\src\emscripten\invido\index.html
    app\build.gradle (flavor invido: versionCode e versionName)
Poi il rebuild di ogni target (build-invido-webrel e build_invido_release)
Usando Claude Code:

    I wrote the new skill in .claude/skills/invido-new-version/SKILL.md. 
    Start it with /invido-new-version 2.3.14, or without a number to increase the last digit.

### Creare una versione Windows (release setup)
Per la versione release, bisogna prima creare il target release:

    rm -r build_invido_release
    cmake -S app/jni/ -B build_invido_release  -DSDL_WAYLAND=OFF -DCMAKE_BUILD_TYPE=Release -DINVIDOPRJ=ON
    cmake --build build_invido_release --config Release

Per creare il setup basta adattare il file mysys/installer_invido.iss (cambiare la versione) e con il programma 
Inno Setup (vedi https://jrsoftware.org/isdl.php) dopo la compilazione viene creato il setup, per esempio Invido_2_3_13_setup.exe. Inno Setup è molto semplice da usare, meglio di nsis col quale ho creato la versione 2.0.1.

Per far partire Inno, basta in file explorer con il taso destro del mouse e selezionare Open. Nel programma poi uso Compile.
Nella dir build_invido_release\Installer compare ora il nuovo setup.

### Emscripten Release
Uso la versione Release per avere delle ottimizzazioni nel wasm. La sezione delle
ottimizzazioni è sotto MyRelease che vale per tutte le app compreso il Solitario e l'Invido.

    rm -r -R build-invido-webrel 
    . C:\msys64\home\igor\emsdk\emsdk_env.ps1
    emcmake cmake app/jni/ -DSDL_WAYLAND=OFF -B build-invido-webrel -G Ninja -DSDLTTF_VENDORED=ON -DINVIDOPRJ=ON -DCMAKE_BUILD_TYPE=MyRelease
    cmake --build build-invido-webrel
Ora devo copiare i vari js e html sul sito dell'invido. Per prima cosa localmente con:

    .\copy_web_Invido_REL_to_local_site.ps1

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

## Target web (Emscripten-1)
Come riferimento per SDL3, vedi app/jni/SDL/docs/README-emscripten.md
Ho installato emsdk in MYSYS2 per non dover andare nella bash WSL dove 
l'ho usato per il solitario. Nella bash shell di MYSYS2 igor@mini-k7 UCRT64 ho installato
prima i prerequisiti, poi emsdk via git clone:

    pacman -S git mingw-w64-ucrt-x86_64-python mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja

    cd ~
    git clone https://github.com/emscripten-core/emsdk.git
	cd ~/emsdk
	git pull --all   (per avere l'ultima versione di https://github.com/emscripten-core/emsdk.git)
	./emsdk install latest  (tonnellate di roba...)
	./emsdk activate latest

### Sviluppo EMS in Visual Code in windows
Per avere il comando emcc nel mio terminal PowerShell di Visual Code:

    . C:\msys64\home\igor\emsdk\emsdk_env.ps1
    
Ora nella root di questo progetto:

    rm -r -R build-invido-web
    emcmake cmake app/jni/ -DSDL_WAYLAND=OFF -B build-invido-web -G Ninja -DSDLTTF_VENDORED=ON -DINVIDOPRJ=ON
    cmake --build build-invido-web
Per vedere la app nel browser, bisogna far partire il web server in un terminal di Visual Code:

    cd .\build-invido-web\ 
    python -m http.server

Nel browser al link:
    http://localhost:8000/index.html
    
Oppure con la libreria freetype che ho compilato a parte (non mi convince, ma istruttivo per includere altre librerie se sono necessarie) invece di usare la libreria freetype integrata con SDL_ttf:

    emcmake cmake ../app/jni/ -DSDL_WAYLAND=OFF \
        -DFREETYPE_INCLUDE_DIRS="/home/igor/scratch/wasm/freetype/include" \
        -DFREETYPE_LIBRARY="/home/igor/scratch/wasm/freetype/build-wasm/libfreetype.a"
    
Ora non rimane altro che compilare:

    emmake make -j$(nproc)

Rimanendo invece in root, come in wsl2 o windows, non mi funziona poi il build, che va fatto con emmake.

## Android
Per lo sviluppo di Android uso WSL2 con l'immagine UbuntuMinitoro. Uso windows per l'exe con mysys
e anche ems, ma per Android tutti i tools che c'è da installare compreso java sdk, mi ha fatto 
passare la voglia. WSL2 ha funzionato bene per il solitario, funzionerà bene anche per l'invido.

Per prima cosa collego il device e lancio in windows 
    
    D:\Xiaomi\platform-tools_r34.0.5-windows\platform-tools\start_adb_server.bat
Su WSL lancio 

    ~/start_adb_service.sh 
che è un terminal senza output, se tutto procede bene.
Apro un altro terminal su UbuntuMiniToro e
 
    cd ~/projects/AndroSolitario3
    code .
All'interno del terminal di Visual Code posso compilare, installare e lanciare il software.
Per prima cosa nel terminal vedo se funziona il device:

    source start_env.sh
    adb devices 
Se compare:

    List of devices attached
    00167152S002710 unauthorized
Sullo smartphone devo confermare il device in debugging usb.

Poi provo a compilare:
    
    ./gradlew compileInvidoDebugSources 
    ./gradlew installInvidoDebug
    adb logcat -s "InvidoIta"
    adb shell am start -n it.invido.invido/org.libsdl.app.SDLActivity
Nota che compileInvidoDebugSources compila solo java e risorse. I sorgenti c++ vengono compilati
con installInvidoDebug (oppure assembleInvidoDebug se non voglio installare).

Invido e Solitario sono due flavors in app/build.gradle, ognuno con il suo application id e la sua versione.
Il flavor invido passa INVIDOPRJ=1 a ndk-build, che in app/jni/src/Android.mk seleziona i sorgenti
dell'Invido. Un nuovo file cpp va quindi aggiunto sia in CMakeLists.txt che in Android.mk.
Le risorse specifiche dell'Invido (nome della app) sono in app/src/invido/res.

Nota il comando source. Esso viene usato in quanto le variabili definite rimangono definite all'interno
dello script.

## Release Apk

    ./gradlew assembleInvidoRelease
L'apk viene scritto in

    app/build/outputs/apk/invido/release/

