# Cut Content Combat

![Cut Content Combat](artwork/cover.png)

Take a machine gun off a vehicle, dodge military kicks and fight armed planes in free roam. Only the Signature Gun options require DLC.

- **Detach Machine Gun** lets you keep the turret gun. Hold Left Ctrl through a normal turret exit with an empty carry slot.
- **Military Kick** lets soldiers kick at close range. Running Kick lets them start while approaching. Dodge before contact to avoid damage.
- **Aerial Combat** lets hostile fighters already in the air attack your plane or helicopter. Fighter Pursuit lets pilots follow for up to 850 m, lead crossing targets and fire within 185 m.

## Signature Gun

Draw the Signature Gun alone, select fragmentation grenades and enter Fine Aim. Press Fire Left to launch a grenade or Fire Right to shoot. Throw Explosives still throws by hand. The grenade keeps its usual fuse and uses your grenade supply.

Set **Offhand Launch** to Dual Wield to launch with the Signature Gun in either hand. Left Hand Fire also lets you shoot the left gun in Fine Aim with other pistol pairs.

Disable Offhand Launch to use Throw Explosives for a faster, flatter throw. Enable Muzzle Launch to fire from the pistol instead. Disable Require Fine Aim to use the selected throw from the hip.

See [research notes](RESEARCH.md) and the [mounted gun reference](https://justcause.fandom.com/wiki/Mounted_Gun).

## Installation

Requires Steam Just Cause 2, a Win32 ASI loader and [Asset Composition](https://github.com/Neonalig/JC2-Asset-Composition). Install and deploy the ZIP through Vortex. Open **Mods > Cut Content Combat** in the main or pause menu. Changes apply when you resume.

- [Installation and testing](INSTALL.md)
- [Find Just Cause 2 mods on Nexus Mods](https://www.nexusmods.com/games/justcause2/mods)
- [Download Vortex](https://www.nexusmods.com/site/mods/1)
- [MIT license](LICENSE)

## Build

Keep [Asset Composition](https://github.com/Neonalig/JC2-Asset-Composition) and [Vortex Extension](https://github.com/Neonalig/JC2-Vortex-Extension) beside this repository. Run from the parent folder with PowerShell 7.4+, Node.js, CMake and Visual Studio's Win32 C++ tools.

```powershell
& './Vortex Extension/build-fomods.ps1' -Project 'Cut Content Combat'
```

The ZIP goes in `releases/`.

Just Cause 2 © 2010 Square Enix Ltd. Developed by Avalanche Studios. All game assets, trademarks and other third-party materials belong to their respective owners. This unofficial project is not affiliated with or endorsed by Square Enix or Avalanche Studios.
