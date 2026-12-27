#!/bin/bash
#elimina la vecchia versione 
rm /mnt/d/Projects/go-lang/invido-site/invido-site/static/invido/web/invido/*.*

# copia la wasm app anche dove viene creato il sito invido.it
rsync -av ./build-invido-webrel/index.html /mnt/d/Projects/go-lang/invido-site/invido-site/static/invido/web/invido/
rsync -av ./build-invido-webrel/invido_*.* /mnt/d/Projects/go-lang/invido-site/invido-site/static/invido/web/invido/