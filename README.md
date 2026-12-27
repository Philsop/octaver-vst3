# octaver-vst3

Plugin audio VST3 pour Audacity.

## Fonctionnalités

- Off
- Octave Up (+12 demi-tons)
- Octave Down (-12 demi-tons)
- Octave Divider (génère un sous-octave à partir de la fondamentale détectée)
- Mix wet/dry

La division d’octave fonctionne mieux avec un signal monophonique.

## Prérequis Windows

- Visual Studio 2022 avec Desktop development with C++
- CMake 3.22 ou supérieur
- Git

JUCE est téléchargé automatiquement par CMake.

## Build

```bash
cmake -S . -B build -DOCTAVER_BUILD_PLUGIN=ON -DOCTAVER_BUILD_TESTS=ON
cmake --build build --config Release
```

Le plugin VST3 est généré dans `build/OctaverVST3_artefacts/VST3`.

## Installation dans Audacity

Copiez le fichier `.vst3` dans `C:\Program Files\Common Files\VST3` ou dans le dossier VST3 configuré dans Audacity.

## Tests DSP

```bash
cmake -S . -B build-tests -DOCTAVER_BUILD_PLUGIN=OFF -DOCTAVER_BUILD_TESTS=ON
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```
