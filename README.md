# StealthCore

Splinter Cell-style stealth plugin for Unreal Engine 5. Provides a light/exposure meter, noise propagation on the navmesh, guard vision & hearing components, and interactable/shootable lights. Locomotion-agnostic components.

Status: beta (v0.1.0).

## Install (as git submodule)

From a UE5 project root:

```bash
mkdir -p Plugins
cd Plugins
git submodule add https://github.com/btn0s/StealthCore.git
cd ..
# regenerate project files, rebuild
```

Then follow [SETUP.md](SETUP.md) for the demo level walkthrough. Architecture is documented in [StealthPrototype_Architecture.md](StealthPrototype_Architecture.md).
