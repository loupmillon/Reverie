# Reverie 1.4 — instrument drone microtonal (VST3)

28 sources permanentes : deux rangées de sept notes à une octave d'écart, sans doublon, chacune avec sa variante à +50 cents et un levier de pitch bend. 24 gammes (12 mineures naturelles, 12 majeures), décalage d'octave et 71 sons.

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
| Levier | Pitch bend de la note, de -200 à +200 cents. Il reste où on le laisse ; aimanté à 5 cents près sur 0, ±100 et ±200. Shift : réglage fin, sans aimant. Molette : par pas. Double-clic : retour à 0 |
| Menu GAMME | Change les notes ; chaque potard garde son degré et ses réglages |
| OCTAVE -1 / +1 | Décale les deux rangées ensemble, de -2 à +3 octaves |
| Menu SON | Change le timbre, en fondu ; les réglages globaux restent en place. La molette sur le menu fait défiler les sons |

L'écran montre la sortie audio et réagit au réglage touché, à la souris comme en automation.

La tonique de la rangée grave est entre C3 et B3 quand OCTAVE est à 0. La rangée aiguë reprend les sept mêmes notes une octave plus haut. Le levier n'agit pas sur la variante à +50 cents.

## Sons
| Famille | Sons |
|---|---|
| Origine | Reverie |
| Keys | Tine fanée, Piano de verre, Anche cassette, Orgue 88, Feutre, Clavier opale, Lames de nuit, Célesta poussière, Clavier de cire, Piano sous la neige, Tine liquide, Orgue de poche |
| Lead | Lead solaire, Ruban, Onde de minuit, Cuivre lent, Hautbois perdu, Lead horizon, Fil d'or, Chant profond, Sirène douce, Comète |
| Analogique | Chorus d'hiver, Cordes fatiguées, Cire chaude, Velours rouge, Braise, Polysynthé 82, Phase ambrée, Lampes tièdes, Cordes 76, Sous-bois |
| Planant | Nébuleuse, Aurore, Cathédrale, Boréal, Glacier, Océan lent, Constellation, Marée, Lucioles, Aube polaire, Grande nef |
| Rond | Velours, Flûte de brume, Abysses, Galet, Bulle, Ouate |
| Tranchant | Rasoir, Néon, Fil de fer, Givre, Lame de phase, Éclat |
| Texture | Poussière, Souffle, Cassette, Circuit plié, Essaim, Voix de synthèse, Vinyle sous la pluie, Moteur lent, Radio lointaine |
| Créatif | Carillon, Méduse, Bouche d'ombre, Balancier, Cristal liquide, Horloges |

Chaque son règle aussi ses effets : chorus, phaser, delay ping-pong, shimmer et dosage de la réverbération, que SPACE multiplie. Les keys sont le corps tenu d'un clavier, sans attaque, puisqu'il n'y a ni MIDI ni enveloppe. Dans Marée, Lucioles, Balancier ou Horloges, chaque note apparaît et s'efface à son propre rythme : une note tout juste ouverte peut mettre un instant à se faire entendre.

Rasoir, Nébuleuse et plusieurs sons de la 1.3 mélangent des scies désaccordées de part et d'autre de la note (9 à 28 cents) ; la hauteur centrale ne bouge pas. Les sons « bande usée » y ajoutent un léger flottement de hauteur.

## Automation et contrôleurs
50 paramètres exposés. Identifiants : `note_XX_gain`, `note_XX_micro_gain` et `note_XX_bend` (XX de 01 à 07 : « Grave », de 09 à 15 : « Aigu »), `master_gain`, `space`, `warmth`, `brightness`, `drift`, `scale`, `sound`, `octave`.
Un projet enregistré avec la 1.0 se rouvre avec les mêmes notes. L'automation des anciens numéros 08 et 16 n'est pas reprise.
Dans FL Studio, clic droit sur le paramètre dans le wrapper (ou Tools > Last tweaked) > Link to controller.
L'entrée MIDI est déclarée mais ignorée pour l'instant.

## Architecture
| Fichier | Rôle |
|---|---|
| Source/dsp/MicrotonalScale.h | Gammes, notes, intervalle microtonal |
| Source/dsp/Sounds.h | Sons préfaits |
| Source/dsp/Chorus.h | Chorus stéréo |
| Source/dsp/Effects.h | Formants, réduction de bits, trémolo, phaser, delay ping-pong, shimmer |
| Source/dsp/DroneVoice.h | Couches analogique et orgue, saturation |
| Source/dsp/OrganicDrift.h | Modulations lentes |
| Source/dsp/DroneEngine.h | Mixage, suréchantillonnage x2 (sous 80 kHz), globaux |
| Source/dsp/Decimator.h | Filtre de décimation |
| Source/dsp/StereoReverb.h | Réverbération (6 s, pré-délai 25 ms) |
| Source/dsp/OutputProtection.h | Limiteur -1 dBFS, anticipation 2 ms |
| Source/ScopeBuffer.h, ui/Screen.h | Sortie audio lue par l'écran, forme d'onde et animations |
| Assets/, Source/ui/Assets.h | Potards, touches, leviers et façade rendus en 3D ; police Hanken Grotesk (licence OFL jointe) |
| Tools/render/ | Modèles 3D : `bois.py`, `knobs.py`, `parts.py`, `panel.py`, puis `pack.py` (Python 3.13, `pip install bpy pillow numpy`) |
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
