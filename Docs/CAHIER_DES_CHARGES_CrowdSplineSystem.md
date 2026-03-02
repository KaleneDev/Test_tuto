# Cahier des charges - Crowd Spline System (UE5 C++)

## 1. Objectif

Creer un systeme C++ pour:
- Generer plusieurs splines paralleles (gauche/droite) depuis une spline maitre.
- Assigner des acteurs (MetaHuman, Character, props) aux lanes.
- Deplacer ces acteurs avec vitesse configurable et fenetre temporelle en frames.
- Offrir une interface simple dans le Details panel.

---

## 2. Architecture retenue

### 2.1 Classes principales

1. `ACrowdSplineManagerActor`
- Orchestrateur.
- Contient la spline maitre.
- Declenche `Rebuild` et applique les assignations.

2. `UCrowdSplineLaneGeneratorComponent`
- Genere les lanes gauche/centre/droite.
- Gere `LaneSpacing`, projection sol optionnelle, debug des lanes.
- Reutilise les `SplineComponent` de lanes existants au rebuild (pas de destruction systematique) pour eviter les crashes editor pendant le deplacement de points.

3. `UCrowdSplineAssignmentComponent`
- Gere l assignation des acteurs:
  - `Manual`
  - `Random`
  - `WeightedRandom`
- Produit une liste resolue prete a etre appliquee.

4. `UCrowdSplineFollowerComponent`
- Attache a chaque acteur follower.
- Deplacement selon:
  - vitesse
  - frames start/end
  - mode (OneShot/Loop/PingPong)
- Orientation optionnelle sur la tangente spline.

### 2.2 Types partages

Dans `CrowdSplineTypes.h`:
- `ECrowdSplineMovementMode`
- `ECrowdAssignmentMode`
- `FCrowdFrameWindow`
- `FCrowdFollowerAssignment`
- `FCrowdResolvedFollowerAssignment`

---

## 3. Flux fonctionnel

1. L utilisateur place/edite la spline maitre dans `ACrowdSplineManagerActor`.
2. `RebuildCrowdSystem()`:
   - regenere les lanes via `UCrowdSplineLaneGeneratorComponent`.
   - applique les assignations si active.
3. `ApplyAssignmentsToFollowers()`:
   - obtient les assignations resolues.
   - cree/reutilise `UCrowdSplineFollowerComponent` sur chaque acteur.
   - injecte lane, vitesse, fenetre, mode.
4. Chaque follower se deplace en `TickComponent`.

---

## 4. Parametres exposes

### 4.1 Manager Actor

- `bAutoRebuildInConstruction`
- `bApplyAssignmentsOnRebuild`
- Boutons:
  - `RebuildCrowdSystem()`
  - `ApplyAssignmentsToFollowers()`

### 4.2 Lane Generator

- `LeftLaneCount`
- `RightLaneCount`
- `bIncludeCenterLane`
- `LaneSpacing`
- `bProjectLanePointsToGround`
- `GroundTraceChannel`
- `GroundTraceDistance`
- `GroundOffsetZ`
- `bDrawLaneDebug`

### 4.3 Assignment

- `AssignmentMode`
- `ActorsToAssign`
- `ManualAssignments`
- `DefaultSpeedCmPerSec`
- `DefaultFrameWindow`
- `DefaultMovementMode`
- `RandomSeed`
- `LaneWeights`

### 4.4 Follower

- `TargetSpline`
- `SpeedCmPerSec`
- `FrameWindow` (`StartFrame`, `EndFrame`, `FramesPerSecond`)
- `MovementMode`
- `StartDistanceOffset`
- `bAlignToSpline`

---

## 5. Extensions pertinentes (prochaines iterations)

1. Variance vitesse par acteur (min/max).
2. Spawn offset aleatoire sur distance pour eviter depart "en bloc".
3. Evitement minimal inter-acteurs (distance de securite).
4. Culling distance camera + update rate pour performance foule dense.
5. Pooling de personnages pour eviter spawn/destroy repetes.
6. Integration Sequencer (pilotage via timeline/cinematic).
7. Filtres de lanes par type d acteur (ex: MetaHuman uniquement sur lanes centrales).

---

## 6. Criteres d acceptance

- [ ] Les lanes sont generees correctement autour de la spline maitre.
- [ ] Le spacing est respecte a gauche et a droite.
- [ ] L assignation manuelle place les acteurs sur la lane cible.
- [ ] L assignation random est reproductible avec `RandomSeed`.
- [ ] Le mode `WeightedRandom` respecte globalement les poids.
- [ ] Chaque acteur respecte sa vitesse et sa fenetre de frames.
- [ ] Les modes OneShot/Loop/PingPong fonctionnent.
- [ ] Le rebuild en construction met a jour lanes et followers.

---

Document: Cahier des charges - Crowd Spline System  
Version: 1.0
