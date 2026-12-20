# Cut Content Combat

Install Asset Composition 0.11.0 or later. Open **Mods** in the main or pause menu, choose this mod and change settings. Changes apply when you resume. For manual installation, extract the game files beside JustCause2.exe, skipping the fomod folder. Settings are saved per profile.

Install through Vortex and deploy on Steam Just Cause 2 with JC2 Asset Composition 0.11.0 or later and an ASI loader. The weapon options require the Signature Gun DLC.

The installer preselects Offhand Grenade Launch, Detach Machine Gun, Running Kicks and Fighter Pursuit.

Choose **Fine Aim Throws** to use the faster throw only in Fine Aim. Choose **Muzzle Launch Preview** to launch the grenade from the pistol while in Fine Aim. **All Signature Throws** uses the faster throw whenever the pistol is drawn by itself. **Stock Throws** disables the feature.

Choose **Offhand Grenade Launch** or set `OffhandLaunch=1` to use Fire Left for the muzzle launch. Bind Fire Left separately from Fire Right and Throw Explosives. The feature works in Fine Aim with the Signature Gun drawn by itself and fragmentation grenades selected. Fire Right still shoots the pistol, while Throw Explosives uses the stock throw.

Set `OffhandLaunch=2` (**Dual Wield**) to also launch from the Signature Gun in either hand while dual wielding in Fine Aim. Set `OffhandLaunch=3` (**Left Hand Fire**) to also let Fire Left shoot the left gun in Fine Aim with any other pistol pair. Stock Fine Aim fires only the right gun.

Use the game's Throw Explosives binding with fragmentation grenades selected. The grenade keeps the stock fuse and ammunition. The throw options use Rico's stock throw animation. Triggered explosives use their stock controls. Dual wield keeps stock controls unless Offhand Launch is set to Dual Wield or Left Hand Fire.

For manual installation, place `JC2CutContentCombat.asi` and `JC2CutContentCombat.ini` next to `JustCause2.exe`. Set `OffhandLaunch=0` before switching to a different throw mode. Use `MuzzleLaunch=1` to enable the muzzle preview, `SignatureGrenadeThrow=0` to disable the feature, or `RequireFineAim=0` to also use the equipped mode from the hip. Changes apply when you resume.

Choose **Military Kick Preview** or set `MilitaryKick=1` to let hostile military NPCs try the original close combat kick. The attack needs a clear path and an active kick animation to deal damage.

Choose **Armed Fighter Passes** or set `AerialCombat=1` to try military fighter pursuit in free roam. A pass requires an existing armed, hostile fighter and Rico in a different airborne plane or helicopter, with room above the terrain.

Choose **Detach Machine Gun** or set `MountedDetach=1` to take a vehicle turret machine gun on dismount. Hold Left Ctrl until Rico finishes a normal turret exit in free roam. Rico needs an empty carry slot.

## Preview checks

1. Equip Rico's Signature Gun by itself and select fragmentation grenades.
2. Choose an open target and use Throw Explosives from the hip. Enter Fine Aim and throw at the same target. Check for a faster, flatter throw and one grenade consumed each time.
3. Repeat with the Signature Gun in the other one-handed slot. Verify that dual wield still fires both guns and that a different pistol, a rifle and triggered explosives behave normally.
4. Pause during a throw and resume. Check that the next hip throw remains stock.
5. With `Logging=1`, check `JC2CutContentCombat.log` for installation and launch lines. A call site another mod hooked first logs "Call site 0x... already calls ... Chained to it."

## Live settings checks

1. From the pause menu, turn off Signature Grenade Throw and resume. Check the log for "Applied saved settings" and that the next throw is stock.
2. Turn on Signature Grenade Throw and Offhand Launch and resume. Check that Fire Left launches a grenade from the muzzle without a restart.
3. Set Mounted Machine Gun to Fixed Machine Guns and resume. Hold Left Ctrl on a turret exit and check Rico leaves the gun behind. Set it back to Detach Machine Gun and check the gun comes with him.
4. Turn off every option and resume, then turn Military Kick back on and resume. Check the log shows "Installed Military Kick Preview."

## Muzzle launch checks

