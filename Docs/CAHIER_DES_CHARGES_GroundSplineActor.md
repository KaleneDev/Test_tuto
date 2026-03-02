# Cahier des charges - Spline au sol (UE5)

## 1. Objectif

Creer un actor spline au sol sous Unreal Engine 5 (Blueprint ou C++) qui permet de:
- Placer une spline.
- Activer/desactiver le snap au sol des points.
- Recalculer la hauteur des points via Line Trace.
- Suivre le relief entre 2 points manuels avec des points intermediaires non controlables.

Usage cible: chemins, routes, rails, sentiers, tuyaux, guides de level design.

---

## 2. Perimetre fonctionnel

### 2.1 Fonctions principales

| ID | Fonction | Description | Priorite |
|---|---|---|---|
| F01 | Spline editable | Une spline editable dans la scene. | P0 |
| F02 | Snap On/Off | Bool pour activer/desactiver la projection au sol. | P0 |
| F03 | Reprojection | Fonction qui reprojette tous les points au sol. | P0 |
| F04 | Mise a jour auto | Recalcul automatique en Construction Script si active. | P1 |
| F05 | Rendu spline mesh (optionnel) | Creation de Spline Mesh Components le long de la spline. | P2 |
| F06 | Subdivision terrain | Ajouter N points intermediaires non controlables entre 2 points manuels pour epouser le relief. | P0 |

### 2.2 Regles de snap

- Si `SnapToGround = true`:
  - Chaque point de spline est trace verticalement vers le bas.
  - La coordonnee Z prend la valeur du `Impact Point`.
- Si `SubdivisionsPerSegment > 0`:
  - Entre chaque paire de points manuels, generer N points intermediaires.
  - Ces points servent uniquement a suivre le relief, sans etre exposes comme points manuels a editer.
  - Le nombre N est configurable par l utilisateur.
- Si `SnapToGround = false`:
  - Le point conserve sa position saisie.
- Si aucun hit:
  - Le point reste a sa position actuelle.

---

## 3. Architecture Blueprint UE5

## 3.1 Asset cible

- Nom: `BP_SplineAuSol`
- Type: `Actor`
- Prefix: `BP_`

### 3.2 Composants

1. `DefaultSceneRoot` (racine)
2. `ControlSpline` (`SplineComponent`) - **obligatoire**, spline manuelle editable
3. `Spline` (`SplineComponent`) - spline de rendu generee (points intermediaires, non controlee directement)
4. `SplineMesh` dynamiques - **optionnel** (crees a l execution)

Note implementation C++ actuelle:
- Le root component reste `Spline` pour compatibilite des instances existantes.
- `ControlSpline` reste la spline manuelle editable (handles utilisateur).
- Le header de l actor declare explicitement `FPropertyChangedEvent` (scope editor) pour fiabiliser IntelliSense hors build unity/PCH implicite.
- La notification d affichage spline editor utilise l API experimentale UE et est encadree pour eviter les alertes deprecation C4996 sans changer le comportement.
- `SubdivisionsPerSegment` est expose avec une borne max de `512` cote C++ (Details panel).
- Un mode `Quick Setup` est disponible via presets (`Balanced`, `High Quality`, `Performance`, `Debug`) avec un bouton `ApplyPresetProfile()` (`Call In Editor`).

### 3.3 Variables exposees (Details panel)

| Nom | Type | Defaut | Editable | Description |
|---|---|---|---|---|
| `SnapToGround` | Boolean | `true` | Instance Editable | Active le snap au sol |
| `TraceChannel` | TraceTypeQuery / ECollisionChannel | `WorldStatic` | Instance Editable | Canal de trace |
| `TraceDistance` | Float | `10000.0` | Instance Editable | Longueur de trace vers le bas (cm) |
| `TraceOriginOffset` | Float | `50.0` | Instance Editable | Offset +Z du depart de trace |
| `UpdateInConstruction` | Boolean | `true` | Instance Editable | Recalcul en Construction Script |
| `DrawDebugTrace` | Boolean | `false` | Instance Editable | Debug visuel des traces |
| `GroundOffsetZ` | Float | `0.0` | Instance Editable | Decalage final en Z apres hit |
| `SubdivisionsPerSegment` | Integer | `8` | Instance Editable | Nombre de points intermediaires non controlables entre 2 points manuels |
| `PreserveManualKeys` | Boolean | `true` | Instance Editable | Conserver les points manuels comme seules cles de controle |
| `ReparamStepsPerSegment` | Integer | `16` | Instance Editable | Densite de reparametrage appliquee aux splines (`Reparam Steps Per Segment`) |
| `UsePresetSettings` | Boolean | `false` | Instance Editable | Active l interface de presets rapide |
| `PresetProfile` | Enum | `Balanced` | Instance Editable | Profil de reglage rapide pour appliquer un lot de valeurs |

Variables optionnelles pour rendu:

| Nom | Type | Defaut | Description |
|---|---|---|---|
| `UseSplineMesh` | Boolean | `false` | Active rendu mesh |
| `SplineMeshStaticMesh` | Static Mesh | `None` | Mesh a instancier par segment |
| `SplineMeshMaterial` | Material Interface | `None` | Materiau optionnel |
| `SplineMeshForwardAxis` | ESplineMeshAxis | `X` | Axe longitudinal du mesh |

---

## 4. Implementation Blueprint (nodes)

## 4.1 Fonctions a creer

