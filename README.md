# Reverie 1.2 — instrument drone microtonal (VST3)

28 sources permanentes : deux rangées de sept notes à une octave d'écart, sans doublon, chacune avec sa variante à +50 cents et un levier de pitch bend. 24 gammes (12 mineures naturelles, 12 majeures) et 12 sons.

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
GitHub Actions compile et teste chaque pull request ; l'installateur est joint à l'exécution (artefact `Reverie-Windows`).

## Publier une version
Augmenter `VERSION` dans `CMakeLists.txt`, puis fusionner sur `main` : la release `vX.Y.Z` est créée toute seule avec l'installateur. Sans changement de version, rien n'est publié.

## Installation
Fermer FL Studio, puis lancer `Reverie-X.Y.Z-Setup.exe` depuis la page Releases du dépôt. Il remplace la version précédente et se désinstalle depuis les paramètres de Windows. Il n'est pas signé : Windows peut demander « Informations complémentaires », puis « Exécuter quand même ».

À la main : copier le dossier `Reverie.vst3` complet du zip dans `C:\Program Files\Common Files\VST3\` (droits administrateur).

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
| ALL OFF | Les 28 sources à zéro |
| Levier | Pitch bend de la note, de -200 à +200 cents ; revient seul à 0 quand on le lâche (Shift : réglage fin) |
| Menu GAMME | Change les notes ; chaque potard garde son degré et ses réglages |
| Menu SON | Change le timbre, en fondu ; les réglages globaux restent en place |

La tonique de la rangée grave est entre C3 et B3. La rangée aiguë reprend les sept mêmes notes une octave plus haut. Le levier n'agit pas sur la variante à +50 cents.

## Sons
| Famille | Sons |
|---|---|
| Origine | Reverie |
| Rond | Velours, Flûte de brume, Abysses |
| Tranchant | Rasoir, Néon (chorus), Fil de fer |
| Planant | Nébuleuse, Aurore, Cathédrale (tous avec chorus) |
| Créatif | Carillon, Méduse (avec chorus) |

Rasoir et Nébuleuse mélangent des scies désaccordées d'environ 9 cents de part et d'autre de la note ; la hauteur centrale ne bouge pas.

## Automation et contrôleurs
49 paramètres exposés. Identifiants : `note_XX_gain`, `note_XX_micro_gain` et `note_XX_bend` (XX de 01 à 07 : « Grave », de 09 à 15 : « Aigu »), `master_gain`, `space`, `warmth`, `brightness`, `drift`, `scale`, `sound`.
Un projet enregistré avec la 1.0 se rouvre avec les mêmes notes. L'automation des anciens numéros 08 et 16 n'est pas reprise.
Dans FL Studio, clic droit sur le paramètre dans le wrapper (ou Tools > Last tweaked) > Link to controller.
L'entrée MIDI est déclarée mais ignorée pour l'instant.

## Architecture
| Fichier | Rôle |
|---|---|
| Source/dsp/MicrotonalScale.h | Gammes, notes, intervalle microtonal |
| Source/dsp/Sounds.h | Sons préfaits |
| Source/dsp/Chorus.h | Chorus stéréo |
| Source/dsp/DroneVoice.h | Couches analogique et orgue, saturation |
| Source/dsp/OrganicDrift.h | Modulations lentes |
| Source/dsp/DroneEngine.h | Mixage, suréchantillonnage x2 (sous 80 kHz), globaux |
| Source/dsp/Decimator.h | Filtre de décimation |
| Source/dsp/StereoReverb.h | Réverbération (6 s, pré-délai 25 ms) |
| Source/dsp/OutputProtection.h | Limiteur -1 dBFS, anticipation 2 ms |
| Source/Plugin*, ParameterLayout.h, ui/ | JUCE, paramètres, interface |

Ajouter une gamme ou un son : à la fin de `kScales` ou `kSounds` seulement, sinon les projets existants changent.

## Limites connues
- Plafond du limiteur en crête d'échantillon (pas en true peak).
- Les noms de notes suivent les touches du piano (« E » et non « Fb »).

## À valider sous Windows
- Compilation MSVC et tests.
- Détection, automation, sauvegarde et réouverture d'un projet dans FL Studio.
- Écoute : absence de clics, équilibre du timbre, réverbération, consommation CPU.
- Interface avec la mise à l'échelle Windows (125 %, 150 %).
