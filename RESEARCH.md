# Dual wield Fine Aim

The on-foot controller update at `0x5DD210` calls the fire input at `0x75EAD0` (controller, actor, input, Fire Right, 1). The right gun comes from `0x76B440` and fires through `0x6A62E0`. The left gun block at `0x75EF04` requires dual wield (`0x691170`, inventory mode 4), and fires through `0x7ADF60`. It skips when controller byte `+0x14` is set. `0x58E060` sets that byte for aim modes 2 and 3, so stock Fine Aim ignores Fire Left with two pistols.

In dual wield the left gun is inventory slot `+0x3C` (`0x51D0B0`) and the right gun is slot `+0x44` (`0x7B6F20`). Left Hand Fire clears the controller byte around the stock call while dual wielding. It skips a right gun of class 2 (definition `+0x1B8`), whose Fire Right enters Fine Aim at `0x75EE28`.

# Beta weapons in the Steam archives

The retail `global\areasets\general.blz` bundle is in `pc0` under key `FC60DCC1`. Its firearm meshes, textures and clips can be checked against their definitions in `settings\weapons.bin`. The search also covered SARC member names in the five Steam archives and installed DLC.

| Beta reference | Retail candidate | Result |
| --- | --- | --- |
| Silver Scorpion SMG | WEA05, definition `34E300F4` | The bundle contains one WEA05 body and one diffuse, material and normal texture set. No alternate silver texture or mesh was identified. Enhanced changes the definition's numeric tuning and uses the same model. |
| Short scoped assault rifle | WEA11 Assault, definition `EAB32476` | WEA11 has a body and magazine without a separate scope mesh. The scoped Bull's Eye is the retail WEA56 DLC. Enhanced already changes its ammo and scope settings in `pc_00` entry `D03029A5`, with the original WEA56 bundle members. |
| AK-style rifle | The weapon depicted in the propaganda trailer loading artwork | No matching weapon definition or separately named mesh was identified. The loading picture does not establish an in-game pickup. |
| Green explosive | WEA33 frag and WEA35 triggered charge | The other definitions are the beacon flare and the cluster bomb projectile, which shares the frag mesh. The retail pickup and weapon definitions reviewed do not identify the screenshot's device or its detonation behavior. |

The surviving assets support the Signature Gun, mounted gun, military kick and aircraft previews in the main package. The four visual references above need a matching model, material or gameplay definition before they can be restored.

- [Cut game content from Just Cause 2](https://justcause.fandom.com/wiki/Cut_game_content_from_Just_Cause_2)
- [Retail weapon catalog](https://justcause.fandom.com/wiki/Just_Cause_2_Weapons)
- [Enhanced Edition features](https://www.moddb.com/mods/just-cause-2-enhanced-edition)