1. `SnapSplinePointToGround(PointIndex: int)`
2. `UpdateSplinePointsToGround()`
3. `GenerateSnappedSplineWithSubdivisions()`
4. `RebuildSplineMeshes()` (optionnel)

### 4.2 Fonction `SnapSplinePointToGround`

Logique:
1. `Get Location at Spline Point` (World, index = `PointIndex`) -> `PointWorld`
2. `Start = PointWorld + (0,0,TraceOriginOffset)`
3. `End = Start - (0,0,TraceDistance)`
4. `LineTraceByChannel(Start, End, TraceChannel)`
5. `Branch` sur `ReturnValue` (hit)
6. Si hit:
   - `NewLoc = PointWorld`
   - `NewLoc.Z = Hit.ImpactPoint.Z + GroundOffsetZ`
   - `Set Location at Spline Point` (World, index `PointIndex`, loc `NewLoc`, `UpdateSpline = false`)
7. Si `DrawDebugTrace = true`:
   - `Draw Debug Line` (Start, End, couleur selon hit/miss)

Notes:
- Ignorer `self` dans le trace (`Actors to Ignore`).
- Garder `UpdateSpline = false` dans la boucle pour eviter cout inutile.

### 4.3 Fonction `UpdateSplinePointsToGround`

Logique:
1. `Branch` sur `SnapToGround`
2. Si false -> `Return`
3. `NumPoints = Get Number of Spline Points`
4. `ForLoop` de `0` a `NumPoints - 1`
5. A chaque iteration -> appeler `SnapSplinePointToGround(Index)`
6. Fin de boucle -> `Update Spline`
7. Si `UseSplineMesh = true` -> appeler `RebuildSplineMeshes`

### 4.4 Fonction `GenerateSnappedSplineWithSubdivisions`

Objectif:
- Garder les points manuels comme controles principaux.
- Injecter des points intermediaires pour coller au relief entre 2 points manuels.

Logique:
1. Lire les points manuels (reference utilisateur).
2. Vider/reconstruire la spline de rendu.
3. Pour chaque segment manuel `(P0 -> P1)`:
   - Ajouter `P0`.
   - Pour `i` de `1` a `SubdivisionsPerSegment`:
     - `t = i / (SubdivisionsPerSegment + 1)`
     - `P = Lerp(P0, P1, t)`
     - Snap de `P` au sol via trace.
     - Ajouter `P` comme point intermediaire.
4. Ajouter `P1`.
5. `UpdateSpline`.

Contraintes:
- Les points intermediaires ne doivent pas etre exposes comme points manuels de controle.
- Le nombre de subdivisions doit etre editable dans le Details panel.
- Si `SubdivisionsPerSegment = 0`, comportement identique au mode standard.

### 4.5 Construction Script

Logique:
1. `Branch` sur `UpdateInConstruction`
2. Si true -> `UpdateSplinePointsToGround`
3. Si `UseSplineMesh = true` et `UpdateInConstruction = false` -> `RebuildSplineMeshes` (pour garder rendu coherent)

### 4.6 Event Graph (runtime)

Option simple:
- `BeginPlay`:
  - Si `SnapToGround = true` -> `UpdateSplinePointsToGround`

Option editor utility:
- Ajouter un `Call In Editor` sur une fonction `ReSnapNow()` qui appelle `UpdateSplinePointsToGround`.

---

## 5. Rendu Spline Mesh (optionnel)

Dans `RebuildSplineMeshes()`:
1. Supprimer les anciens `SplineMeshComponent` crees dynamiquement.
2. Lire `NumPoints`.
3. Pour chaque segment `i` de `0` a `NumPoints - 2`:
   - Creer `Add Spline Mesh Component`
   - `Get Location and Tangent at Spline Point` pour `i` et `i+1` (Local)
   - `Set Start and End`
   - `Set Static Mesh` (`SplineMeshStaticMesh`)
   - `Set Forward Axis` (`SplineMeshForwardAxis`)
   - Appliquer `SplineMeshMaterial` si defini

---

## 6. Etapes de creation dans UE5

1. Content Browser -> `Blueprint Class` -> `Actor` -> nommer `BP_SplineAuSol`.
2. Ajouter composant `Spline`.
3. Creer les variables du tableau section 3.3.
4. Creer les fonctions section 4.1 et reproduire la logique node par node.
5. Brancher `Construction Script` et `BeginPlay`.
6. Compiler, sauvegarder, poser l acteur dans la map.
7. Editer les points de spline en viewport et verifier le snap.

---

## 7. Critere d acceptance (tests)

- [ ] Avec `SnapToGround = true`, tous les points se calent sur le sol.
- [ ] Avec `SnapToGround = false`, les points gardent leur Z manuel.
- [ ] Aucun crash si un point ne touche rien.
- [ ] Le recalcul fonctionne en Construction Script.
- [ ] Option `ReSnapNow()` (Call In Editor) fonctionnelle.
- [ ] Option Spline Mesh n ajoute pas de composants orphelins.
- [ ] Avec `SubdivisionsPerSegment > 0`, la spline suit le relief entre 2 points manuels eloignes.
- [ ] Les points intermediaires ne sont pas manipulables comme points de controle principaux.

---

## 8. Notes UE5

- Compatible UE5.0+ (Blueprint pur).
- `LineTraceByChannel` peut differer legerement selon version (pin names), la logique reste identique.
- Pour Landscape, `WorldStatic` est en general suffisant.

---

Document: Cahier des charges - Spline au sol  
Version: 1.2 (UE5)
