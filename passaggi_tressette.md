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

### EMS in windows
Per avere il comando emcc nel mio terminal PowerShell di Visual Code:

    . C:\msys64\home\igor\emsdk\emsdk_env.ps1
    
Ora nella root di questo progetto:

    rm -r -R build-tressette-web
    emcmake cmake app/jni/ -DSDL_WAYLAND=OFF -B build-tressette-web -G Ninja -DSDLTTF_VENDORED=ON -DTRESSETTEPRJ=ON
    cmake --build build-tressette-web
Per vedere la app nel browser, bisogna far partire il web server in un terminal di Visual Code:

    cd .\build-tressette-web\ 
    python -m http.server

Nel browser al link:
    http://localhost:8000/index.html

### Emscripten Release
MyRelease attiva le ottimizzazioni del wasm, come per Invido e Solitario (con Release SDL_ttf non mostra gli emoji).

    . C:\msys64\home\igor\emsdk\emsdk_env.ps1
    emcmake cmake app/jni/ -DSDL_WAYLAND=OFF -B build-tressette-webrel -G Ninja -DSDLTTF_VENDORED=ON -DTRESSETTEPRJ=ON -DCMAKE_BUILD_TYPE=MyRelease
    cmake --build build-tressette-webrel
Ora devo copiare i vari js e html sul sito dell'invido. Per prima cosa localmente con:

    .\copy_web_Tressette_REL_to_local_site.ps1
Lo script chiede conferma, elimina la vecchia versione e crea la directory web\tressette se non esiste ancora.

Quando cambia la versione in app/jni/CMakeLists.txt, bisogna cambiare anche il nome del file js in
app/src/emscripten/tressette/index.html.

## Windows Release
Questo il comando per creare un setup per windows.

    cmake -S app/jni/ -B build_tressette_release -DSDL_WAYLAND=OFF -DCMAKE_BUILD_TYPE=Release -DTRESSETTEPRJ=ON
    cmake --build build_tressette_release --config Release 
    &"C:\Program Files (x86)\Inno Setup 6\ISCC.exe" mysys\installer_tressette.iss

## Android
Uso WSL2 come per l'Invido: il collegamento del device è descritto in passaggi_invido.md (sezione Android).

    source start_env.sh
    adb devices
    ./gradlew installTressetteDebug
    adb shell am start -n it.invido.tressette/org.libsdl.app.SDLActivity
    adb logcat -s "TressetteIta"
Per compilare senza installare si usa assembleTressetteDebug.

Tressette è un flavor in app/build.gradle, che passa TRESSETTEPRJ=1 a ndk-build. Un nuovo file cpp va aggiunto
sia in CMakeLists.txt che in app/jni/src/Android.mk. Il nome della app e l'icona sono in app/src/tressette/res.

La directory app/src/main/assets non è in git: va copiata a mano da quella di Windows, compresa la
subdirectory tressette.

Quando cambia la versione, oltre a app/jni/CMakeLists.txt e Config.h, bisogna cambiare versionCode e versionName
del flavor tressette in app/build.gradle.

### Release Apk

    ./gradlew assembleTressetteRelease
L'apk viene scritto in

    app/build/outputs/apk/tressette/release/
