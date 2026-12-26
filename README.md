# Reverie 1.0 — instrument drone microtonal (VST3)

16 sources permanentes : Ré mineur naturel (D3 à D4) et leurs variantes à +50 cents.

## Compilation (Windows 10/11 x64)
Prérequis : Visual Studio 2022 (charge « Développement Desktop en C++ », avec CMake), Git, connexion Internet à la première configuration (JUCE 8.0.9 est récupéré par CMake).

Dans « Developer PowerShell for VS 2022 », à la racine du projet :

    powershell -ExecutionPolicy Bypass -File .\build.ps1

Équivalent manuel :

    cmake -S . -B build -G "Visual Studio 17 2022" -A x64
    cmake --build build --config Release --parallel
    ctest --test-dir build -C Release --output-on-failure

Sortie : `build\Reverie_artefacts\Release\VST3\Reverie.vst3`

### Sans Visual Studio
Pousser le projet sur un dépôt GitHub, ouvrir l'onglet Actions, lancer « Build Windows VST3 », télécharger l'artefact `Reverie-VST3-win64`.

## Installation
Copier le dossier `Reverie.vst3` complet dans `C:\Program Files\Common Files\VST3\` (droits administrateur).

## FL Studio
1. Options > Manage plugins > Find installed plugins.
2. Reverie apparaît dans Installed > Generators > VST3. Le marquer en favori.
3. L'ajouter au Channel rack.
4. Si le son se coupe transport arrêté : dans les réglages du wrapper, désactiver « Smart disable ».

## Jeu
| Geste | Effet |
|---|---|
| Glisser vers le haut / bas | Volume |
| Shift + glisser | Réglage fin |
| Molette | Volume par pas |
| Double-clic | Silence (global : valeur par défaut) |
| ALL OFF | Les 16 sources à zéro |

## Automation et contrôleurs
21 paramètres exposés. Identifiants : `note_01_gain` … `note_08_micro_gain`, `master_gain`, `space`, `warmth`, `brightness`, `drift`.
Dans FL Studio, clic droit sur le paramètre dans le wrapper (ou Tools > Last tweaked) > Link to controller.
L'entrée MIDI est déclarée mais ignorée par la V1.

## Architecture
| Fichier | Rôle |
|---|---|
| Source/dsp/MicrotonalScale.h | Notes, intervalle microtonal |
| Source/dsp/DroneVoice.h | Couches analogique et orgue, saturation |
| Source/dsp/OrganicDrift.h | Modulations lentes |
| Source/dsp/DroneEngine.h | Mixage, suréchantillonnage x2 (sous 80 kHz), globaux |
| Source/dsp/Decimator.h | Filtre de décimation |
| Source/dsp/StereoReverb.h | Réverbération (6 s, pré-délai 25 ms) |
| Source/dsp/OutputProtection.h | Limiteur -1 dBFS, anticipation 2 ms |
| Source/Plugin*, ParameterLayout.h, ui/ | JUCE, paramètres, interface |

Ajouter des notes : `MicrotonalScale.h`. L'interface (`noteX` dans PluginEditor.cpp) et le panoramique sont à adapter si le nombre change.

## Choix de la V1
- Pas de chorus.
- Plafond du limiteur en crête d'échantillon (pas en true peak).

## À valider sous Windows
- Compilation MSVC et tests.
- Détection, automation, sauvegarde et réouverture d'un projet dans FL Studio.
- Écoute : absence de clics, équilibre du timbre, réverbération, consommation CPU.
- Interface avec la mise à l'échelle Windows (125 %, 150 %).
