[C_NamePlates](#c_nameplates) - [C_VoiceChat](#c_voicechat) - [Unit](#unit) - [Inventory](#inventory) - [Spell](#spell) - [Item](#item) - [UI](#ui) - [Misc](#misc) - [Action Camera](#action-camera)

# C_NamePlates
Backported C-Lua interfaces from retail  
All nameplates come with a `unit` field holding their `nameplateN` token string

## C_NamePlate.GetNamePlateForUnit `API`
**Arguments:** `unitId` (string)  
**Returns:** `namePlate` (frame)

Get nameplate by unitId.

```lua
frame = C_NamePlate.GetNamePlateForUnit("target")
```

## C_NamePlate.GetNamePlates `API`
**Arguments:** none  
**Returns:** `namePlateList` (table)

Get all visible nameplates.

```lua
for _, nameplate in pairs(C_NamePlate.GetNamePlates()) do
  -- something
end
```

## C_NamePlate.GetNamePlateByGUID `API`
**Arguments:** `guid` (string)  
**Returns:** `namePlate` (frame)

Get nameplate from UnitGUID, for example from combat log.

```lua
local nameplate = C_NamePlate.GetNamePlateByGUID(destGUID)
```

## C_NamePlate.GetNamePlateTokenByGUID `API`
**Arguments:** `guid` (string)  
**Returns:** `token` (string)

Get nameplate token from UnitGUID, for example from combat log.

```lua
local token = C_NamePlate.GetNamePlateTokenByGUID(destGUID)
local frame = C_NamePlate.GetNamePlateForUnit(token)
```

## GetStackingEnabled `Method`
**Arguments:** none  
**Returns:** `enabled` (boolean)

Returns whether this nameplate currently takes part in stacking. True for every nameplate included by `nameplateStacking`, unless disabled with `SetStackingEnabled`.

```lua
print(string.format("Target nameplate is %s", C_NamePlate.GetNamePlateForUnit('target'):GetStackingEnabled() and "stacking" or "not stacking"))
```

## SetStackingEnabled `Method`
**Arguments:** `enabled` (boolean)  
**Returns:** none

Sets a per-nameplate stacking override. Call it from `NAME_PLATE_UNIT_ADDED`; `NAME_PLATE_CREATED` is too early.

```lua
for _, nameplate in pairs(C_NamePlate.GetNamePlates()) do
  nameplate:SetStackingEnabled(UnitName(nameplate.unit) == "Thatguy")
end
```

## GetOcclusionEnabled `Method`
**Arguments:** none  
**Returns:** `enabled` (boolean)

Returns whether line-of-sight occlusion alpha handling is enabled for this specific nameplate.

```lua
local isOccludedAlphaEnabled = C_NamePlate.GetNamePlateForUnit("target"):GetOcclusionEnabled()
```

## SetOcclusionEnabled `Method`
**Arguments:** `enabled` (boolean)  
**Returns:** none

Sets an override to enable or disable line-of-sight occlusion alpha handling on a per-nameplate basis.

```lua
for _, nameplate in pairs(C_NamePlate.GetNamePlates()) do
  nameplate:SetOcclusionEnabled(false)
end
```

## NAME_PLATE_CREATED `Event`
**Parameters:** `namePlateBase` (frame)

Fires when a nameplate object is initially created.

## NAME_PLATE_UNIT_ADDED `Event`
**Parameters:** `unitId` (string)

Fires when a nameplate becomes active and is attached to a unit.

## NAME_PLATE_UNIT_REMOVED `Event`
**Parameters:** `unitId` (string)

Fires when a nameplate is detached from a unit and is about to be hidden.

## nameplateDistance `CVar`
**Arguments:** `distance` (number)  
**Default:** 41

Sets the display distance of nameplates in yards, up to **200**.

## nameplateTargetDistance `CVar`
**Arguments:** `distance` (number)  
**Default:** -1

Sets the display distance of your target's nameplate in yards, up to **200**, replacing `nameplateDistance` for it even when shorter.
- **-1** = Any distance the game still draws your target at
- **0** = Same as `nameplateDistance`

## nameplateStacking `CVar`
**Arguments:** `mode` (number)  
**Default:** 0

Defines the nameplate stacking behavior. 'Smart' mode allows nameplates to bypass the stacking push if there is sufficient space below, resulting in a tighter layout at the cost of more frequent rearrangements.
- **-3** = Friendly Only (Smart)
- **-2** = Enemy Only (Smart)
- **-1** = Enable All (Smart)
- **0** = Disabled (Overlapping)
- **1** = Enable All (Standard)
- **2** = Enemy Only (Standard)
- **3** = Friendly Only (Standard)

## nameplateMouseMode `CVar`
**Arguments:** `mode` (number)  
**Default:** 0

Defines nameplate mouse interaction and draw order. Click-through nameplates ignore the mouse. Raising draws the moused-over nameplate above all others except the target's; a raised nameplate that is frozen by `nameplateMouseFreeze` is drawn above the target's as well.
- **0** = Default
- **1** = Click-through enemies
- **2** = Click-through enemies; raise friendly plates on mouseover
- **3** = Click-through enemies; raise friendly plates on mouseover (in combat only)
- **4** = Click-through friendlies
- **5** = Click-through friendlies; raise enemy plates on mouseover
- **6** = Click-through friendlies; raise enemy plates on mouseover (in combat only)
- **7** = Raise any plate on mouseover
- **8** = Raise any plate on mouseover (in combat only)

## nameplateBandX `CVar`
**Arguments:** `width` (number)  
**Default:** 0.7

Horizontal stacking threshold, as a fraction of the nameplates' width: nameplates closer than this stack. Lower values allow more sideways overlap.

## nameplateBandY `CVar`
**Arguments:** `height` (number)  
**Default:** 1

Vertical spacing between stacked nameplates, as a fraction of their height.

## nameplateInertia `CVar`
**Arguments:** `mult` (number)  
**Default:** 1

Controls the physical weight of nameplate movement. Higher values increase responsiveness during stacking, while lower values make movement feel heavier and more damped.

## nameplatePlacement `CVar`
**Arguments:** `offset` (number)  
**Default:** 0.6667

Raises or lowers nameplates relative to their unit, in yards (world units), in range **-1**-**10**.

## nameplateOtherAtBase `CVar`
**Arguments:** `enabled` (boolean)  
**Default:** 0

Puts the nameplates of hostile (red) units at their feet, on the side facing the camera, instead of over their heads, as in retail. `nameplatePlacement` doesn't move these plates.

The `ActionCam` presets **default**, **off**, **on**, **basic** and **full** set it to **0**, as in retail.

## nameplateRaiseSpeed `CVar`
**Arguments:** `speed` (number)  
**Default:** 100

The velocity at which nameplates shift **upward** to resolve stacking conflicts.

## nameplateLowerSpeed `CVar`
**Arguments:** `speed` (number)  
**Default:** 100

The velocity at which nameplates shift **downward** to resolve stacking conflicts.

## nameplatePullSpeed `CVar`
**Arguments:** `speed` (number)  
**Default:** 50

The velocity at which nameplates shift **horizontally** to resolve stacking conflicts.

## nameplateHitboxAnchor `CVar`
**Arguments:** `anchor` (number)  
**Default:** 1

Sets where the clickable area sits within the nameplate when `nameplateHitboxHeightE`/`nameplateHitboxHeightF` is below 1; the width is always centered. Match it to where your nameplate addon draws the health bar (e.g. ElvUI anchors it by its top or bottom edge).
- **0** = Top  
- **1** = Center
- **2** = Bottom

## nameplateHitboxHeightF / nameplateHitboxWidthF `CVar`
**Arguments:** `scale` (number)  
**Default:** 1

Multipliers for the clickable hitbox dimensions of **friendly** nameplates.

## nameplateHitboxHeightE / nameplateHitboxWidthE `CVar`
**Arguments:** `scale` (number)  
**Default:** 1

Multipliers for the clickable hitbox dimensions of **enemy** nameplates.

## nameplateHysteresisDecay `CVar`
**Arguments:** `rate` (number)  
**Default:** 1

Controls how quickly stacking pairs dissolve once nameplates are no longer overlapping. Higher values cause faster separation; lower values keep pairs committed longer.

## nameplateRaiseDistance `CVar`
**Arguments:** `distance` (number)  
**Default:** 8

Sets the maximum vertical distance (as a ratio of plate height) a nameplate can be pushed from its origin.

## nameplatePullDistance `CVar`
**Arguments:** `distance` (number)  
**Default:** 0.25

Sets the maximum horizontal distance (as a ratio of plate width) a nameplate can be pulled from its origin.

## nameplateClampMode `CVar`
**Arguments:** `mode` (number)  
**Default:** 0

Restricts nameplates from moving beyond the screen boundaries.
- **0** = Disabled  
- **1** = Clamp All (Top Only)
- **2** = Clamp Bosses Only (Top Only)
- **3** = Clamp All (All Sides)
- **4** = Clamp Bosses Only (All Sides)

## nameplateClampModeVOffset `CVar`
**Arguments:** `offset` (number)  
**Default:** 0.01

Sets the margin from the top screen edge, and from the bottom edge in the all-sides modes (3 or 4), in range **0**-**0.05** (0.0 is the strict edge). Requires `nameplateClampMode` to be non-zero.

## nameplateClampModeHOffset `CVar`
**Arguments:** `offset` (number)  
**Default:** 0.01

Sets the margin from the left and right screen edges, in range **0**-**0.1** (0.0 is the strict edge). Requires `nameplateClampMode` to be set to a mode that includes all edges (3 or 4).

## nameplateClampModeFilter `CVar`
**Arguments:** `filter` (number)  
**Default:** 0

Restricts which nameplates `nameplateClampMode` applies to. Restrictions stack: a plate is clamped only when all of them hold. Plates that fail the filter behave as if clamping were disabled. Requires `nameplateClampMode` to be non-zero.
- **0** = No Restriction
- **1** = Target Only
- **2** = In Combat Only (player in combat)
- **3** = Target Only, In Combat Only

## nameplateClampModeAffiliation `CVar`
**Arguments:** `affiliation` (number)  
**Default:** 0

Restricts `nameplateClampMode` to enemy or friendly nameplates. A unit counts as friendly when its reaction to you is friendly, or neutral and you can't attack it; everything else counts as an enemy. Combines with the mode's boss restriction and with `nameplateClampModeFilter`: a plate is clamped only when all of them hold. Requires `nameplateClampMode` to be non-zero.
- **0** = All
- **1** = Enemies Only
- **2** = Friends Only

## nameplateClampViews `CVar`
**Arguments:** `mode` (number)  
**Default:** 0

Keeps a clamped plate alive after its unit's model leaves the screen past the chosen edges, as long as the unit is in front of the camera. The world cull drops a unit once its model is off screen, and the plate goes with it, so clamping alone only holds until then. This cvar runs extra world culls for the directions outside the screen, and a plate stays while its unit would be visible from one of them. Past any other edge and behind the camera nothing changes. Requires `nameplateClampMode` to be non-zero and `worldCullMode` to be on.
- **0** = Disabled
- **1** = Top Only
- **2** = Top and Sides

Mode 1 uses one extra direction, mode 2 three. A direction only costs anything while it holds a clamped, off-screen unit in range.

## nameplateMouseFreeze `CVar`
**Arguments:** `mode` (number)  
**Default:** 0

Pins the nameplate under the cursor at its current screen position. With `nameplateStacking` enabled, every other nameplate, bosses included, yields and stacks around it for as long as it stays frozen. Clicking keeps it frozen; dragging the camera or hovering another nameplate releases it immediately. `nameplateMouseFreezeAffiliation` limits it to enemy or friendly nameplates.
- **0** = Disabled
- **1** = Always
- **2** = In Combat Only (player in combat)
- **3** = Always, Except Target
- **4** = In Combat Only, Except Target

The Except Target modes never freeze your target's nameplate; clicking a frozen nameplate to target it releases it.

## nameplateMouseFreezeAffiliation `CVar`
**Arguments:** `affiliation` (number)  
**Default:** 0

Restricts `nameplateMouseFreeze` to enemy or friendly nameplates. A unit counts as friendly when its reaction to you is friendly, or neutral and you can't attack it; everything else counts as an enemy. Hovering a nameplate it skips still releases a frozen one, as hovering any other nameplate does. Requires `nameplateMouseFreeze` to be non-zero.
- **0** = All
- **1** = Enemies Only
- **2** = Friends Only

## nameplateMouseFreezeGrace `CVar`
**Arguments:** `seconds` (number)  
**Default:** 0.15

How long a frozen nameplate stays pinned after the cursor leaves it, in range **0**-**1**. Returning within this time keeps it frozen.

## nameplateMouseFreezeTime `CVar`
**Arguments:** `seconds` (number)  
**Default:** 0.30

Duration of the eased slide from the frozen position back to the stacked position, in range **0**-**2**, independent of the stacking speeds. **0** snaps back instantly. Below 50 FPS the slide takes proportionally longer.

## nameplateOcclusionMode `CVar`
**Arguments:** `mode` (number)  
**Default:** 0

Controls when `nameplateOcclusionAlpha` applies. Has no effect while `nameplateOcclusionAlpha` is 1 or -1.
- **0** = Always
- **1** = Only out of combat (also skips the line-of-sight checks in combat)

## nameplateOcclusionAlpha `CVar`
**Arguments:** `alpha` (number)  
**Default:** 1.00

Sets the opacity of nameplates whose unit is out of line of sight (blocked by objects or terrain), in range **-1.0**-**1.0**. Your target's nameplate is never affected. **1** or **-1** turns occlusion off.
- **Positive values:** multiply the nameplate's normal opacity.
- **Negative values:** cap the opacity at the absolute value (e.g. -0.3 = at most 30%).

## nameplateNonTargetAlpha `CVar`
**Arguments:** `alpha` (number)  
**Default:** 0.50

Sets the opacity of all nameplates except the target's. Applies only while you have a target.

## nameplateAlphaSpeed `CVar`
**Arguments:** `speed` (number)  
**Default:** 0.25

How quickly nameplates fade to a new opacity (from `nameplateOcclusionAlpha` or `nameplateNonTargetAlpha`), in range **0.01**-**1**, where **1** is instant.

## nameplateCastBars `CVar`
**Arguments:** `enabled` (boolean)  
**Default:** 1

Shows the game's own cast bar on every nameplate, not just your target's, with the default nameplates too, so nameplate addons can reuse it instead of building one from cast events. `showVKeyCastbar` 0 still hides it on every nameplate.

---

# C_VoiceChat
Windows SAPI-backed Text-to-Speech backport from retail

## C_VoiceChat.GetTtsVoices `API`
**Arguments:** none  
**Returns:** `voiceList` (table) → `{ { voiceID = number, name = string }, ... }`

Returns all locally available TTS voices.

```lua
for _, v in ipairs(C_VoiceChat.GetTtsVoices()) do
  print(v.voiceID, v.name)
end
```

## C_VoiceChat.GetRemoteTtsVoices `API`
**Arguments:** none  
**Returns:** `voiceList` (table)

Same as `GetTtsVoices()`.

## C_VoiceChat.SpeakText `API`
**Arguments:**
- `voiceID` (number)
- `text` (string)
- `destination` (number, optional, default=1)
- `rate` (number, optional)
- `volume` (number, optional)

**Returns:** none

Speaks text asynchronously. Utterances are queued and played in order (FIFO); their `utteranceID` is reported through the playback events.
- `destination = 1` → local playback
- `destination = 4` → accepted, played the same way; any other value is treated as 1

```lua
C_VoiceChat.SpeakText(1, "Hello World", 1, 0, 100)
```

## C_VoiceChat.StopSpeakingText `API`
**Arguments:** none  
**Returns:** none

Stops all queued or currently playing utterances.

## C_TTSSettings.GetSpeechRate `API`
**Arguments:** none  
**Returns:** `rate` (number) [-10..10]

## C_TTSSettings.GetSpeechVolume `API`
**Arguments:** none  
**Returns:** `volume` (number) [0..100]

## C_TTSSettings.GetSpeechVoiceID `API`
**Arguments:** none  
**Returns:** `voiceID` (number)

## C_TTSSettings.GetVoiceOptionName `API`
**Arguments:** none  
**Returns:** `voiceName` (string)

## C_TTSSettings.SetDefaultSettings `API`
**Arguments:** none  
**Returns:** none

Resets to defaults: voice=1 (if available), rate=0, volume=100.

## C_TTSSettings.SetSpeechRate `API`
**Arguments:** `rate` (number) [-10..10]  
**Returns:** none

## C_TTSSettings.SetSpeechVolume `API`
**Arguments:** `volume` (number) [0..100]  
**Returns:** none

## C_TTSSettings.SetVoiceOption `API`
**Arguments:** `voiceID` (number)  
**Returns:** none

## C_TTSSettings.SetVoiceOptionByName `API`
**Arguments:** `voiceName` (string)  
**Returns:** none

## C_TTSSettings.RefreshVoices `API`
**Arguments:** none  
**Returns:** none

Refreshes the voice list.  
Fires `VOICE_CHAT_TTS_VOICES_UPDATE` if the list has changed.

## VOICE_CHAT_TTS_PLAYBACK_STARTED `Event`
**Parameters:** `numConsumers` (number), `utteranceID` (number), `durationMS` (number), `destination` (number)

Fired when SAPI starts playback.  
`durationMS` is always **0**.

## VOICE_CHAT_TTS_PLAYBACK_FINISHED `Event`
**Parameters:** `numConsumers` (number), `utteranceID` (number), `destination` (number)

Fired when SAPI finishes playback.

## VOICE_CHAT_TTS_PLAYBACK_FAILED `Event`
**Parameters:** `status` (string), `utteranceID` (number), `destination` (number)

Fired if `SpeakText()` or setup fails (e.g., no voice/device available).

## VOICE_CHAT_TTS_SPEAK_TEXT_UPDATE `Event`
**Parameters:** `status` (string), `utteranceID` (number)

Unused placeholder.

## VOICE_CHAT_TTS_VOICES_UPDATE `Event`
**Parameters:** none

Fired when the enumerated voice list changes.

## ttsVoice `CVar`
**Arguments:** `voiceID` (number)  
**Default:** 1

Sets the active voice.

## ttsSpeed `CVar`
**Arguments:** `rate` (number) [-10..10]  
**Default:** 0

Controls the speech rate.

## ttsVolume `CVar`
**Arguments:** `volume` (number) [0..100]  
**Default:** 100

Controls the speech volume.

---

# Unit

## UnitIsControlled `API`
**Arguments:** `unitId` (string)  
**Returns:** `isControlled` (boolean)

Returns true if the unit is under hard crowd control.

## UnitIsDisarmed `API`
**Arguments:** `unitId` (string)  
**Returns:** `isDisarmed` (boolean)

Returns true if the unit is disarmed.

## UnitIsSilenced `API`
**Arguments:** `unitId` (string)  
**Returns:** `isSilenced` (boolean)

Returns true if the unit is silenced.

## UnitOccupations `API`
**Arguments:** `unitID` (string)  
**Returns:** `npcFlags` (number)

Returns the NPC occupation flags bitmask for the specified unit. Returns nothing if `unitID` is invalid or cannot be resolved.

`npcFlags` is a combination of these flags:
- `0x00000001` — Gossip
- `0x00000002` — Questgiver
- `0x00000004` — Unknown flag
- `0x00000008` — Unknown flag
- `0x00000010` — Trainer
- `0x00000020` — Class trainer
- `0x00000040` — Profession trainer
- `0x00000080` — Vendor
- `0x00000100` — Ammo vendor
- `0x00000200` — Food vendor
- `0x00000400` — Poison vendor
- `0x00000800` — Reagent vendor
- `0x00001000` — Repairer
- `0x00002000` — Flight master
- `0x00004000` — Spirit healer
- `0x00008000` — Spirit guide
- `0x00010000` — Innkeeper
- `0x00020000` — Banker
- `0x00040000` — Petitioner
- `0x00080000` — Tabard designer
- `0x00100000` — Battlemaster
- `0x00200000` — Auctioneer
- `0x00400000` — Stable master
- `0x00800000` — Guild banker
- `0x01000000` — Spell click
- `0x02000000` — Player vehicle
- `0x04000000` — Mailbox

## UnitOwner `API`
**Arguments:** `unitID` (string)  
**Returns:** `ownerName` (string), `ownerGuid` (string)

Returns owner name and GUID if passed a valid unitID, otherwise returns nothing.

## UnitTokenFromGUID `API`
**Arguments:** `GUID` (string)  
**Returns:** `UnitToken` (string)

Returns unit token if passed a valid GUID, otherwise returns nothing.

---

# Inventory

## GetInventoryItemTransmog `API`
**Arguments:** `unitId` (string), `slot` (number)  
**Returns:** `itemId` (number), `enchantId` (number)

Returns information about item transmogrification.

---

# Spell

## GetSpellBaseCooldown `API`
**Arguments:** `spellId` (number or string)  
**Returns:** `cdMs` (number), `gcdMs` (number)

Returns cooldown and global cooldown in milliseconds if passed a valid spellId, otherwise returns nothing.

---

# Item

## GetItemInfoInstant `API`
**Arguments:** `itemId/itemName/itemHyperlink` (string or number)  
**Returns:** `itemID` (number), `itemType` (string), `itemSubType` (string), `itemEquipLoc` (string), `icon` (string), `classID` (number), `subclassID` (number)

Returns ID, type, subtype, equipment slot, icon, class ID, and subclass ID. Raises an error if the item is not in the client's item cache.

---

# UI

## uiHalfPixelFix `CVar`
**Arguments:** `enabled` (boolean)  
**Default:** 1

Fixes the engine's half-pixel offset, which shifts the whole UI off the pixel grid and slightly blurs textures drawn at their native size.

## uiTextureSampling `CVar`
**Arguments:** `mode` (number)  
**Default:** 1

Improves sampling of UI textures drawn smaller than their native size, so thin borders and fine details no longer flicker or get swallowed. With multisampling at 1x (`gxMultisample` 1), `uiPixelSnap` should be enabled as well.
- **0** = Default client behavior
- **1** = Box (sharper)
- **2** = Tent (smoother)

## uiPixelSnap `CVar`
**Arguments:** `enabled` (boolean)  
**Default:** 1

Snaps UI elements to whole pixels, keeping edges crisp at any UI scale.

## uiCooldownSwipeFix `CVar`
**Arguments:** `enabled` (boolean)  
**Default:** 1

Cooldown swipes on frames attached to a nameplate, such as aura icons from a nameplate addon, no longer disappear while the nameplate moves.

## uiCastInterruptibleFix `CVar`
**Arguments:** `enabled` (boolean)  
**Default:** 1

Keeps the uninterruptible state of casts up to date for every unit. The game only works it out for your target, focus and arena enemies and never clears it, so on other units (`partyN`, `raidN`, `bossN`, `mouseover`, `nameplateN`) the shield on cast bars and `notInterruptible` from `UnitCastingInfo` / `UnitChannelInfo` could keep the state of an earlier cast. With the fix, `UNIT_SPELLCAST_INTERRUPTIBLE` / `UNIT_SPELLCAST_NOT_INTERRUPTIBLE` also fire for those units when an aura changes it mid-cast. The state stays the one from your character's side: it is never set while you know no interrupt or silence, and your own casts (`player`) keep the default behavior.

---

# Misc

## cameraFov `CVar`
**Arguments:** `value` (number)  
**Default:** 100

Changes the camera field of view (fisheye effect), in range **90**-**150**.

## cameraIndirectVisibility `CVar`
**Arguments:** `enabled` (number)  
**Default:** 0

Toggles camera behavior when doodads such as trees or props block the view.
- **0** = Default client behavior (the camera zooms in)
- **1** = The camera passes through them and fades them out to `cameraIndirectAlpha`. Buildings and terrain still block the camera.

## cameraIndirectAlpha `CVar`
**Arguments:** `alpha` (number)  
**Default:** 0.6

Opacity that obstructing objects fade to when `cameraIndirectVisibility` is enabled (1 = fully opaque), in range **0.6**-**1**.

## showPlayer `CVar`
**Arguments:** `show` (boolean)  
**Default:** 1

Toggles rendering of your own character model.

## GetCameraZoom `API`
**Arguments:** none  
**Returns:** `distance` (number)

Returns the camera zoom distance in yards, as in retail. This is the zoom target, the distance a zoom is heading to, not the camera's current distance while it is still easing there. Returns nothing while there is no camera.

## GetCameraFOVDefaults `API`
**Arguments:** none  
**Returns:** `default` (number), `min` (number), `max` (number)

Returns `cameraFov`'s default, minimum and maximum: **100**, **90** and **150**. Retail has the same function; these are in `cameraFov`'s units, not retail's.

## CenterCamera `API`
**Arguments:** none  
**Returns:** none

Swings the camera back behind your character (or the vehicle you ride) and tilts it to look 15 degrees down, as in retail. Both ease in at four times the usual camera turn speed; the zoom distance stays where it is.

## PLAYER_STARTED_MOVING / PLAYER_STOPPED_MOVING `Event`
**Parameters:** none

Fire as your movement input starts and stops, as in retail: a move, strafe or autorun key, both mouse buttons, the right mouse button with a turn key, or click-to-move and follow. A turn key alone doesn't count. They follow your input, not your character: a key held while rooted or stunned keeps it going, and a knockback doesn't start it. Autorun that the game turns off fires the stop too, and so does the game window losing focus with a key held.

## PLAYER_STARTED_LOOKING / PLAYER_STOPPED_LOOKING `Event`
**Parameters:** none

Fire as the left mouse button (camera or select) goes down and up, as in retail. A click that selects a target fires them too.

## PLAYER_STARTED_TURNING / PLAYER_STOPPED_TURNING `Event`
**Parameters:** none

Fire as the right mouse button (turn or action), or mouselook, starts and stops, as in retail. Holding both buttons fires both `PLAYER_STARTED_LOOKING` and `PLAYER_STARTED_TURNING`.

## interactionMode `CVar`
**Arguments:** `mode` (number)  
**Default:** 1

Selects which target the interaction keybind and `/interact` pick.  
- **1** = Interaction is limited to entities in front of the player within the angle defined by `interactionAngle` and within 20 yards  
- **0** = Interaction occurs with the nearest entity within 20 yards, regardless of direction

In both modes, interaction cycles through nearby lootable targets when triggered repeatedly. NPCs and gathering nodes are not cycled among themselves, but the closest NPC or gathering node is included in the cycle alongside lootable targets.

## interactionAngle `CVar`
**Arguments:** `angle` (number)  
**Default:** 60

The size of the cone-shaped area in front of the player (in degrees, **15**-**160**) within which a mob or entity must be located to be eligible for interaction.  
Only used if `interactionMode` is set to 1 (default).

## interactionHighlight `CVar`
**Arguments:** `highlight` (boolean)  
**Default:** 1

Toggles the highlight on the object or unit the interaction keybind would currently interact with. With it off, the keybind picks its target at the press instead of tracking one all the time.

## interactionMask `CVar`
**Arguments:** `flags` (number)  
**Default:** 2097151

Kinds of target the interaction keybind and `/interact` may pick on their own. Add the values of the kinds you want, between **0** and **2097151** (all of them): for example **3** = corpses only.
- **1** = Corpses with loot, even ones that can also be skinned: a click opens their loot first
- **2** = Corpses with no loot left that you can skin, or gather herbs, ore or parts from
- **4** = Quest givers with a quest for you to take or turn in, low-level quests included: NPCs, and objects such as wanted posters. A quest giver whose quests for you are all in progress doesn't count
- **8** = Vendors and repairers
- **16** = Trainers
- **32** = Flight masters
- **64** = Innkeepers, auctioneers, stable masters, battlemasters, spirit healers, and guild charter and tabard NPCs
- **128** = Mailboxes, bankers and guild banks
- **256** = Other NPCs you can talk to: gossip only, or quest givers with nothing for you right now
- **512** = Vehicles and other NPCs you click to board or use, and other players' passenger mounts
- **1024** = Chests
- **2048** = Herbs
- **4096** = Mining veins
- **8192** = Not a kind of its own: with it, herbs, veins and chests you can't open yet (skill too low, no key) still count, and the press shows the error. Without it the keybind skips them
- **16384** = Objects sparkling for one of your quests, whatever their kind
- **32768** = Your fishing bobber
- **65536** = Portals: objects whose spell teleports you
- **131072** = Feasts, soulwells, refreshment tables, summoning portals and meeting stones
- **262144** = Chairs, benches and barber chairs
- **524288** = Battleground flags. Inside a battleground, every object of no kind above counts here, banners included
- **1048576** = Doors, levers, plaques and every other usable object

An NPC with several roles is picked when any of its roles is on: a vendor with a quest for you counts as both **8** and **4**. Gossip alone (**256**) is only a role for an NPC with none of the others. A unit chosen in a macro, such as `/interact [@mouseover]`, or passed to `QueueInteract`, ignores this mask.

## MSDFMode `CVar`
**Arguments:** `mode` (number)  
**Default:** 1

MSDF-based font rendering uses vector distance data instead of rasterized textures, allowing crisp, high-quality text at any scale with minimal blurring or aliasing. Applies to all in-game text, except fonts set with the `MONOCHROME` flag, which keep the default rendering by design. Requires a client restart.

- **0** = Disabled
- **1** = Enabled
- **2** = Enabled, including unsafe fonts: fonts that fail the compatibility check (self-intersecting contours, e.g. 'diediedie') are converted too and may render incorrectly. Mode 1 leaves them on the default rendering.

Each character is generated the first time it appears in a font, which can cause a brief stutter, and is then saved to a disk cache in `Cache_AwesomeWotLK\Fonts\<locale>\` that is kept across game launches, so each character is generated only once. Every font, and every style of it (such as Bold), has its own cache folder, kept separately for each game locale.

Type `/msdfpregen` (available while MSDF is enabled) to fill the cache in advance. It opens a console window that lists the fonts loaded by the game and every font under `Interface\AddOns`; choose fonts, a range (option 1 = the standard range for your locale, option 2 = a custom range) and a CPU limit, and their glyphs are generated and written to the cache. On Chinese and Korean clients (zhCN, zhTW, koKR) this is mandatory: a font is rendered with MSDF only after at least its standard range (option 1) has been pre-generated; until then, it keeps the default rendering.

## MSDFOutlinePass `CVar`
**Arguments:** `enabled` (number)  
**Default:** 0

Draws MSDF font outlines in a separate pass so they don't overlap neighboring characters. Disabling it draws text and outline in one pass, which halves the vertex count but can leave outline artifacts between tightly packed characters.

## objectHighlightMode `CVar`
**Arguments:** `mode` (number)  
**Default:** 0

Forces the loot sparkle on interactive world objects (containers, gathering nodes, quest objects, bounty boards, etc.).

- **0** = Disabled
- **1** = Everything
- **2** = Tracked — containers and other usable objects; gathering nodes only while they are tracked on the minimap; quest-giver objects (bounty boards, wanted posters) only while they show a quest marker. Low-level quests show their marker only while the minimap's *Low Level Quests* tracking is on

## portraitResolution `CVar`
**Arguments:** `resolution` (number)  
**Default:** 64

Sets the texture resolution used to render 3D unit portraits. Accepts values between **64** and **2048** (rounded up to the nearest power of two). Each portrait uses its own texture of this size.

## projectedTextureMode `CVar`
**Arguments:** `mode` (number)  
**Default:** 1

Stops selection circles, AoE targeting circles and M2 ground decals from being cut off on steep terrain. The engine paints these onto the ground only within a fixed height range above and below their center, so on a slope the parts that fall outside it are cut off; this mode grows that range.

- **0** = Default client behavior
- **1** = Enabled

## groundTargetClamp `CVar`
**Arguments:** `enabled` (number)  
**Default:** 1

Hovering past a ground-targeted spell's maximum range keeps the targeting circle at the edge of that range, on the cursor's line, and a click casts there. Hovers far past the range and the sky keep the default out-of-range behavior. Below a spell's minimum range the circle is pushed out to it the same way. Based on the retail client.

## Tab targeting cone CVars

All angles are full horizontal angles centred on character facing. Each accepts 0–360 degrees; 360 permits all directions.

- `tabTargetEnemyAngle`: enemy forward cone, default **60** degrees.
- `tabTargetEnemyCloseAngle`: additional enemy close cone, default **360** degrees.
- `tabTargetEnemyCloseRange`: enemy close-cone range in yards, default **10**, range 0–200.
- `tabTargetFriendlyAngle`: friendly forward cone, default **60** degrees.
- `tabTargetFriendlyCloseAngle`: additional friendly close cone, default **360** degrees.
- `tabTargetFriendlyCloseRange`: friendly close-cone range in yards, default **10**, range 0–200.

The close-cone distance is 3D centre-to-centre; the normal `tabTargetDistance` cap still applies. An enemy or friend qualifies geometrically if it is in its forward cone at any permitted distance, or in its close cone within its close range. The defaults correspond to the original client geometry: a 60-degree forward cone plus an all-direction close region within 10 yards. Default close cones allow targets behind the player. Angles affect the corresponding native nearest enemy, enemy-player, friend and friend-player commands and macros, not party/raid targeting. Normal client eligibility checks still apply. Native cycling keeps a candidate snapshot: cached candidates are rechecked against the cones, but newly eligible units may wait for a snapshot refresh, and its ordering can remain stale as units move. Persisted CVars from older builds keep their saved values until reset.

## tabTargetEnemyPriority `CVar`
**Arguments:** mode (number)  
**Default:** 1

- **0** = nearest first across both eligible enemy cones.
- **1** = forward-cone targets first, then close-only targets; nearest first within each group (the default stock priority).

The mode applies to native enemy and enemy-player cycling and the custom PvP selector. Friendly cycling uses forward-cone-first priority. Changing a cone setting or enemy priority expires the native snapshot. Native reverse cycling follows the native snapshot in reverse; custom PvP reverse cycles the sorted candidate list in reverse.

## TargetPriorityPvp `CVar`
**Arguments:** mode (number)  
**Default:** 0

Set to 3 for experimental enemy-player-only cycling on the nearest-enemy command in battlegrounds and arenas, or during detected open-world PvP. Set to 0 to disable it. Values 1 and 2 do not implement retail behaviour. Both enemy cones, `tabTargetEnemyPriority` and `tabTargetDistance` apply. Outside those PvP contexts, the normal client cycler is used with the configured cones.

Open-world PvP detection is approximate: it requires the player combat flag and a direct hostile combat-log event involving a PvP-flagged enemy player observed within the preceding 15 seconds. It may miss pet/indirect combat, reloads or quiet engagements and may briefly persist during unrelated combat. The custom selection's visibility and line-of-sight semantics are not verified against the native client.

## tabTargetDistance `CVar`
**Arguments:** `distance` (number)  
**Default:** 41

Sets the tab-targeting range in yards, between **41** and **200**.

## chatBubblesDisplayMode `CVar`
**Arguments:** `flags` (number)  
**Default:** 0

Chat types that get a chat bubble on top of the client's own, in the chat type's color. Add the values of the types you want, between **0** and **31**: for example **9** = raid and whispers.
- **1** = Raid, raid leader messages included
- **2** = Raid warnings (they also show in the middle of the screen)
- **4** = Battleground, battleground leader messages included
- **8** = Whispers you receive, over the sender
- **16** = Guild and officer chat

Independent of `chatBubbles` and `chatBubblesParty`, the same way party bubbles don't depend on `chatBubbles`. A bubble only shows while its speaker is within `chatBubblesDistance` of you.

## chatBubblesChannels `CVar`
**Arguments:** `flags` (number)  
**Default:** 0

Chat channels whose messages get a chat bubble. Each value is a bit numbered by the channel's id in the client's `ChatChannels.dbc`. Add the values of the channels you want, between **0** and **113246215**: for example **6** = General and Trade.
- **1** = Custom channels, the ones players create (their id is 0)
- **2** = General
- **4** = Trade
- **4194304** = LocalDefense
- **8388608** = WorldDefense
- **33554432** = GuildRecruitment
- **67108864** = LookingForGroup

Independent of `chatBubbles`. A bubble only shows while its speaker is within `chatBubblesDistance` of you.

## chatBubblesNameplates `CVar`
**Arguments:** `enabled` (boolean)  
**Default:** 0

Shows chat bubbles over units whose nameplate is shown. By default the client gives such units no chat bubble, and removes a unit's bubble as soon as its nameplate appears.

## chatBubblesSelf `CVar`
**Arguments:** `enabled` (boolean)  
**Default:** 1

Shows chat bubbles over your own character. **0** hides all of your own bubbles, whatever the chat type or channel, and leaves everyone else's.

## chatBubblesDistance `CVar`
**Arguments:** `distance` (number)  
**Default:** 25

Distance in yards, between **5** and **200**, within which a chat message gets a bubble. A bubble also fades out while its speaker is farther away than this, and back in when they return. Most servers only send `/say` to players within 25 yards, so a larger value mainly matters for yells, group and guild chat, and whispers. With `chatBubblesLate`, a message from farther away still gets its bubble once the speaker comes within this distance.

## chatBubblesLate `CVar`
**Arguments:** `enabled` (boolean)  
**Default:** 0

Gives a chat bubble to a speaker who was out of reach when they spoke: farther away than `chatBubblesDistance`, or not loaded by your client yet. The bubble appears once they are in view within `chatBubblesDistance`, for whatever is left of the time it would have stayed up, `chatBubblesExtraDuration` included. Only NPCs your client has already loaded get a late bubble for their speech.

The client hides the name over the head of anyone with a chat bubble, even one that isn't showing, such as a bubble that faded out because its speaker walked away. With this on, the name stays while the bubble isn't showing.

## chatBubblesExtraDuration `CVar`
**Arguments:** `seconds` (number)  
**Default:** 0

Seconds added to how long every chat bubble stays up, between **0** and **10**. The client keeps a bubble for 2 seconds plus 0.75 seconds per word (words are split at spaces), or 1 second plus 0.5 seconds per word for your own, and then fades it out. The same time is added however long the message is.

## chatBubblesWidthScale `CVar`
**Arguments:** `scale` (number)  
**Default:** 1

Multiplies the width at which a chat bubble's text wraps to a new line, between **0.5** and **3**. Shorter messages keep their own width. The client's width is a fixed share of the screen, so it is a multiplier rather than a size. Applies to bubbles shown after the change.

## chatBubblesPlacement `CVar`
**Arguments:** `offset` (number)  
**Default:** 0

Raises chat bubbles above their speaker's head by this many yards, between **-1** and **2**; negative values lower them. Used while the speaker's nameplate isn't shown.

## chatBubblesPlacementNameplate `CVar`
**Arguments:** `offset` (number)  
**Default:** 15

For speakers whose nameplate is shown, a chat bubble sits on top of the plate instead of over the head, and follows the plate wherever `nameplatePlacement` and stacking move it. This sets the gap between the plate's top edge and the bubble in UI units, the units addons use for frame sizes and offsets, between **-20** and **150**; negative values let the bubble overlap the plate. Only used while `chatBubblesNameplates` is on, since otherwise those speakers get no bubble.

## worldCullMode `CVar`
**Arguments:** `mode` (number)  
**Default:** 1

Replaces two parts of the engine's world culling, which decides what gets drawn, with exact reimplementations that fix their bugs: the portal walk (the view through the doorways and windows of buildings) and the terrain horizon test (what lies behind hills). Creatures and objects just behind a ridge are no longer hidden or shown by mistake, and the walk no longer reads freed memory when many doorways are on screen. A few smaller engine fixes come with it: WMO groups whose box grew while their doodads loaded are bucketed again on the grown box, invisible carriers (missiles, effects) no longer keep last frame's visibility, and an overflowing distance bucket no longer drops the groups after it. The replacements also run slightly faster than the engine's own culling.

- **0** = Default client behavior
- **1** = Enabled

## mousePollingFix `CVar`
**Arguments:** `enabled` (boolean)  
**Default:** 1

Stops the stutter when moving a mouse with a polling rate above 250 Hz, up to 8000 Hz. Before drawing a frame, the game handled every position the mouse had reported, and each one runs a hit test over the UI's mouse-enabled frames, so a fast-polling mouse kept the frame waiting until it stopped. Now each frame takes one mouse move, at the cursor's latest position. The others wait in the queue, where Windows merges them, so no movement is lost, and clicks and keys are handled as before.

- **0** = Default client behavior
- **1** = Enabled

## luaSwap `CVar`
**Arguments:** `enabled` (number)  
**Default:** 0

Replaces the game's Lua VM, which runs every addon and the default UI, with LuaJIT 1.1.8, a just-in-time compiler. Lua code runs 2.5-3 times faster than on the stock VM. Read once at client start, so changing it requires a client restart.

Addons run unchanged, and taint and secure execution behave as on the stock VM. Only the main thread is compiled, and coroutines stay interpreted. While the in-game profiler (`scriptProfile`) is on, the JIT compiler doesn't start at all: every function runs interpreted, so there is no speedup, `/console scriptProfile 0`, then `/reload` turns in-game profiler off. The VM is based on Lua 5.1.5 instead of the client's 5.1.1, so some error message texts and the iteration order of `pairs` over number keys can differ.

**Risk:** the swap hooks the game's Lua functions. A server whose Warden anti-cheat checks those functions could detect it, so use it at your own risk.

## chatLogSessionKey / combatLogSessionKey `CVar`
**Arguments:** `enabled` (boolean)  
**Default:** 1

Prefixes the chat/combat log file name with the client launch time (e.g. `Logs\2026-10-05-18.30.00 WoWCombatLog.txt`), so every launch is logged to a new file. Disable if a log uploader expects the default file name.

## cursor `macro`

Backported `cursor` macro conditional for quick-casting AoE spells at cursor position.

```
/cast [@cursor] Blizzard
/cast [target=cursor] Flare
```

## playerlocation `macro`

Implemented `playerlocation` macro conditional for quick-casting AoE spells at player location.

```
/cast [@playerlocation] Blizzard
/cast [target=playerlocation] Flare
```

## FlashWindow `API`
**Arguments:** none  
**Returns:** none

Starts flashing the game window icon in the taskbar.

## IsWindowFocused `API`
**Arguments:** none  
**Returns:** `focused` (boolean)

Returns 1 if the game window is focused, otherwise returns nil.

## FocusWindow `API`
**Arguments:** none  
**Returns:** none

Brings the game window to the foreground.

## CopyToClipboard `API`
**Arguments:** `text` (string)  
**Returns:** none

Copies text to the clipboard.

## CaptureFrame `API`
**Arguments:** `frame` (Frame), `size` (number or string, optional)  
**Returns:** none

Renders `frame` and everything parented to it (child frames, textures, text, 3D models, cooldowns, scroll children) off-screen and saves it as a PNG with a transparent background, cropped to the pixels actually drawn, to `Screenshots\FrameCapture_<Name>_<YYYYMMDD>_<HHMMSS>_<ms>.png`. The name keeps only letters, digits and `_`; unnamed frames are saved as `Anonymous`.

`size` sets how large the frame is rendered:
- a number, or a string of digits (`2048`) = target length of the longer side in pixels (approximate: it is measured from the frames' rectangles, while the image is cropped to what is drawn). A bare `2` means 2 pixels, not twice the size; use `2x` for that
- a string ending in `x` (`"2x"`, `"0.5x"`) = multiple of the frame's on-screen size
- omitted = on-screen size (`1x`)

The scale is clamped to at least **0.25x** and to what the GPU and memory allow; the chat message mentions it when it was reduced. The upper limit applies to the whole game window, which is rendered at that scale, so it doesn't depend on the frame's size: about **4x** at 1920×1080 and **2x** at 3840×2160. Only what lies inside the game window is captured; parts of the frame off-screen are cut off. Edges are antialiased with up to 8x MSAA. Text enlarged past 1x stays sharp only with `MSDFMode` enabled; default font rendering is upscaled and looks blurry.

The capture is asynchronous: it is taken on the next rendered frame and its result (file name, image size, scale, MSAA level, or the reason it failed) is printed to chat. Calling it again before then replaces the pending capture, and a pending capture is dropped on logout. `WorldFrame` can't be captured, and a hidden or zero-size frame fails with a message.

The slash command `/fcapture` (or `/framecapture`) `[FrameName] [size]` calls it, with the arguments in any order. Without a name it captures the mouse-enabled frame under the cursor; frames that ignore the mouse, such as `ChatFrame1`, have to be named (`/fstack` shows frame names).

```lua
CaptureFrame(PlayerFrame)          -- on-screen size
CaptureFrame(PlayerFrame, "2x")    -- twice the on-screen size
CaptureFrame(ChatFrame1, 2048)     -- longer side about 2048 pixels, if the scale limit allows it
```
```
/fcapture
/fcapture PlayerFrame 2x
/fcapture ChatFrame1 2048
```

## AwesomeWotlk `Global`
**Type:** number

The mod's version, or `nil` if the mod is not loaded. AwesomeCVar compares it with the version it was made for and suggests updating whichever is older.

```lua
if AwesomeWotlk then print("Awesome WotLK version", AwesomeWotlk) end
```

## QueueInteract `API`
**Arguments:** `unitId` (string, optional)  
**Returns:** none

Interacts with the current interaction target, or with `unitId` if given. This is what the interaction keybind and `/interact` call. A given `unitId` is interacted with on every call, without the keybind's cycling on to the next corpse or chest.

---

# Action Camera

Retail's action camera, ported to 3.3.5a. Its cvars and the `ActionCam` console command keep retail's names, values, defaults and behavior, so retail guides and addons for them apply as they are; the `test_` prefix is retail's too. Quoted descriptions are each cvar's own help text, retail's except for the two marked as this mod's own. The bundled DynamicCam addon (`/dc`) sets these up per situation (combat, mounted, in a city and more), and `ActionCam` turns on the main features in one go. Only `cameraZoomSpring` and `cameraCollisionOffsetRecovery` are this mod's own.

With the defaults, all of it stays off: `CameraKeepCharacterCentered` is 1, which keeps dynamic pitch, the shoulder offset, head movement and enemy target focus off whatever their own cvars say. Set it to 0 to use them; DynamicCam does that for the situations that use them.

## ActionCam `Command`
**Arguments:** `preset` (string)

Console command (`/console ActionCam <preset>`) that sets the action camera cvars to one of retail's presets and prints which one it set. Without an argument, or with one it doesn't know, it prints the list of presets. Case doesn't matter.
- **default**, **off** = Dynamic pitch, shoulder offset, both target focuses and head movement off
- **on** = Dynamic pitch, shoulder offset, interaction target focus and head movement on, enemy target focus off
- **basic** = Dynamic pitch on, everything else off
- **full** = Everything on
- **focusOff**, **focusInteract**, **focusEnemy**, **focusAll** = Change only the two target focuses
- **noHeadMove**, **lowHeadMove**, **headMove**, **heavyHeadMove** = Change only `test_cameraHeadMovementStrength`, to **0**, **0.5**, **1** and **2**

**default**, **off**, **on**, **basic** and **full** also set `nameplateOtherAtBase` to **0**, as in retail. No preset changes `CameraKeepCharacterCentered`: while it is **1**, **on** and **full** only turn on the interaction target focus.

## CameraKeepCharacterCentered `CVar`
**Arguments:** `enabled` (boolean)  
**Default:** 1

"Motion sickness control to keep character's head at center of screen to act as motion reference point. Can override other cvar settings."

While it is on, dynamic pitch, the shoulder offset, head movement and enemy target focus stay off. Interaction target focus still works.

## CameraReduceUnexpectedMovement `CVar`
**Arguments:** `enabled` (boolean)  
**Default:** 0

Motion sickness control to reduce camera movement without player input. Can override other cvar settings.

While it is on, the shoulder offset stays off. With `CameraKeepCharacterCentered` at **0**, it also turns on the height smoothing that `cameraZSmooth` sets up. Retail's other uses of it have nothing to act on in 3.3.5a.

## ShakeStrengthCamera `CVar`
**Arguments:** `strength` (number)  
**Default:** 1

Motion sickness control for how much effects can shake the camera, in range **0**-**1**. Scales the game's camera shakes; **0** turns them off.

## cameraZSmooth `CVar`
**Arguments:** `mode` (number)  
**Default:** 1

Smooths camera vertical movement.

The camera's height lags behind height changes you didn't ask for, such as stairs, slopes or a step off a ledge, and eases after them. **0** turns it off. Only works while `CameraReduceUnexpectedMovement` is **1** and `CameraKeepCharacterCentered` is **0**. No range check, as in retail.

- **0** = Disabled
- **1** = Only while moving
- **2** = Also while standing still

## cameraZoomSpeed `CVar`
**Arguments:** `speed` (number)  
**Default:** 20

Retail's name for the game's `cameraDistanceMoveSpeed`: both names are one cvar. How fast the camera zooms in and out, in range **0.0028**-**50**. The mod raises its default from 3.3.5a's **8.33** to retail's **20**; a value you have set yourself is kept.

## cameraDistanceMaxZoomFactor `CVar`
**Arguments:** `factor` (number)  
**Default:** 1

The farthest the camera can zoom out, as a multiple of 15 yards, as in retail: **1** = 15 yards, **2** = 30 yards. In 3.3.5a it is made from the game's own `cameraDistanceMax` times `cameraDistanceMaxFactor`, capped at 50 yards, and setting it rewrites `cameraDistanceMaxFactor` to match (after setting `cameraDistanceMax` to **15** if it was **0**). It isn't saved itself: the game saves the two cvars it is made from, so changing `cameraDistanceMax` changes it too.

## cameraDistanceRateMult `CVar`
**Arguments:** `multiplier` (number)  
**Default:** 1

Retail's speed multiplier for the zoom spring, in range **0.0028**-**50**: higher values settle a zoom sooner. Only used while the zoom spring moves the camera (`cameraZoomSpring`).

## cameraZoomSpring `CVar`
**Arguments:** `mode` (number)  
**Default:** 1

This mod's own. The camera eases to each zoom distance the way retail's does, and retail's zoom limits come with it, in vehicle seats too.

- **0** = The game's own zoom movement, except while dynamic pitch or the shoulder offset is on: they need the spring and use it anyway
- **1** = Retail's zoom spring

## cameraCollisionOffsetRecovery `CVar`
**Arguments:** `rate` (number)  
**Default:** 2

This mod's own, in range **0**-**50**. "Above 0, a wall pulls the camera in along its line to the shoulder instead of sideways, and the shoulder comes back out at this rate per second (0 = retail)".

Only acts while the camera is offset to the side (`test_cameraOverShoulder`), which needs `CameraKeepCharacterCentered` and `CameraReduceUnexpectedMovement` at **0**. At **0**, a wall moves the camera sideways, as in retail.

## Dynamic Pitch `CVars`

Tilts the camera with the zoom distance. Off in first person.

| CVar | Default | Range | Description |
|---|---|---|---|
| `test_cameraDynamicPitch` | 0 | none | "Adjust camera pitch according to zoom distance for a more cinematic view". Any value but **0** turns it on |
| `test_cameraDynamicPitchBaseFovPad` | 0.4 | 0-1 | "Fraction of screen height to keep feet below" |
| `test_cameraDynamicPitchBaseFovPadFlying` | 0.75 | 0-1 | "Fraction of screen height to keep character below when able to fly" |
| `test_cameraDynamicPitchBaseFovPadDownScale` | 0.25 | 0-1 | "Strength of dynamic pitch when looking down" |
| `test_cameraDynamicPitchSmartPivotCutoffDist` | 10 | 0-50 | "Dynamic pitch disables Smart Pivot within this camera distance" |

## Shoulder Offset `CVars`

| CVar | Default | Range | Description |
|---|---|---|---|
| `test_cameraOverShoulder` | 0 | none | Moves the camera to the side of your character: positive values to the right, negative to the left. The offset grows with your character's size, and with your mount's while mounted. Off in first person |

## Target Focus `CVars`

Turns the camera toward a target, to bring it closer to the center of the screen. The strengths are used as **0**-**1**: values outside it count as **0** or **1**.

| CVar | Default | Range | Description |
|---|---|---|---|
| `test_cameraTargetFocusEnemyEnable` | 0 | 0-1 | Focuses your target while it is an enemy you can attack |
| `test_cameraTargetFocusEnemyStrengthPitch` | 0.4 | none | How strongly the camera tilts up or down toward the enemy |
| `test_cameraTargetFocusEnemyStrengthYaw` | 0.5 | none | How strongly the camera turns sideways toward the enemy |
| `test_cameraTargetFocusInteractEnable` | 0 | 0-1 | Focuses the NPC you are interacting with, such as a quest giver or vendor. Works while `CameraKeepCharacterCentered` is **1** too |
| `test_cameraTargetFocusInteractStrengthPitch` | 0.75 | none | How strongly the camera tilts up or down toward the NPC |
| `test_cameraTargetFocusInteractStrengthYaw` | 1 | none | How strongly the camera turns sideways toward the NPC |

## Head Movement `CVars`

Makes the camera follow your character's head as it moves with the animations. Off on a taxi.

| CVar | Default | Range | Description |
|---|---|---|---|
| `test_cameraHeadMovementStrength` | 0 | none | Multiplies the standing and moving strengths below, doubled in first person. **0** turns it off |
| `test_cameraHeadMovementStandingStrength` | 0.3 | none | Strength while standing still |
| `test_cameraHeadMovementMovingStrength` | 0.5 | none | Strength while moving |
| `test_cameraHeadMovementStandingDampRate` | 10 | 0.0028-50 | How quickly the camera catches up with the head while standing still; higher is quicker |
| `test_cameraHeadMovementMovingDampRate` | 10 | 0.0028-50 | The same while moving |
| `test_cameraHeadMovementFirstPersonDampRate` | 20 | 0.0028-50 | The same in first person |
| `test_cameraHeadMovementRangeScale` | 5 | 0-50 | Camera distance, in multiples of your character's size, up to which head movement is at full strength. Past it, head movement fades out over twice that distance (30 sizes at most) |
| `test_cameraHeadMovementDeadZone` | 0.015 | 0-50 | Head movement within this distance doesn't move the camera. Read as the camera's target loads, so a change applies after a `/reload` or a loading screen |
