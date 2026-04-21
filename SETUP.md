# StealthCore — Setup

Walkthrough from empty machine to a running prototype with the plugin.

## 0. What you're getting

A UE5 plugin `StealthCore` that adds:

- `UStealthTargetComponent` — 0–1 exposure query on the player
- `UStealthNoiseEmitterComponent` — emits noise events, auto footsteps by velocity
- `UStealthHearingComponent` — navmesh-propagated hearing for AI
- `UStealthLightComponent` + `AStealthLight` — toggleable/shootable gameplay lights
- `UGuardVisionComponent` + `AStealthGuard` — cone + distance + LOS + exposure-weighted detection, patrol/suspicious/investigating/alerted
- `AStealthNoiseMaskVolume` — noise-masking zones
- `AStealthHUD` — debug overlay
- A demo character (`ADemoStealthCharacter`) and GameMode (`ADemoStealthGameMode`) so you can run the plugin in a blank project with no extra assets

The plugin is locomotion-agnostic. The demo character is a plain capsule; your real game attaches the stealth components to whatever character class your locomotion framework uses (ALS-Refactored, GAS, custom).

## 1. Create the project

1. Epic Launcher → launch UE 5.4+ → **New Project → Games → Blank → C++**.
2. Target Platform: Desktop. Starter Content: off. Raytracing: your call (Lumen works either way).
3. Name it whatever. Click Create.

Wait for it to compile and open.

## 2. Drop in the plugin

1. Close the editor.
2. In your project folder (next to `YourGame.uproject`), create a `Plugins/` directory if it doesn't exist.
3. Copy the entire `StealthCore/` folder (containing `StealthCore.uplugin` and `Source/`) into `Plugins/`.

Your tree should look like:
```
YourGame/
├── YourGame.uproject
├── Source/YourGame/
└── Plugins/
    └── StealthCore/
        ├── StealthCore.uplugin
        └── Source/StealthCore/
            ├── StealthCore.Build.cs
            ├── Public/
            └── Private/
```

4. Right-click `YourGame.uproject` → **Generate Visual Studio project files** (Windows) or **Services → Generate Xcode project** (macOS). Regenerate so the IDE sees the plugin.
5. Build from your IDE (or double-click `YourGame.uproject` — it will prompt to rebuild missing modules and take care of it). First build takes 2–5 minutes.

If the build fails, see **Troubleshooting** at the bottom.

## 3. Set up Input mappings (legacy)

The demo character uses the legacy axis/action input system so you don't have to author Input Action assets just to test.

**Project Settings → Input → Bindings**:

Action Mappings:
- `Sprint` — Left Shift
- `Crouch` — Left Ctrl
- `Interact` — E
- `Fire` — Left Mouse Button

Axis Mappings:
- `MoveForward` — W (+1.0), S (-1.0)
- `MoveRight` — D (+1.0), A (-1.0)
- `Turn` — Mouse X (+1.0)
- `LookUp` — Mouse Y (-1.0)

