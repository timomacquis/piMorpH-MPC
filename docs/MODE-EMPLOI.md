# πMorpH — Mode d’emploi

[English](USER-MANUAL.md)

Choisis un son. Joue une note. Fais voyager son timbre.

**πMorpH est un synthétiseur polyphonique à tables d’ondes.** Chaque voix explore un espace XY, suit un trajet et une orbite, puis traverse deux filtres. Enveloppes et LFO donnent vie à l’ensemble.

Ce guide décrit la version **0.3.0, Force Gen1 / ARM32** : interface « façade » sur six pages, **100 sons + INIT**, arpégiateur et LATCH.

## 1. Premier voyage

Charge πMorpH sur une piste Plugin.

Ouvre **PRESET**, en haut, et choisis un son. Les familles vont des basses aux nappes, plucks, leads, textures et claviers. **INIT**, en fin de liste, offre un départ simple.

Joue les pads ou lance une séquence. Pour entendre évoluer une nappe, maintiens un accord, ou allume **LATCH** (page ARP / PLAY) pour qu’il tienne tout seul.

Commence par **X / Y** dans SPACE, puis passe à MOTION pour mettre le timbre en mouvement.

Les six pages se choisissent en bas de l’écran : **SPACE, MOTION, FILTER / ENV, LFO, MOD, ARP / PLAY**. Touche un bouton puis tourne la molette, ou utilise les Q-Links. Un anneau orange autour d’un bouton montre sa valeur ; elle s’affiche aussi en dessous.

Les menus (forme de LFO, source, destination, mode d’arpège…) ouvrent un panneau compact ; **CLOSE** le referme sans changer le choix.

## 2. SPACE — Choisir son terrain

![SPACE sur la Force](images/space-force.png)

**X / Y** placent l’origine dans la table d’ondes. Entre deux positions, les formes se mélangent progressivement. Tourner X ou Y pendant qu’une note joue est sans craquement : le son glisse vers la nouvelle position en quelques millisecondes.

**TRANSPOSE** change le registre, de −24 à +24 demi-tons. **LEVEL** règle le volume ; **PAN**, le panoramique.

Les trois écrans :

- **WAVETABLE** : dix formes prises dans la table, de la première (WAVE 1, devant) à la dernière (LAST, au fond). **La ligne orange** est la forme qui joue, à la hauteur de la position actuelle.
- **PLAYED WAVE** : la forme jouée, en grand. Elle se redessine quand tu lâches X ou Y.
- **SPACE X / Y** : la croix est l’origine X / Y ; le point orange et sa petite traîne montrent où se trouve le son, trajet et orbite compris.

### Custom Wavetable — Ta propre matière

Sous le dessin, le nom de la table s’affiche à gauche. Touche **IMPORT**, puis choisis un WAV sur **DISKS** ou **USER**.

**Premier appui** : validation, **VALID en vert**, sans changer le son.

**Second appui** sur le même fichier : **LOADING en vert**, puis fermeture du panneau.

**ERROR :** apparaît en rouge en cas d’échec ; la table actuelle reste chargée.

| WAV | Canaux | Échantillons par forme | Formes |
|---|---|---|---|
| PCM 16 bits | Mono ou stéréo | 512 / 1 024 / 2 048 | 1 à 256 avec métadonnées cohérentes |
| PCM 32 bits | Mono ou stéréo | 512 / 1 024 / 2 048 | 1 à 256 avec métadonnées cohérentes |
| Flottant 32 bits | Mono ou stéréo | 512 / 1 024 / 2 048 | 1 à 256 avec métadonnées cohérentes |

Les métadonnées de cycles sont respectées : une table de 64 × 2 048 reste une table de 64 formes. Sans métadonnées, les exports de 256 formes sont reconnus par leur longueur ; les autres découpages doivent être non ambigus. La stéréo est moyennée en mono, le niveau normalisé en mémoire. La fréquence du WAV ne change pas la hauteur : 44,1 et 48 kHz sont acceptés.