1. Use Muzzle Launch Preview in the installer. Select the Signature Gun and fragmentation grenades, and tap Throw Explosives while in Fine Aim.
2. Check that one grenade leaves the muzzle on press and one grenade is consumed. Hold the button and check for a single grenade. Release and press again.
3. Repeat immediately after drawing the weapon and near a wall. A frame the plugin cannot validate uses the faster hand throw. The log can identify a frame fallback and a muzzle release.
4. Repeat from the hip, with two drawn pistols, with another weapon and with triggered explosives. Check their regular controls.

## Offhand launch checks

1. Enable Offhand Grenade Launch. In Fine Aim with fragmentation grenades selected, press Fire Left with the Signature Gun drawn by itself. Check for one grenade from the muzzle. Hold Fire Left and check that the gun launches only once.
2. Repeat with the Signature Gun in the other one-handed inventory slot. Fire Right should still shoot a bullet. Throw Explosives should still throw a grenade by hand.
3. Test Fire Left from the hip, with another pistol drawn, with another weapon and with triggered explosives selected. Check the stock controls in each case.
4. Test Fire Left and Fire Right in dual wield. Both should fire their regular weapons. Check `JC2CutContentCombat.log` for the offhand launch result while using the Signature Gun by itself.

## Dual wield checks

1. Set Offhand Launch to Dual Wield and `Logging=1`. Dual wield the Signature Gun with another pistol and select fragmentation grenades.
2. Enter Fine Aim and press Fire Left. Check for one grenade from the Signature Gun muzzle and "dual-wielded Signature Gun" in the log. Fire Right should still shoot the right gun.
3. Swap the Signature Gun to the other hand and repeat. Outside Fine Aim, check Fire Left and Fire Right shoot both guns as before.
4. Set Offhand Launch to Left Hand Fire and resume. Dual wield two other pistols, enter Fine Aim and press Fire Left. Check the left gun fires, where its shots land and that the log shows "Opened Fire Left for the left gun".
5. Repeat step 4 with an automatic pistol held down, then with the Signature Gun in one hand. The Signature Gun pair should launch a grenade instead.

## Military kick checks

1. Enable Military Kick Preview and `Logging=1`. Start a fight with a military soldier outside a mission and stand within arm's reach, directly in front of the soldier.
2. Watch for a kick and a small health loss. Back away during the kick to test that leaving range avoids damage.
3. Compare facing away, standing behind cover and approaching civilians. Check for stock behavior in those cases.
4. The log records whether the actor accepted the request, whether the animation state started, and whether a kick hit. Include those lines when reporting the preview result.

## Armed fighter checks

1. Enable Armed Fighter Passes and `Logging=1`. In free roam, build military heat near a military airfield and take off in a plane or helicopter.
2. Find an occupied hostile fighter already airborne. Fly above open terrain and bring the fighter within roughly 400 metres.
3. Look for the fighter to turn toward Rico and fire on a clear pass. Try flying low or ending the pursuit to check that the fighter returns to its regular flight behavior.
4. Check `JC2CutContentCombat.log` for installation and the primary weapon dispatch. Include the location, aircraft and log when reporting the result.

## Mounted machine gun checks

1. Enable Detach Machine Gun and `Logging=1`. Find a parked Maddox FVA 45 with a turret in free roam and take the gunner position.
2. Exit the turret normally while holding Left Ctrl. Keep the key held through the entire exit. Check whether Rico can fire the carried gun and the vehicle turret loses the weapon.
3. Try dropping the weapon and switching back to the other equipped weapons. With another vehicle, leave the turret without holding Left Ctrl and confirm the turret still fires.
4. Check `JC2CutContentCombat.log` for the transfer result. Include any hand alignment, firing or re-entry issues with the vehicle name when reporting the preview.

## Running Kicks and Fighter Pursuit

Running Kicks (RunningKick=1) includes standing kicks. Let a hostile soldier run straight at Rico. Check for the running kick and dodge sideways before contact. The retail action selects the animation. Both kicks require close range at impact.

Fighter Pursuit (FighterPursuit=1) includes attack passes. Fly across an airborne hostile fighter's path in free roam. Check for pursuit up to 850 m, lead on crossing targets, close-range breakaway and no firing beyond 185 m. This option uses existing fighters.
