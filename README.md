# Treacle Vocal Chain — chaîne vocale 12 modules (VST3 / Standalone)

Réalisation indépendante construite à partir du cahier des charges « SYRUP Vocal Chain ».
Ce n'est pas une copie du plugin d'origine (algorithmes, presets, graphismes et mascotte non publiés) :
moteur DSP, presets et interface sont originaux.

## Compiler (Windows, le plus simple)
1. Créez un dépôt GitHub, envoyez-y tout le contenu de ce dossier (le dossier `.github` compris).
2. Onglet **Actions** → « Build Treacle VST3 » → téléchargez l'artefact `Treacle-Vocal-Chain-Windows-x64`.
3. Copiez `Treacle Vocal Chain.vst3` dans `C:\Program Files\Common Files\VST3`, puis rescannez les plugins du DAW.

Compilation locale : `cmake -B build -DTREACLE_BUILD_TESTS=OFF && cmake --build build --config Release --target Treacle_VST3`
(JUCE 8.0.8 est téléchargé automatiquement.)

## Contenu
- Chaîne : Tune → Gate → EQ → Comp → De-ess → Drive → Double → Chorus → Delay → Verb → Haze → Limit
- Rack : ordre par glisser-déposer, ajout/suppression, bypass par module et global, verrou, reset, presets par module,
  filtre par catégorie (Dyn/EQ/Color/Voice/Mod/Space) et recherche
- Undo/Redo (Ctrl+Z / Ctrl+Y), A/B, Save, presets d'usine (16) et utilisateur (`.tcpreset`)
- Dino : assistant local (FR/EN) qui traduit une description en réglages valides, avec aperçu, undo et A/B ; aucun audio envoyé
- Wet/dry global, gains d'entrée/sortie, compensation de latence communiquée à l'hôte
- Tests DSP : `treacle_dsp_test` (hauteur, gate, EQ, comp, de-ess, drive, delay, verb, limiteur, alignement…)

## Limites connues
- Tune : latence variable de 9 à 20 ms (14,5 ms rapportés), pas de préservation de formants.
- Limit : détection inter-échantillons estimée (pas de vrai oversampling).
- Dino : moteur à règles (mots-clés), pas un modèle de langage.
- Pas de format AU/AAX, d'installeur, de licence ni de mise à jour automatique.
- JUCE est sous licence AGPLv3 ou commerciale : à vérifier avant toute distribution.