Le preset et le projet mémorisent **le chemin du WAV** : garde-le au même endroit. Le fichier d’origine n’est jamais modifié.

## 3. MOTION — Dessiner le voyage

![MOTION sur la Force](images/motion-force.png)

Le déplacement commence avec chaque nouvelle voix. Sa durée suit le tempo de la Force.

La rangée du bas choisit le parcours :

- **FIXED** : pas de trajet ; l’orbite peut encore agir.
- **ONE SHOT** : un aller, puis maintien au dernier point.
- **LOOP** : retour au départ à chaque tour.
- **PING-PONG** : aller et retour.

**PATH** — **RATE** règle la durée d’un aller, de **1/16 à 4 BARS**. **DEPTH** dose l’écart du trajet autour de X / Y ; à zéro, le trajet ne déplace plus le son. **OFFSET** décale son point de départ. **POINTS** règle leur nombre, de **2 à 12**.

**ORBIT** — une ellipse s’ajoute au trajet : **RATE** (période), **WIDTH / HEIGHT** (taille ; les deux à zéro la retirent), **PHASE** (départ).

**POINT** — touche un numéro de couleur sous la carte pour choisir un point, puis règle **POINT X / Y**. **ADD POINT / REMOVE** ajoutent ou retirent un point.

La carte **PATH** montre les points numérotés (chacun garde sa couleur), un anneau sur le point choisi, la croix X / Y et le point orange du son avec sa traîne. La bande du bas déroule le trajet dans le temps : **X** en orange, **Y** en bleu.

## 4. FILTER / ENV — Ouvrir, creuser, sculpter

![FILTER / ENV sur la Force](images/filter-env-force.png)

Le son traverse **HP → LP** : passe-haut, puis passe-bas.

**HP CUTOFF** retire le grave ; **LP CUTOFF** referme l’aigu. **HP RES / LP RES** accentuent la zone de coupure. **DRIVE** pousse l’entrée des filtres. **KEYTRACK** fait suivre les coupures à la hauteur des notes. **HP ENV / LP ENV** appliquent l’enveloppe de filtre ; une valeur négative inverse son action.

**BYPASS, MS MK1, MS MK2** choisissent le caractère. En BYPASS, filtres et drive sont contournés.

Deux enveloppes par voix, **ATTACK, DECAY, SUSTAIN, RELEASE** :

- à gauche, en orange, l’**AMP ENVELOPE** façonne le volume ;
- à droite, en bleu, la **FILTER ENVELOPE** anime les coupures selon HP ENV / LP ENV.

Les petits graphes se règlent aussi au doigt : fais glisser une des quatre poignées. Pour un pluck : attaque courte, sustain bas, decay court. Pour une nappe : attaque et release longs.

**RESPONSE** montre la réponse combinée passe-haut → passe-bas, de 20 Hz à 20 kHz. C’est une réponse au repos : elle ne montre pas l’effet des enveloppes ni des modulations.

## 5. LFO — Ajouter du mouvement

![LFO sur la Force](images/lfo-force.png)

Deux LFO, à relier dans MOD. **ON** l’allume. Le menu choisit la forme :

- **SINE, TRIANGLE, RAMP UP, RAMP DOWN, SQUARE** pour les mouvements réguliers ;
- **SAMPLE & HOLD, RANDOM SMOOTH, RANDOM WALK, RANDOM LOOP** pour le hasard, par paliers ou plus souple ;
- **FREE CURVE** pour une courbe à toi, **BOUNCE** pour des rebonds.

**SYNC** cale la vitesse sur le tempo (sinon en Hz). **NOTE** redémarre le LFO à chaque nouvelle note ; éteint, il tourne librement. Les LFO sont partagés par toutes les voix.

**RATE, DEPTH, OFFSET, PHASE** règlent vitesse, quantité, décalage et départ. Selon la forme, des réglages s’ajoutent sur la même rangée : **WIDTH** (SQUARE), **STEP** (RANDOM WALK), **LENGTH / EVOLVE** (RANDOM LOOP), **GRAVITY / BOUNCE** (BOUNCE). En **FREE CURVE**, huit petits boutons **1 à 8** dessinent la courbe.

