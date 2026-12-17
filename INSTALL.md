# Cut Content Combat

Install through Vortex and deploy on Steam Just Cause 2 with JC2 Asset Composition 0.7.18 or later, the Signature Gun DLC and an ASI loader.

Choose **Fine Aim Throws** to use the faster throw only in Fine Aim, or **All Signature Throws** for every grenade throw with the pistol drawn by itself. **Stock Throws** disables the feature.

Use the game's Throw Explosives binding with fragmentation grenades selected. The grenade uses Rico's stock throw animation and fuse. Triggered explosives and dual wield use their stock controls.

For manual installation, place `JC2CutContentCombat.asi` and `JC2CutContentCombat.ini` next to `JustCause2.exe`. Use `SignatureGrenadeThrow=0` to disable the option, or `RequireFineAim=0` to enable it from the hip. Restart the game after changing settings.

## Preview checks

1. Equip Rico's Signature Gun by itself and select fragmentation grenades.
2. Choose an open target and use Throw Explosives from the hip. Enter Fine Aim and throw at the same target. Check for a faster, flatter throw and one grenade consumed each time.
3. Repeat with the Signature Gun in the other one-handed slot. Verify that dual wield still fires both guns and that a different pistol, a rifle and triggered explosives behave normally.
4. Pause during a throw and resume. Check that the next hip throw remains stock.
5. With `Logging=1`, check `JC2CutContentCombat.log` for installation and launch lines.