(When you migrate to your real character, switch to Enhanced Input. Nothing in the plugin requires the legacy system; it's only the demo character.)

## 4. Build the test level

1. **File → New Level → Basic**.
2. Save it as `L_StealthTest` in Content.
3. Scale the floor up so there's room for a small building. Drop some wall meshes from Engine Content (Cube works fine) to create two rooms connected by a hallway. Rough floorplan:
   ```
   ┌──────────┐      ┌──────────┐
   │  Room A  │──H──▶│  Room B  │
   │   (dark) │      │  (lit)   │
   └──────────┘      └──────────┘
   ```
4. **Place Actor → Volumes → Nav Mesh Bounds Volume.** Scale it to cover the whole playable area. Press **P** to visualize the navmesh (green). If it doesn't generate, hit **Build → Build Paths**. Navmesh is required for hearing propagation and guard patrol.
5. Set the level's ambient/directional light low (dim/moonlight). The stealth system needs darkness to exist.

## 5. Create Blueprint subclasses

In Content, make a folder `Stealth/BP`. Right-click → **Blueprint Class**:

- `BP_StealthLight` — parent: `StealthLight`. Open it. Set `Use Spot Light` = true if you want a cone. Set `Stealth Light Comp → Stealth Intensity` to ~0.7, `Stealth Radius` to 900. In the viewport, add a `StaticMesh` to the `BulbMesh` slot (a sphere is fine) so there's something to shoot.
- `BP_StealthGuard` — parent: `StealthGuard`. Open it. Assign the UE mannequin skeletal mesh (`SKM_Manny_Simple` or `SKM_Quinn_Simple`) and the ABP if you want idle animation. You don't need real anims to test — a T-pose works. The `Vision`, `Hearing`, and `Noise` components are already attached by the C++ parent.
- `BP_PatrolPoint` — parent: `Actor`. Just add a small arrow or sphere for visibility. We only use its world location.
- `BP_NoiseMaskVolume` — parent: `StealthNoiseMaskVolume`. Resize the Box component in the defaults as needed.

## 6. Populate the level

1. Place 3–5 `BP_StealthLight`s in Room B. Raise one so it's clearly casting a pool of light on the floor. Place a single dim one in the hallway. Leave Room A dark except for maybe one low-intensity light.
2. Place ~6 `BP_PatrolPoint`s in a loop that goes through both rooms and the hallway.
3. Place one `BP_StealthGuard`. In its Details, expand **Patrol Points** and assign the patrol point actors in order.
4. Place one `BP_NoiseMaskVolume` near the hallway, raise its `Ambient Contribution` to 0.25 — that's your "running generator" pocket.
5. Add a `PlayerStart` somewhere in Room A.

## 7. Set the GameMode

Two options:

**Per-level (recommended for the prototype):** open World Settings (Window → World Settings), set **GameMode Override** to `DemoStealthGameMode`.

**Project-wide:** Project Settings → Maps & Modes → Default GameMode → `DemoStealthGameMode`.

## 8. Play

Hit **Play** (Alt+P for standalone, or PIE). You should see:
- A debug HUD top-left with an **Exposure** bar and a **Noise** bar, plus one entry per guard.
- Walking in Room B spikes Exposure. Walking in Room A keeps it near zero.
- Sprinting or firing spikes Noise. The guard hears it (navmesh-routed), enters **Investigating**, walks to where the noise came from, looks around, returns to patrol.
- Standing in the guard's cone in Room B makes their detection bar climb fast. In Room A, slowly. Behind a wall, not at all.
- Press **E** pointed at a light to toggle it. Exposure in that room collapses.
- **LMB** pointed at a light bulb damages it; one hit shoots it out.
- Standing inside the Noise Mask Volume raises the guard's hearing threshold — sprinting through it doesn't trigger them if they're around a corner.

This is the base loop. Tune from here.

## 9. Tuning loop

You will spend most of your prototyping time here. Set your window side-by-side with the editor:

- Light pool too big on the HUD? Lower `Stealth Radius` on that light.
- Dark spots feel "too safe"? Raise `Ambient Exposure` on your player's `StealthTarget` component (0.08 → 0.15).
- Guard spots you from across the map in dim light? Lower `Max Sight Range` or raise `Min Sight Range` gap.
- Detection fills too fast? Lower `Detection Rate Base`. Too slow to ever lose you? Raise `Detection Decay Rate`.
- Guards "hear" through walls they shouldn't? They shouldn't — that means your navmesh doesn't cover the area blocking. Rebuild paths.

## 10. Swap in ALS-Refactored (when you're ready)

1. Grab ALS-Refactored from its GitHub, drop into `Plugins/` next to `StealthCore`.
2. In your GameMode (make your own — don't modify the demo one), set `DefaultPawnClass` to your ALS-Refactored-derived character. Keep `HUDClass = AStealthHUD`.
3. Open that character's Blueprint. **Add Component → Stealth Target Component**. **Add Component → Stealth Noise Emitter Component**. Defaults are fine.
4. Switch the player start / game mode and hit Play. Same HUD, same behavior, better locomotion.

The plugin doesn't know or care what character class you use. It only requires that the character has the two components.

## 11. Git

Example `.gitignore` for the project root:

```
# Unreal
Binaries/
Build/
DerivedDataCache/
Intermediate/
Saved/
*.sln
*.suo
*.xcodeproj
*.xcworkspace
.vs/

# IDE
.idea/
.vscode/

# OS
.DS_Store
Thumbs.db

# UE plugin build artifacts (commit source, not build output)
Plugins/**/Binaries/
Plugins/**/Intermediate/
```

Commit: the `.uproject`, `Source/`, `Content/`, and `Plugins/StealthCore/{StealthCore.uplugin, Source/}`. Don't commit `Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/`.

If you later want to extract `StealthCore` as its own reusable repo: `git subtree split --prefix=Plugins/StealthCore -b stealthcore-split`, push that branch to a new repo, then in this project replace the folder with a submodule pointing at it.

## Troubleshooting

**"Module 'StealthCore' could not be loaded" on editor startup.**
Your plugin didn't compile. Open the IDE, check the build output for the real error. Common causes: typo in a header, missing include, `STEALTHCORE_API` not applied to a class that's referenced across files.

**Build error: cannot find `NavigationPath.h`.**
Make sure `NavigationSystem` is in the `PublicDependencyModuleNames` of `StealthCore.Build.cs` (it is, by default).

**Guards don't move.**
No navmesh. Drop a `NavMeshBoundsVolume`, press **P** to verify green coverage, **Build → Build Paths**.

**Guards hear me through walls.**
Navmesh covers the wall (it shouldn't — walls should block). Check the navmesh visualization; rebuild paths after any geometry change.

**Demo input does nothing.**
You didn't add the legacy input mappings (Section 3). The demo character uses `BindAxis`/`BindAction` with names — if the names aren't in Project Settings, nothing fires.

**Exposure never changes.**
Either no lights are using `BP_StealthLight` (must derive from `AStealthLight`; a plain PointLight actor is invisible to gameplay), or your player isn't the demo character (check GameMode).

**I replaced the demo character but the HUD is empty.**
The HUD looks up components by class — make sure your character has `UStealthTargetComponent` and `UStealthNoiseEmitterComponent` attached.