Le dessin montre **4 cycles** pour les formes régulières, **8** pour les formes aléatoires (aperçu : le hasard réel diffère).

**Un LFO allumé sans ligne dans MOD ne change pas le son.**

## 6. MOD — Relier les idées

![MOD sur la Force](images/mod-force.png)

Huit lignes : **SOURCE → DESTINATION → quantité**. Une quantité négative inverse l’action ; **OFF**, **NONE** ou une quantité à 0 neutralisent la ligne.

Sources : **LFO 1/2, AMP ENV, FILTER ENV, VELOCITY, NOTE, MOD WHEEL, PRESSURE**.

Destinations : **POSITION X/Y, PATH RATE, ORBIT RATE/WIDTH/HEIGHT, PITCH, HP/LP CUTOFF, HP/LP RESONANCE, AMPLITUDE, PAN**.

Essaie : **LFO 1 → POSITION Y → 6** pour un mouvement discret, **VELOCITY → LP CUTOFF → 10** pour ouvrir le son avec le jeu, **MOD WHEEL → POSITION X → 12** pour explorer le timbre à la molette.

Les lignes visant la même destination s’additionnent.

## 7. ARP / PLAY — Arpéger et jouer

![ARP / PLAY sur la Force](images/arp-play-force.png)

### ARP

L’arpégiateur joue les notes tenues en motif calé sur le tempo. Chaque note arpégée est une note πMorpH complète.

- **MODE** : OFF ou l’un des 20 modes (UP, DOWN, UP/DOWN, THUMB, PINKY, CONVERGE, DIVERGE, PLAYED, CHORD, RANDOM…).
- **RATE** : de la mesure au 1/64, triolets et pointées compris. Quand le transport joue, le motif démarre sur la grille.
- **REPEATS** : INF ou 1 à 16 cycles. **RETRIG** : OFF, à chaque NOTE, ou tous les 1/4, 1/2, BAR, 2 ou 4 BARS.
- **OCTAVES** (1 à 4), **GATE**, **CHANCE**, **OFFSET** (pas de départ, −8 à +8).

![Choix du mode d’arpège](images/arp-mode-force.png)

### PLAY

- **POLY / MONO / LEGATO** : accords ; une voix aux enveloppes redéclenchées ; une voix dont les notes liées gardent enveloppes et mouvement.
- **VOICES** : 1 à 8 voix (8 par défaut). Au-delà, la note la plus ancienne laisse sa place. Baisser VOICES allège le processeur seulement quand beaucoup de notes sonnent ensemble (accords, arpèges à long release).
- **GLIDE** : glissement de hauteur entre les notes, surtout en MONO ou LEGATO. **BEND RANGE** : étendue du pitch bend.
- **LATCH** garde les notes après relâchement, avec ou sans arpège : idéal pour les drones. Les notes posées ensemble sont gardées ensemble ; une fois tout relâché, la note ou l’accord suivant remplace le précédent. Éteindre LATCH relâche les notes tenues. La pédale de sustain tient aussi l’arpège.
- **PANIC** coupe toutes les notes.

## 8. Garder ses découvertes

Le menu **PRESET** contient **100 sons + INIT**, construits sur les 100 tables fournies ; Velvet Field est le premier. Les presets ne sont pas des sons finis : entre dedans, ils sont faits pour être retouchés.

Utilise la sauvegarde native de la Force pour conserver un preset ou ton projet : table choisie et réglages sont mémorisés ensemble.

**Depuis 0.2.0** : la page DELAY / REVERB est retirée, pour garder πMorpH léger. Les projets et presets 0.2.0 se rouvrent avec le même son de synthé, sans ces effets ; utilise ceux de la Force à la place. Les automations enregistrées sur des paramètres sont à refaire : leur numérotation a changé.

**Pour repartir simplement : charge INIT, joue une note et explore X / Y.**
