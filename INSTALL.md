# Cut Content Combat

Close Steam Just Cause 2. Install a Win32 ASI loader and [Asset Composition](https://github.com/Neonalig/JC2-Asset-Composition). Install the ZIP through Vortex and deploy. For manual installation, extract the ZIP beside `JustCause2.exe`, skipping the `fomod` folder.

Open **Mods > Cut Content Combat** in the main or pause menu. Changes apply when you resume. Settings are saved per profile.

The Signature Gun options require its DLC and fragmentation grenades. Bind Fire Left separately from Fire Right and Throw Explosives. See [weapon controls](README.md#signature-gun). Detaching a mounted gun requires an empty carry slot.

## Grenade throw checks

Disable Offhand Launch and Muzzle Launch. Enable Require Fine Aim.

1. Equip Rico's Signature Gun by itself and select fragmentation grenades.
2. Choose an open target and use Throw Explosives from the hip. Enter Fine Aim and throw at the same target. Check that only Fine Aim gives a faster, flatter throw. Each throw should consume one grenade.
3. Repeat with the Signature Gun in the other one-handed slot. Verify that dual wield still fires both guns and that a different pistol, a rifle and triggered explosives behave normally.
4. Pause during a throw and resume. Check that the next hip throw remains stock.
5. With Diagnostic Logging, check `CutContentCombat.log` for installation and launch lines. A call site another mod hooked first logs "Call site 0x... already calls ... Chained to it."

## Live settings checks

1. From the pause menu, turn off Signature Grenade Throw and resume. Check the log for "Applied saved settings" and that the next throw is stock.
2. Turn on Signature Grenade Throw and Offhand Launch (Drawn Alone) and resume. Check that Fire Left launches a grenade from the muzzle without a restart.
3. Set Mounted Machine Gun to Fixed Machine Guns and resume. Hold Left Ctrl on a turret exit and check Rico leaves the gun behind. Set it back to Detach Machine Gun and check the gun comes with him.
4. Turn off every option and resume, then turn Military Kick back on and resume. Check that soldiers can kick again.

## Muzzle launch checks

1. Disable Offhand Launch and enable Muzzle Launch in the Mods menu. Select the Signature Gun and fragmentation grenades, and tap Throw Explosives while in Fine Aim.
2. Check that one grenade leaves the muzzle on press and one grenade is consumed. Hold the button and check for a single grenade. Release and press again.
3. Repeat immediately after drawing the weapon and near a wall. A frame the plugin cannot validate uses the faster hand throw. The log can identify a frame fallback and a muzzle release.
4. Repeat from the hip, with two drawn pistols, with another weapon and with triggered explosives. Check their regular controls.

## Offhand launch checks

1. Set Offhand Launch to Drawn Alone. In Fine Aim with fragmentation grenades selected, press Fire Left with the Signature Gun drawn by itself. Check for one grenade from the muzzle. Hold Fire Left and check that the gun launches only once.
2. Repeat with the Signature Gun in the other one-handed inventory slot. Fire Right should still shoot a bullet. Throw Explosives should still throw a grenade by hand.
3. Test Fire Left from the hip, with another pistol drawn, with another weapon and with triggered explosives selected. Check the stock controls in each case.
4. Test Fire Left and Fire Right in dual wield. Both should fire their regular weapons. Check `CutContentCombat.log` for the offhand launch result while using the Signature Gun by itself.

## Dual wield checks

1. Set Offhand Launch to Dual Wield and Diagnostic Logging. Dual wield the Signature Gun with another pistol and select fragmentation grenades.
2. Enter Fine Aim and press Fire Left. Check for one grenade from the Signature Gun muzzle and "dual-wielded Signature Gun" in the log. Fire Right should still shoot the right gun.
3. Swap the Signature Gun to the other hand and repeat. Outside Fine Aim, check Fire Left and Fire Right shoot both guns as before.
4. Set Offhand Launch to Left Hand Fire and resume. Dual wield two other pistols, enter Fine Aim and press Fire Left. Check the left gun fires, where its shots land and that the log shows "Opened Fire Left for the left gun".
5. Repeat step 4 with an automatic pistol held down, then with the Signature Gun in one hand. The Signature Gun pair should launch a grenade instead.

## Military kick checks

1. Enable Military Kick and Diagnostic Logging. Start a fight with a military soldier outside a mission and stand within arm's reach, directly in front of the soldier.
2. Watch for a kick and a small health loss. Back away during the kick to test that leaving range avoids damage.
3. Compare facing away, standing behind cover and approaching civilians. Check for stock behavior in those cases.
4. The log records whether the actor accepted the request, whether the animation state started, and whether a kick hit. Include those lines when reporting a problem.

## Armed fighter checks

1. Enable Armed Fighter Passes and Diagnostic Logging. In free roam, build military heat near a military airfield and take off in a plane or helicopter.
2. Find an occupied hostile fighter already airborne. Fly above open terrain and bring the fighter within roughly 400 metres.
3. Look for the fighter to turn toward Rico and fire on a clear pass. Try flying low or ending the pursuit to check that the fighter returns to its regular flight behavior.
4. Check `CutContentCombat.log` for installation and the primary weapon dispatch. Include the location, aircraft and log when reporting the result.

## Mounted machine gun checks

1. Enable Detach Machine Gun and Diagnostic Logging. Find a parked Maddox FVA 45 with a turret in free roam and take the gunner position.
2. Exit the turret normally while holding Left Ctrl. Keep the key held through the entire exit. Check whether Rico can fire the carried gun and the vehicle turret loses the weapon.
3. Try dropping the weapon and switching back to the other equipped weapons. With another vehicle, leave the turret without holding Left Ctrl and confirm the turret still fires.
4. Check `CutContentCombat.log` for the transfer result. Include any hand alignment, firing or re-entry issues with the vehicle name when reporting a problem.

## Running Kicks and Fighter Pursuit

Running Kicks (RunningKick=1) includes standing kicks. Let a hostile soldier run straight at Rico. Check for the running kick and dodge sideways before contact. The retail action selects the animation. Both kicks require close range at impact.

Fighter Pursuit (FighterPursuit=1) includes attack passes. Fly across an airborne hostile fighter's path in free roam. Check for pursuit up to 850 m, lead on crossing targets, close-range breakaway and no firing beyond 185 m. This option uses existing fighters.
