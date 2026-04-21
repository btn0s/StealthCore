# Stealth Prototype — Architecture

A single-map base system for a Splinter Cell spiritual successor, built on UE5.

## Design principle: two lighting systems

The visual lighting (what the camera renders) and the gameplay lighting (what the AI reacts to) are **separate**. Lumen handles the pixels; a lightweight component-based query handles gameplay. This lets you tune gameplay without fighting the renderer, and it mirrors the original Splinter Cell approach.

## Systems

### UStealthWorldSubsystem
A `UWorldSubsystem` that holds a registry of every active `UStealthLightComponent`. Avoids per-tick `GetAllActorsOfClass` calls. Lights register themselves on `BeginPlay`, unregister on `EndPlay` or when deactivated.

### UStealthLightComponent
An `ActorComponent` you add to any light-emitting actor. Exposes:
- `StealthIntensity` — 0–1 contribution weight (decoupled from visual intensity so you can tune gameplay separately).
- `StealthRadius` — cm; beyond this it contributes nothing.
- `bIsSpot`, `SpotConeHalfAngleDeg`, `SpotForward()` — optional cone gating.
- `bContributesToDetection` — kill switch (e.g., ambient fill light).
- `bActive` — toggled by gameplay (shot-out bulbs, switched-off lamps).

### AStealthLight
An `AActor` wrapping a `UPointLightComponent` or `USpotLightComponent` plus a `UStealthLightComponent` kept in sync. Exposes `TurnOn/TurnOff/Toggle`, a `ShootOut` that disables both the visual and gameplay contribution, and a `TakeDamage` override so a bullet trace can kill a bulb.

### UStealthTargetComponent
On the player. Every `UpdateInterval` seconds (not every frame), it:
1. Reads the active light list from the subsystem.
2. For each light within its `StealthRadius`, computes distance attenuation (quadratic falloff).
3. If the light is a spot, checks the cone; skips out-of-cone lights.
4. Runs a single line trace from the light to the sample point on the player (chest). Skipped if occluded.
5. Sums `StealthIntensity * attenuation` contributions, adds an `AmbientExposure` floor, clamps 0–1.

Broadcasts `OnExposureChanged(float)` so the HUD and AI can subscribe.

Crouching reduces the sample height and adds a small flat reduction — cheap stand-in for "smaller silhouette."

### AStealthCharacter
`ACharacter` with walk/crouch/sprint, Enhanced Input, a `UStealthTargetComponent`, and a simple interact trace for light switches and shootable bulbs.

### UGuardVisionComponent
On the guard. Every tick:
1. Computes distance and cone angle to the player.
2. Reads the player's current exposure from the target component.
3. Maps exposure to an **effective sight range**: dark players get spotted only up close, lit players from far away.
4. Runs a single LOS trace.
5. Accumulates a `DetectionLevel` 0–1 that rises while visible (rate scaled by exposure and proximity) and decays when not.
6. Emits state transitions: **Patrol → Suspicious (>= 0.3) → Alerted (>= 1.0)**.

### AStealthGuard
`ACharacter` with the vision component, a simple patrol-point walker, and stubbed behavior on each state change (log + color change on the debug HUD for now).

### AStealthHUD
Canvas-drawn debug overlay:
- Exposure meter (0–1 bar, colored green → yellow → red).
- For each guard in the world: name, state, detection level bar.

This is the single most important tool for tuning. You will stare at this HUD for hours.

### AStealthGameMode
Wires default pawn class and HUD class.

## Data flow

```
AStealthLight ──► UStealthLightComponent ──► UStealthWorldSubsystem (registry)
                                                        │
                                                        ▼
AStealthCharacter ──► UStealthTargetComponent ──► samples registry → exposure
                                                        │
                                                        ▼
                                             OnExposureChanged(float)
                                                        │
                                   ┌────────────────────┴─────────────────────┐
                                   ▼                                          ▼
                           AStealthHUD (meter)                  UGuardVisionComponent (AI)
```

## Deliberate non-goals for the prototype

- No cover/lean system yet.
- No sound/noise propagation.
- Guard behaviors on alert are stubs — no search patterns, no weapons.
- No animations beyond UE's default third-person.
- No save/load, no pause menu, no settings.

These are the next features after you have the base feeling right. Don't build them until the exposure meter and vision cone agree with your eyes and the game already feels tense with just one guard and ten lights.

## Tuning philosophy

The magic is in numeric tuning, not code. Plan to spend most of your prototype time in the debug HUD adjusting:
- `StealthIntensity` per light (often 0.3–0.8; rarely 1.0).
- `StealthRadius` (usually shorter than the visual radius).
- Player `AmbientExposure` (0.05–0.15 feels good — never truly invisible).
- Guard `MinSightRange` (dark) vs `MaxSightRange` (fully lit).
- `DetectionRateBase` and `DecayRate`.

Make these `EditAnywhere` (they are) and tune in-editor while playing.
