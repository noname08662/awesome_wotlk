setfenv(1, select(2, ...).env) -- 3.3.5a port: private environment, see Compat.lua
local L = LibStub("AceLocale-3.0"):NewLocale("DynamicCam", "enUS", true)


--------------------------------------------------------------------------------
-- General UI Elements
--------------------------------------------------------------------------------
L["Reset"] = "Reset"
L["Reset to global default"] = "Reset to global default"
L["(To restore the settings of a specific profile, restore the profile in the \"Profiles\" tab.)"] = "(To restore the settings of a specific profile, restore the profile in the \"Profiles\" tab.)"
L["Standard Settings"] = "Standard Settings"
L["<standardSettings_desc>"] = "These Standard Settings are applied when either no situation is active or when the active situation has no Situation Settings set up overriding the Standard Settings."
L["<standardSettingsOverridden_desc>"] = "Categories marked in blue are currently overridden by the active situation. You will thus not see any effect of changing the Standard Settings of blue categories while the overriding situation is active."
L["Currently overridden by the active situation %s."] = "Currently overridden by the active situation %s."
L["Situation disabled."] = "Situation disabled."
L["Situation enabled but condition not fulfilled."] = "Situation enabled but condition not fulfilled."
L["Situation has a script error."] = "Situation has a script error."
L["Help"] = "Help"
L["Detach"] = "Detach"
L["<detach_tooltip>"] = "Open the DynamicCam settings in a freely movable, resizable window. So it doesn't block the center of the screen while you make adjustments.\n\nYou can always type /dc into the chat to open this window as well."
L["<detach_combat>"] = "While in combat, we cannot automatically close the game's Options panel.\n\nYou can always open the detached window by typing /dc into the chat."
L["Reattach"] = "Reattach"
L["<reattach_tooltip>"] = "Close this window and open the DynamicCam settings inside the game's Options panel."
L["<reattach_combat>"] = "While in combat, we cannot automatically open the game's Options panel."
L["Increase opacity"] = "Increase opacity"
L["<opacity_tooltip>"] = "Increase the opacity of this window for better readability."
L["WARNING"] = "WARNING"
L["Error message:"] = "Error message:"
L["DynamicCam"] = "DynamicCam"


--------------------------------------------------------------------------------
-- Common Controls (Used Across Multiple Sections)
--------------------------------------------------------------------------------
L["Override Standard Settings"] = "Override Standard Settings"
L["<overrideStandardToggle_desc>"] = "Checking this box allows you to define settings in this category that override the Standard Settings whenever this situation is active. Unchecking erases the Situation Settings for this category."
L["Situation Settings"] = "Situation Settings"
L["These Situation Settings override the Standard Settings when the respective situation is active."] = "These Situation Settings override the Standard Settings when the respective situation is active."
L["Enable"] = "Enable"


--------------------------------------------------------------------------------
-- Options - Mouse Zoom
--------------------------------------------------------------------------------
L["Mouse Zoom"] = "Mouse Zoom"
-- NEW in the new UI: the category heading had no description of its own before.
L["<mouseZoomCategory_desc>"] = "How the camera moves in and out when you turn the mouse wheel: how far it may zoom out, how fast it travels, and how much distance a single wheel tick covers."
L["Maximum Camera Distance"] = "Maximum Camera Distance"
L["How many yards the camera can zoom away from your character."] = "How many yards the camera can zoom away from your character."
L["Camera Zoom Speed"] = "Camera Zoom Speed"
L["How fast the camera can zoom."] = "How fast the camera can zoom."
L["Zoom Increments"] = "Zoom Increments"
L["How many yards the camera should travel for each \"tick\" of the mouse wheel."] = "How many yards the camera should travel for each \"tick\" of the mouse wheel."
-- NEW in the new UI: this checkbox had no description of its own before.
L["<useReactiveZoom_desc>"] = "Enables DynamicCam's Reactive Zoom. While it is off, the mouse wheel zooms the way WoW does by default and the Reactive Zoom settings below have no effect."
L["Quick-Zoom Additional Increments"] = "Quick-Zoom Additional Increments"
L["How many yards per mouse wheel \"tick\" should be added when quick-zooming."] = "How many yards per mouse wheel \"tick\" should be added when quick-zooming."
L["Quick-Zoom Enter Threshold"] = "Quick-Zoom Enter Threshold"
L["How many yards the \"Reactive Zoom Target\" and the \"Current Zoom Value\" have to be apart to enter quick-zooming."] = "How many yards the \"Reactive Zoom Target\" and the \"Current Zoom Value\" have to be apart to enter quick-zooming."
L["Maximum Zoom Time"] = "Maximum Zoom Time"
L["The maximum time the camera should take to make \"Current Zoom Value\" equal to \"Reactive Zoom Target\"."] = "The maximum time the camera should take to make \"Current Zoom Value\" equal to \"Reactive Zoom Target\"."
L["Toggle Visual Aid"] = "Toggle Visual Aid"

-- TO BE DELETED when the old DC frame goes: the new UI splits this help text up
-- over the "Reactive Zoom" category heading and the individual settings it
-- describes. The four new strings below are its paragraphs, in order.
L["<reactiveZoom_desc>"] = "With DynamicCam's Reactive Zoom the mouse wheel controls the so called \"Reactive Zoom Target\". Whenever the \"Reactive Zoom Target\" and the \"Current Zoom Value\" are different, DynamicCam changes the \"Current Zoom Value\" until it matches the \"Reactive Zoom Target\" again.\n\nHow fast this zoom change is happening depends on \"Camera Zoom Speed\" and \"Maximum Zoom Time\". If \"Maximum Zoom Time\" is set low, the zoom change will always be executed fast, regardless of the \"Camera Zoom Speed\" setting. To achieve a slower zoom change, you must set \"Maximum Zoom Time\" to a higher value and \"Camera Zoom Speed\" to a lower value.\n\nTo enable faster zooming with faster mouse wheel movement, there is \"Quick-Zoom\": if the \"Reactive Zoom Target\" is further away from the \"Current Zoom Value\" than the \"Quick-Zoom Enter Threshold\", the amount of \"Quick-Zoom Additional Increments\" is added to every mouse wheel tick.\n\nTo get a feeling of how this works, you can toggle the visual aid while finding your ideal settings. You can also freely move this graph by left-clicking and dragging it. A right-click closes it."
-- Paragraph 1 -> the "Reactive Zoom" category heading.
L["<reactiveZoomCategory_desc>"] = "With DynamicCam's Reactive Zoom the mouse wheel controls the so called \"Reactive Zoom Target\". Whenever the \"Reactive Zoom Target\" and the \"Current Zoom Value\" are different, DynamicCam changes the \"Current Zoom Value\" until it matches the \"Reactive Zoom Target\" again."
-- Paragraph 2 -> "Maximum Zoom Time" slider.
L["<maximumZoomTime_desc>"] = "How fast the zoom change is happening depends on \"Camera Zoom Speed\" and \"Maximum Zoom Time\". If \"Maximum Zoom Time\" is set low, the zoom change will always be executed fast, regardless of the \"Camera Zoom Speed\" setting. To achieve a slower zoom change, you must set \"Maximum Zoom Time\" to a higher value and \"Camera Zoom Speed\" to a lower value."
-- Paragraph 3 -> "Quick-Zoom Additional Increments" slider.
L["<quickZoom_desc>"] = "To enable faster zooming with faster mouse wheel movement, there is \"Quick-Zoom\": if the \"Reactive Zoom Target\" is further away from the \"Current Zoom Value\" than the \"Quick-Zoom Enter Threshold\", the amount of \"Quick-Zoom Additional Increments\" is added to every mouse wheel tick."
-- Paragraph 4 -> the visual aid toggle in the "Reactive Zoom" heading. Reworded:
-- the original claimed a right-click closes the graph, which it does not (there
-- is no right-click handler); it is closed with this button or its own X.
L["<visualAid_desc>"] = "Show a visual aid to get a feeling of how Reactive Zoom works."


--------------------------------------------------------------------------------
-- Options - Mouse Look
--------------------------------------------------------------------------------
L["Mouse Look"] = "Mouse Look"
L["Horizontal Speed"] = "Horizontal Speed"
L["How much the camera yaws horizontally when in mouse look mode."] = "How much the camera yaws horizontally when in mouse look mode."
L["Vertical Speed"] = "Vertical Speed"
L["How much the camera pitches vertically when in mouse look mode."] = "How much the camera pitches vertically when in mouse look mode."
L["<mouseLook_desc>"] = "How much the camera moves when you move the mouse in \"mouse look\" mode; i.e. while the left or right mouse button is pressed.\n\nThe \"Mouse Look Speed\" slider of WoW's default interface settings controls horizontal and vertical speed at the same time: automatically setting horizontal speed to 2 x vertical speed. DynamicCam overrides this and allows you a more customized setup."


--------------------------------------------------------------------------------
-- Options - Field of View
--------------------------------------------------------------------------------
L["Field of View"] = "Field of View"
L["The camera's field of view. Lower values are more zoomed in, higher values show more of your surroundings."] = "The camera's field of view. Lower values are more zoomed in, higher values show more of your surroundings."

-- TO BE DELETED when the old DC frame goes: in the new UI this whole text
-- became the "Field of View" category's "i" tooltip (what FOV is and how to use
-- it), while the short line above stays on the slider itself (which way the
-- values go).
L["<cameraFov_desc>"] = "The field of view (FOV) determines how much of the game world is visible on your screen at once. A higher FOV shows more of your surroundings but makes everything appear a little further away, while a lower FOV zooms in for a more cinematic, close-up feel.\n\nUsing DynamicCam situations, you can for example widen the FOV while running around and narrow it during NPC interactions or combat."
-- Both paragraphs -> the "Field of View" category heading.
L["<cameraFovCategory_desc>"] = "The field of view (FOV) determines how much of the game world is visible on your screen at once. A higher FOV shows more of your surroundings but makes everything appear a little further away, while a lower FOV zooms in for a more cinematic, close-up feel.\n\nUsing DynamicCam situations, you can for example widen the FOV while running around and narrow it during NPC interactions or combat."


--------------------------------------------------------------------------------
-- Options - Horizontal Offset
--------------------------------------------------------------------------------
L["Horizontal Offset"] = "Horizontal Offset"
L["Camera Over Shoulder Offset"] = "Camera Over Shoulder Offset"
L["Positions the camera left or right from your character."] = "Positions the camera left or right from your character."

-- TO BE DELETED when the old DC frame goes: these are all caveats of the
-- feature rather than of the slider's value, so in the new UI they became the
-- "Horizontal Offset" category's "i" tooltip, while the short line above stays
-- on the slider itself (what it does).
L["<cameraOverShoulder_desc>"] = "For this to come into effect, DynamicCam automatically temporarily disables WoW's motion sickness setting. So if you need the Motion Sickness setting, do not use the horizontal offset in these situations.\n\nWhen you are selecting your own character, WoW automatically switches to an offset of zero. There is nothing we can do about this. We also cannot do anything about offset jerks that may occur upon camera-to-wall collisions. A workaround is to use little to no offset while indoors.\n\nFurthermore, WoW strangely applies the offest differntly depending on player model or mount. If you prefer a constant offset, Ludius is working on another addon (CameraOverShoulder Fix) to resolve this."
-- All paragraphs -> the "Horizontal Offset" category heading.
L["<cameraOverShoulderCategory_desc>"] = "For this to come into effect, DynamicCam automatically temporarily disables WoW's motion sickness setting. So if you need the Motion Sickness setting, do not use the horizontal offset in these situations.\n\nWhen you are selecting your own character, WoW automatically switches to an offset of zero. There is nothing we can do about this. We also cannot do anything about offset jerks that may occur upon camera-to-wall collisions. A workaround is to use little to no offset while indoors.\n\nFurthermore, WoW strangely applies the offest differntly depending on player model or mount. If you prefer a constant offset, Ludius is working on another addon (CameraOverShoulder Fix) to resolve this."


--------------------------------------------------------------------------------
-- Options - Vertical Pitch
--------------------------------------------------------------------------------
L["Vertical Pitch"] = "Vertical Pitch"
-- NEW in the new UI: neither the category nor these settings explained what
-- "pitch" actually is; the old help text jumped straight into "Down Scale".
L["<pitchCategory_desc>"] = "\"Pitch\" is the camera's vertical angle: how far it is tilted up or down.\n\nWhen enabled, DynamicCam pitches the camera automatically instead of keeping it level behind your character, which gives a more cinematic view. Lower \"Pitch\" values pitch the camera upwards, higher values pitch it downwards."
L["<pitchEnable_desc>"] = "Enables the automatic camera pitch. While it is off, the camera stays level behind your character and the settings below have no effect."
L["Pitch (on ground)"] = "Pitch (on ground)"
L["<pitchOnGround_desc>"] = "The camera's vertical angle while you are on the ground. Lower values pitch the camera upwards, higher values pitch it downwards."
L["Pitch (flying)"] = "Pitch (flying)"
L["<pitchFlying_desc>"] = "The camera's vertical angle while you are flying. Lower values pitch the camera upwards, higher values pitch it downwards."
L["Down Scale"] = "Down Scale"
L["Smart Pivot Cutoff Distance"] = "Smart Pivot Cutoff Distance"
-- TO BE DELETED when the old DC frame goes: paragraphs 1 and 2 are both about
-- "Down Scale" (and how to set it up together with "Pitch"), paragraph 3 is
-- solely about "Smart Pivot Cutoff Distance". In the new UI they became those
-- two sliders' tooltips, so the category heading carries no help of its own.
L["<pitch_desc>"] = "If the camera is pitched upwards (lower \"Pitch\" value), the \"Down Scale\" setting determines how much this comes into effect while looking at your character from above. Setting \"Down Scale\" to 0 nullifies the effect of an upwards pitch while looking from above. On the contrary, while you are not looking from above or if the camera is pitched downwards (greater \"Pitch\" value), the \"Down Scale\" setting has little to no effect.\n\nThus, you should first find your preferred \"Pitch\" setting while looking at your character from behind. Afterwards, if you have chosen an upwards pitch, find your preferred \"Down Scale\" setting while looking from above.\n\n\nWhen the camera collides with the ground, it normally performs an upwards pitch on the spot of the camera-to-ground collision. An alternative is that the camera moves closer to your character's feet while performing this pitch. The \"Smart Pivot Cutoff Distance\" setting determines the distance that the camera has to be inside of to do the latter. Setting it to 0 never moves the camera closer (WoW's default), whereas setting it to the maximum zoom distance of 39 always moves the camera closer.\n\n"
-- Paragraphs 1 + 2 -> "Down Scale" slider.
L["<downScale_desc>"] = "If the camera is pitched upwards (lower \"Pitch\" value), the \"Down Scale\" setting determines how much this comes into effect while looking at your character from above. Setting \"Down Scale\" to 0 nullifies the effect of an upwards pitch while looking from above. On the contrary, while you are not looking from above or if the camera is pitched downwards (greater \"Pitch\" value), the \"Down Scale\" setting has little to no effect.\n\nThus, you should first find your preferred \"Pitch\" setting while looking at your character from behind. Afterwards, if you have chosen an upwards pitch, find your preferred \"Down Scale\" setting while looking from above."
-- Paragraph 3 -> "Smart Pivot Cutoff Distance" slider.
L["<smartPivot_desc>"] = "When the camera collides with the ground, it normally performs an upwards pitch on the spot of the camera-to-ground collision. An alternative is that the camera moves closer to your character's feet while performing this pitch. The \"Smart Pivot Cutoff Distance\" setting determines the distance that the camera has to be inside of to do the latter. Setting it to 0 never moves the camera closer (WoW's default), whereas setting it to the maximum zoom distance of 39 always moves the camera closer."


--------------------------------------------------------------------------------
-- Options - Target Focus
--------------------------------------------------------------------------------
L["Target Focus"] = "Target Focus"
L["Enemy Target"] = "Enemy Target"
L["Horizontal Strength"] = "Horizontal Strength"
L["Vertical Strength"] = "Vertical Strength"
L["Interaction Target (NPCs)"] = "Interaction Target (NPCs)"
-- NEW in the new UI: none of the six Target Focus settings had a description of
-- their own before. The strength texts are shared by both target kinds.
L["<targetFocusEnemyEnable_desc>"] = "Enables target focus while you have an enemy targeted. While it is off, the settings below have no effect."
L["<targetFocusInteractEnable_desc>"] = "Enables target focus while you are interacting with an NPC. While it is off, the settings below have no effect."
L["<targetFocusYaw_desc>"] = "How strongly the camera turns sideways to bring the target towards the center of the screen. Setting it to 0 disables the horizontal effect."
L["<targetFocusPitch_desc>"] = "How strongly the camera tilts up or down to bring the target towards the center of the screen. Setting it to 0 disables the vertical effect."
-- TO BE DELETED when the old DC frame goes: paragraph 1 applies to both target
-- kinds, so it was rephrased onto each of the two new category headings; the
-- bug report and its workaround concern the interaction target, so they went to
-- the "Target Focus (NPC)" heading only.
L["<targetFocus_desc>"] = "If enabled, the camera automatically tries to bring the target closer to the center of the screen. The strength determines the intensity of this effect.\n\nIf \"Enemy Target Focus\" and \"Interaction Target Focus\" are both enabled, there seems to be a strange bug with the latter: When interacting with an NPC for the first time, the camera smoothly moves to its new angle as expected. But when you exit the interaction, it snaps immediately into its previous angle. When you then start the interaction again, it snaps again to the new angle. This is repeatable whenever talking to a new NPCs: only the first transition is smooth, all following are immediate.\nA workaround, if you want to use both \"Enemy Target Focus\" and \"Interaction Target Focus\", is to only activate \"Enemy Target Focus\" for DynamicCam situations in which you need it and in which NPC interactions are unlikely (like Combat)."
-- Paragraph 1, phrased per target kind -> the two category headings. (The new
-- UI has no "Target Focus" parent any more: the enemy and NPC cases are two
-- sibling categories that sit next to each other.)
L["Target Focus (Enemy)"] = "Target Focus (Enemy)"
L["Target Focus (NPC)"] = "Target Focus (NPC)"
L["<targetFocusEnemyCategory_desc>"] = "If enabled, the camera automatically tries to bring your current enemy target closer to the center of the screen. The strength determines the intensity of this effect."
-- Paragraph 1 (NPC wording) plus paragraph 2, whose bug report concerns this
-- case -> the "Target Focus (NPC)" category heading.
L["<targetFocusNpcCategory_desc>"] = "If enabled, the camera automatically tries to bring the NPC you are interacting with closer to the center of the screen. The strength determines the intensity of this effect.\n\nIf \"Target Focus (Enemy)\" and \"Target Focus (NPC)\" are both enabled, there seems to be a strange bug with the latter: When interacting with an NPC for the first time, the camera smoothly moves to its new angle as expected. But when you exit the interaction, it snaps immediately into its previous angle. When you then start the interaction again, it snaps again to the new angle. This is repeatable whenever talking to a new NPCs: only the first transition is smooth, all following are immediate.\n\nA workaround, if you want to use both, is to only activate \"Target Focus (Enemy)\" for DynamicCam situations in which you need it and in which NPC interactions are unlikely (like Combat)."


--------------------------------------------------------------------------------
-- Options - Head Tracking
--------------------------------------------------------------------------------
L["Head Tracking"] = "Head Tracking"
-- The old UI shows this greyed, as a technical aside under the Enable checkbox.
-- The new UI gives that checkbox a plain description instead (below), so this
-- key can go once the old frame does.
L["<headTrackingEnable_desc>"] = "(This could also be used as a continuous value between 0 and 1, but it is just multiplied with \"Strength (standing)\" and \"Strength (moving)\" respectively. So there is really no need for another slider.)"
L["<headTrackingToggle_desc>"] = "Enables head tracking. While it is off, the settings below have no effect."
L["Strength (standing)"] = "Strength (standing)"
L["Inertia (standing)"] = "Inertia (standing)"
L["Strength (moving)"] = "Strength (moving)"
L["Inertia (moving)"] = "Inertia (moving)"
L["Inertia (first person)"] = "Inertia (first person)"
L["Range Scale"] = "Range Scale"
L["Camera distance beyond which head tracking is reduced or disabled. (See explanation below.)"] = "Camera distance beyond which head tracking is reduced or disabled. (See explanation below.)"
L["(slider value transformed)"] = "(slider value transformed)"
L["Dead Zone"] = "Dead Zone"
L["Radius of head movement not affecting the camera. (See explanation below.)"] = "Radius of head movement not affecting the camera. (See explanation below.)"
L["(slider value devided by 10)"] = "(slider value devided by 10)"
L["Requires /reload to come into effect!"] = "Requires /reload to come into effect!"
-- TO BE DELETED when the old DC frame goes: paragraph 1 stayed on the "Head
-- Tracking" heading; paragraph 2 was split over the Strength / Inertia sliders
-- it describes; paragraphs 3 and 4 became the "Range Scale" and "Dead Zone"
-- tooltips (which is why those two no longer say "See explanation below").
L["<headTracking_desc>"] = "With head tracking enabled the camera follows the movement of your character's head. (While this can be a benefit for immersion, it may also cause nausea if you are prone to motion sickness.)\n\nThe \"Strength\" setting determines the intensity of this effect. Setting it to 0 disables head tracking. The \"Inertia\" setting determines how fast the camera reacts to head movements. Setting it to 0 also disables head tracking. The three cases \"standing\", \"moving\" and \"first person\" can be set up individually. There is no \"Strength\" setting for \"first person\" as it assumes the \"Strength\" settings of \"standing\" and \"moving\" respectively. If you want to enable or disable \"first person\" exclusively, use the \"Inertia\" sliders to disable the unwanted cases.\n\nWith the \"Range Scale\" setting you can set the camera distance beyond which head tracking is reduced or disabled. For example, with the slider set to 30 you will have no head tracking when the camera is more than 30 yards away from your character. However, there is a gradual transition from full head tracking to no head tracking, which starts at one third of the slider value. For example, with the slider value set to 30 you have full head tracking when the camera is closer than 10 yards. Beyond 10 yards, head tracking gradually decreases until it is completely gone beyond 30 yards. Hence, the slider's maximum value is 117 allowing for full head tracking at the maximum camera distance of 39 yards. (Hint: Use DynamicCam's \"Mouse Zoom\" visual aid to track the current camera distance while setting this up.)\n\nThe \"Dead Zone\" setting can be used to ignore smaller head movements. Setting it to 0 has the camera follow every slightest head movement, whereas setting it to a greater value results in it following only greater movements. Notice, that changing this setting only comes into effect after reloading the UI (type /reload into the console)."
-- Paragraph 1 -> "Head Tracking" category heading.
L["<headTrackingCategory_desc>"] = "With head tracking enabled the camera follows the movement of your character's head. (While this can be a benefit for immersion, it may also cause nausea if you are prone to motion sickness.)\n\nThe three cases \"standing\", \"moving\" and \"first person\" can be set up individually."
-- Paragraph 2, split up. Strength -> the two "Strength" sliders.
L["<headTrackingStrength_desc>"] = "The \"Strength\" setting determines the intensity of the head tracking effect. Setting it to 0 disables head tracking."
-- Inertia -> the "Inertia (standing)" and "Inertia (moving)" sliders.
L["<headTrackingInertia_desc>"] = "The \"Inertia\" setting determines how fast the camera reacts to head movements. Setting it to 0 also disables head tracking."
-- Inertia first person -> the "Inertia (first person)" slider (the case with no
-- "Strength" slider of its own).
L["<headTrackingFirstPerson_desc>"] = "The \"Inertia\" setting determines how fast the camera reacts to head movements. Setting it to 0 also disables head tracking.\n\nThere is no \"Strength\" setting for \"first person\" as it assumes the \"Strength\" settings of \"standing\" and \"moving\" respectively. If you want to enable or disable \"first person\" exclusively, use the \"Inertia\" sliders to disable the unwanted cases."
-- Paragraph 3 -> "Range Scale" slider.
L["<headTrackingRangeScale_desc>"] = "Camera distance beyond which head tracking is reduced or disabled. For example, with the slider set to 30 you will have no head tracking when the camera is more than 30 yards away from your character. However, there is a gradual transition from full head tracking to no head tracking, which starts at one third of the slider value. For example, with the slider value set to 30 you have full head tracking when the camera is closer than 10 yards. Beyond 10 yards, head tracking gradually decreases until it is completely gone beyond 30 yards. Hence, the slider's maximum value is 117 allowing for full head tracking at the maximum camera distance of 39 yards. (Hint: Use DynamicCam's \"Mouse Zoom\" visual aid to track the current camera distance while setting this up.)"
-- Paragraph 4 -> "Dead Zone" slider.
L["<headTrackingDeadZone_desc>"] = "Radius of head movement not affecting the camera. Setting it to 0 has the camera follow every slightest head movement, whereas setting it to a greater value results in it following only greater movements."


--------------------------------------------------------------------------------
-- Situations Tab
--------------------------------------------------------------------------------
L["Situations"] = "Situations"
-- NEW in the new UI: the Situations tab's own "i", the counterpart of
-- <standardSettings_desc> on the Standard Settings tab.
L["<situations_desc>"] = "A situation is a game state that DynamicCam reacts to, such as riding a mount, being in combat or talking to an NPC. Pick a situation here to set up what it does: which of the Standard Settings it overrides while it is active, what should happen when you enter or leave it, and what decides when it applies."
L["Select a situation to setup"] = "Select a situation to setup"
L["<selectedSituation_desc>"] = "\n%sColour codes:%s\n%s- Disabled situation.%s\n%s- Enabled but currently inactive situation.%s\n%s- Enabled and currently active situation.%s\n%s- Enabled situation with fulfilled condition but lower priority than the currently active situation.%s\n%s- Modified stock \"Situation Controls\" (reset recommended).%s\n%s- Erroneous \"Situation Controls\" (fixing required).%s"
L["If this box is checked, DynamicCam will enter the situation \"%s\" whenever its condition is fulfilled and no other situation with higher priority is active."] = "If this box is checked, DynamicCam will enter the situation \"%s\" whenever its condition is fulfilled and no other situation with higher priority is active."
L["Custom:"] = "Custom:"
L["(modified)"] = "(modified)"
L["Delete custom situation \"%s\".\n|cFFEE0000Attention: There will be no 'Are you sure?' prompt!|r"] = "Delete custom situation \"%s\".\n|cFFEE0000Attention: There will be no 'Are you sure?' prompt!|r"
L["Create a new custom situation."] = "Create a new custom situation."
-- NEW in the new UI: the Situations page (Ui/SituationsPage.lua).
L["New Situation"] = "New Situation"
L["Disable"] = "Disable"
L["Rename situation"] = "Rename situation"
L["Delete situation"] = "Delete situation"
L["Rename situation:"] = "Rename situation:"
L["Delete situation \"%s\"?"] = "Delete situation \"%s\"?"


--------------------------------------------------------------------------------
-- Situation Actions - General
--------------------------------------------------------------------------------
L["Situation Actions"] = "Situation Actions"
-- NEW in the new UI: Set View and Set Zoom are separate categories, so each
-- enable checkbox explains itself (the old UI had one group and a dropdown).
L["<setViewEnable_desc>"] = "Switch to one of your saved views when entering this situation. A view brings its own zoom level with it. Enabling this disables \"Set Zoom\", since a situation can only do one of the two."
L["<setZoomEnable_desc>"] = "Set the camera's zoom level when entering this situation. Enabling this disables \"Set View\", since a situation can only do one of the two."
L["Setup stuff to happen while in a situation or when entering/exiting it."] = "Setup stuff to happen while in a situation or when entering/exiting it."
L["Transition Time"] = "Transition Time"
L["Enter Transition Time"] = "Enter Transition Time"
L["The time in seconds for the transition when ENTERING this situation."] = "The time in seconds for the transition when ENTERING this situation."
L["Exit Transition Time"] = "Exit Transition Time"
L["The time in seconds for the transition when EXITING this situation."] = "The time in seconds for the transition when EXITING this situation."
L["<transitionTime_desc>"] = [[These transition times control how long it takes to transition between situations.

When entering a situation, the "Enter Transition Time" is used for:
  • Zoom transitions (when "Zoom/View" is enabled and NOT restoring a saved zoom)
  • Camera rotations (when "Rotation" is enabled)
    - For "Continuous" rotation: acceleration time to reach rotation speed
    - For "By Degrees" rotation: time to complete the rotation
  • UI fade out (when "Fade Out UI" is enabled)

When exiting a situation, the "Exit Transition Time" is used for:
  • Zoom restoration (when returning to a saved zoom level from "Restore Zoom" settings)
  • Camera rotation exit (when "Rotation" is enabled)
    - For "Continuous" rotation: deceleration time from rotation speed to stop
    - For "By Degrees" rotation with "Rotate Back": time to rotate back
  • Rotating the camera back (when "Rotate Back" is enabled)
  • UI fade in (when "Fade Out UI" was active)

IMPORTANT: When transitioning directly from one situation to another, the NEW situation's Enter Transition Time takes precedence over the old situation's Exit Transition Time for most features (camera rotation, UI fade). However, if zoom is being restored, the OLD situation's Exit Transition Time is used instead. The Exit Transition Time is also used when exiting to no situation.

Note: If you set transition times in the on-enter script using "this.timeToEnter" (see "Situation Controls"), those will override the settings here.]]


--------------------------------------------------------------------------------
-- Situation Actions - Zoom/View
--------------------------------------------------------------------------------
L["Zoom/View"] = "Zoom/View"
L["Zoom to a certain zoom level or switch to a saved camera view when entering this situation."] = "Zoom to a certain zoom level or switch to a saved camera view when entering this situation."
L["Set Zoom or Set View"] = "Set Zoom or Set View"
L["Zoom Type"] = "Zoom Type"
L["<viewZoomType_desc>"] = "Set Zoom: Zoom to a given zoom level with advanced options of transition time and zoom conditions.\n\nSet View: Switch to a saved camera view consisting of a fix zoom level and camera angle."
L["Set Zoom"] = "Set Zoom"
L["Set View"] = "Set View"
L["Set view to saved view:"] = "Set view to saved view:"
L["Select the saved view to switch to when entering this situation."] = "Select the saved view to switch to when entering this situation."
L["Instant"] = "Instant"
L["Make view transitions instant."] = "Make view transitions instant."
L["Restore view when exiting"] = "Restore view when exiting"
L["When exiting the situation restore the camera position to what it was at the time of entering the situation."] = "When exiting the situation restore the camera position to what it was at the time of entering the situation."
L["cameraSmoothNote"] = [[|cFFEE0000Attention:|r You are using WoW's "Camera Following Styles" that automatically put the camera behind the player. This does not work while you are in a customized saved view. It is possible to use customized saved views for situations in which camera following is not needed (e.g. NPC interaction). But after exiting the situation you have to return to a non-customized default view in order to make the camera following work again.]]
L["Restore to default view:"] = "Restore to default view:"
L["<viewRestoreToDefault_desc>"] = [[Select the default view to return to when exiting this situation.

View 1:   Zoom 0, Pitch 0
View 2:   Zoom 5.5, Pitch 10
View 3:   Zoom 5.5, Pitch 20
View 4:   Zoom 13.8, Pitch 30
View 5:   Zoom 13.8, Pitch 10]]
L["You are using the same view as saved view and as restore-to-default view. Using a view as restore-to-default view will reset it. Only do this if you really want to use it as a non-customized saved view."] = "You are using the same view as saved view and as restore-to-default view. Using a view as restore-to-default view will reset it. Only do this if you really want to use it as a non-customized saved view."
L["View %s is used as saved view in the situations:\n%sand as restore-to-default view in the situations:\n%s"] = "View %s is used as saved view in the situations:\n%sand as restore-to-default view in the situations:\n%s"
L["<view_desc>"] = [[WoW allows to save up to 5 custom camera views. View 1 is used by DynamicCam to save the camera position when entering a situation, such that it can be restored upon exiting the situation again, if you check the "Restore" box above. This is particularly nice for short situations like NPC interaction, allowing to switch to one view while talking to the NPC and afterwards back to what the camera was before. This is why View 1 cannot be selected in the above drop down menu of saved views.

Views 2, 3, 4 and 5 can be used to save a custom camera positions. To save a view, simply bring the camera into the desired zoom and angle. Then type the following command into the console (with # being the view number 2, 3, 4 or 5):

  /saveView #

Or for short:

  /sv #

Notice that the saved views are stored by WoW. DynamicCam only stores which view numbers to use. Thus, when you import a new DynamicCam situation profile with views, you probably have to set and save the appropriate views afterwards.


DynamicCam also provides a console command to switch to a view irrespective of entering or exiting situations:

  /setView #

To make the view transition instant, add an "i" after the view number. E.g. to immediately switch to the saved View 3 enter:

  /setView 3 i

]]
L["<zoomType_desc>"] = "\nSet: Always set the zoom to this value.\n\nOut: Only set the zoom, if the camera is currently closer than this.\n\nIn: Only set the zoom, if the camera is currently further away than this.\n\nRange: Zoom in, if further away than the given maximum. Zoom out, if closer than the given minimum. Do nothing, if the current zoom is within the [min, max] range."
L["Set"] = "Set"
L["Out"] = "Out"
L["In"] = "In"
L["Range"] = "Range"
L["Don't slow"] = "Don't slow"
L["Zoom transitions may be executed faster (but never slower) than the specified time above, if the \"Camera Zoom Speed\" (see \"Mouse Zoom\" settings) allows."] = "Zoom transitions may be executed faster (but never slower) than the specified time above, if the \"Camera Zoom Speed\" (see \"Mouse Zoom\" settings) allows."
L["Zoom Value"] = "Zoom Value"
L["Zoom to this zoom level."] = "Zoom to this zoom level."
L["Zoom out to this zoom level, if the current zoom level is less than this."] = "Zoom out to this zoom level, if the current zoom level is less than this."
L["Zoom in to this zoom level, if the current zoom level is greater than this."] = "Zoom in to this zoom level, if the current zoom level is greater than this."
L["Zoom Min"] = "Zoom Min"
L["Zoom Max"] = "Zoom Max"
L["Restore Zoom"] = "Restore Zoom"
L["<zoomRestoreSetting_desc>"] = "When you exit a situation (or exit the default of no situation being active), the current zoom level is temporarily saved, such that it could be restored once you enter this situation the next time. Here you can select how this is handled.\n\nThis setting is global for all situations."
L["Restore Zoom Mode"] = "Restore Zoom Mode"
L["<zoomRestoreSettingSelect_desc>"] = "\nNever: When entering a situation, the actual zoom setting (if any) of the entering situation is applied. No saved zoom is taken into account.\n\nAlways: When entering a situation, the last saved zoom of this situation is used. Its actual setting is only taken into account when entering the situation for the first time after login.\n\nAdaptive: The saved zoom is only used under certain circumstances. E.g. only when returning to the same situation you came from or when the saved zoom fulfills the criteria of the situation's \"in\", \"out\" or \"range\" zoom settings."
L["Never"] = "Never"
L["Always"] = "Always"
L["Adaptive"] = "Adaptive"
L["<zoom_desc>"] = [[To determine the current zoom level, you can either use the "Visual Aid" (toggled in DynamicCam's "Mouse Zoom" settings) or use the console command:

  /zoomInfo

Or for short:

  /zi]]


--------------------------------------------------------------------------------
-- Situation Actions - Rotation
--------------------------------------------------------------------------------
L["Rotation"] = "Rotation"
L["Start a camera rotation when this situation is active."] = "Start a camera rotation when this situation is active."
L["Rotation Type"] = "Rotation Type"
-- NEW in the new UI: category summaries for the Rotation and Fade Out UI
-- headings. The old UI had no heading of its own for either, so its texts are
-- all per-setting; these say what the whole category is for.
L["<rotationCategory_desc>"] = "Turn the camera while this situation is active: either rotating it continuously for as long as the situation lasts, or by a set number of degrees when entering it. Continuous rotation suits situations in which you are not steering the camera yourself, such as taxi rides, teleport casts or being AFK. A rotation by degrees can also be undone again when the situation ends."
L["<hideUICategory_desc>"] = "Fade out or hide the user interface while this situation is active, to keep the view clear for cinematic moments. You can fade it to a chosen opacity or hide it outright, and exempt individual frames - the minimap, the chat box, your party frames - from being faded with the rest."
L["<rotationType_desc>"] = "\nContinuously: The camera is rotating horizontally all the time while this situation is active. Only advisable for situations in which you are not mouse-moving the camera; e.g. teleport spell casting, taxi or AFK. Continuous vertical rotation is not possible as it would stop at the perpendicular upwards or downwards view.\n\nBy Degrees: After entering the situation, change the current camera yaw (horizontal) and/or pitch (vertical) by the given amount of degrees."
L["Continuously"] = "Continuously"
L["By Degrees"] = "By Degrees"
L["Rotation Speed"] = "Rotation Speed"
L["Speed at which to rotate in degrees per second. You can manually enter values between -900 and 900, if you want to get yourself really dizzy..."] = "Speed at which to rotate in degrees per second. You can manually enter values between -900 and 900, if you want to get yourself really dizzy..."
L["Yaw (-Left/Right+)"] = "Yaw (-Left/Right+)"
L["Degrees to yaw (left or right)."] = "Degrees to yaw (left or right)."
L["Pitch (-Down/Up+)"] = "Pitch (-Down/Up+)"
L["Degrees to pitch (up or down). There is no going beyond the perpendicular upwards or downwards view."] = "Degrees to pitch (up or down). There is no going beyond the perpendicular upwards or downwards view."
L["Rotate Back"] = "Rotate Back"
L["<rotateBack_desc>"] = "When exiting the situation, rotate back by the amount of degrees (modulo 360) rotated since entering the situation. This effectively brings you to the pre-entering camera position, unless you have in between changed the view angle with your mouse.\n\nIf you are entering a new situation with a rotation setting of its own, the \"rotate back\" of the exiting situation is ignored."


--------------------------------------------------------------------------------
-- Situation Actions - Fade Out UI
--------------------------------------------------------------------------------
L["Fade Out UI"] = "Fade Out UI"
L["Fade out or hide (parts of) the UI when this situation is active."] = "Fade out or hide (parts of) the UI when this situation is active."
L["Adjust to Immersion"] = "Adjust to Immersion"
L["<adjustToImmersion_desc>"] = "Many people use the Addon Immersion in combination with DynamicCam. Immersion has some hide UI features of its own which come into effect during NPC interaction. Under certain circumstances, DynamicCam's hide UI overrides that of Immersion. To prevent this, make your desired setting here in DynamicCam. Click this button to use the same fade-in and fade-out times as Immersion. For even more options, check out Ludius's other addon called \"Immersion ExtraFade\"."
L["Hide entire UI"] = "Hide entire UI"
L["<hideEntireUI_desc>"] = "There is a difference between a \"hidden\" UI and a \"just faded out\" UI: the faded-out UI elements have an opacity of 0 but can still be interacted with. Since DynamicCam 2.0 we are automatically hiding most UI elements if their opacity is 0. Thus, this option of hiding the entire UI after fade out is more of a relic. A reason to still use it may be to avoid unwanted interactions (e.g. mouse-over tooltips) of UI elements DynamicCam is still not hiding properly.\n\nThe opacity of the hidden UI is of course 0, so you cannot choose a different opacity nor can you keep any UI elements visible (except the FPS indicator).\n\nDuring combat we cannot change the hidden status of protected UI elements. Hence, such elements are always set to \"just faded out\" during combat. Notice that the opacity of the Minimap \"blips\" cannot be reduced. Thus, if you try to hide the Minimap, the \"blips\" are always visible during combat.\n\nWhen you check this box for the currently active situation, it will not be applied at once, because this would also hide this settings frame. You have to enter the situation for it to take effect, which is also possible with the situation \"Enable\" checkbox above.\n\nAlso notice that hiding the entire UI cancels Mailbox or NPC interactions. So do not use it for such situations!"
L["Keep FPS indicator"] = "Keep FPS indicator"
L["Do not fade out or hide the FPS indicator (the one you typically toggle with Ctrl + R)."] = "Do not fade out or hide the FPS indicator (the one you typically toggle with Ctrl + R)."
L["Fade Opacity"] = "Fade Opacity"
L["Fade the UI to this opacity when entering the situation."] = "Fade the UI to this opacity when entering the situation."
L["Excluded UI elements"] = "Excluded UI elements"
L["Keep Alerts"] = "Keep Alerts"
L["Still show alert popups from completed achievements, Covenant Renown, etc."] = "Still show alert popups from completed achievements, Covenant Renown, etc."
L["Keep Tooltip"] = "Keep Tooltip"
L["Still show the game tooltip, which appears when you hover your mouse cursor over UI or world elements."] = "Still show the game tooltip, which appears when you hover your mouse cursor over UI or world elements."
L["Keep Minimap"] = "Keep Minimap"
L["<keepMinimap_desc>"] = "Do not fade out the Minimap.\n\nNotice that we cannot reduce the opacity of the \"blips\" on the Minimap. These can only be hidden together with the whole Minimap, when the UI is faded to 0 opacity."
L["Keep Chat Box"] = "Keep Chat Box"
L["Do not fade out the chat box."] = "Do not fade out the chat box."
L["Keep Tracking Bar"] = "Keep Tracking Bar"
L["Do not fade out the tracking bar (XP, AP, reputation)."] = "Do not fade out the tracking bar (XP, AP, reputation)."
L["Keep Party/Raid"] = "Keep Party/Raid"
L["Do not fade out the Party/Raid frame."] = "Do not fade out the Party/Raid frame."
L["Keep Encounter Frame (Skyriding Vigor)"] = "Keep Encounter Frame (Skyriding Vigor)"
L["Do not fade out the Encounter Frame, which while skyriding is the Vigor display."] = "Do not fade out the Encounter Frame, which while skyriding is the Vigor display."
L["Keep additional frames"] = "Keep additional frames"
L["<keepCustomFrames_desc>"] = "The text box below allows you to define any frame you want to keep during NPC interaction.\n\nUse the console command /fstack to learn the names of frames.\n\nFor example, you may want to keep the buff icons next to the Minimap to be able to dismount during NPC interaction by clicking the appropriate icon."
L["Custom frames to keep"] = "Custom frames to keep"
L["Separated by commas."] = "Separated by commas."
L["Emergency Fade In"] = "Emergency Fade In"
L["Pressing Esc fades the UI back in."] = "Pressing Esc fades the UI back in."
L["<emergencyShow_desc>"] = [[Sometimes you need to show the UI even in situations where you normaly want it hidden. Older versions of DynamicCam established that the UI is shown whenever the Esc key is pressed. The downside of this is that the UI is also shown when the Esc key is used for other purposes like closing windows, cancelling spell casting etc. Unchecking the above checkbox disables this.

Notice however that you can lock yourself out of the UI this way! A better alternative to the Esc key are the following console commands, which show or hide the UI according to the current situation's "Fade Out UI" settings:

    /showUI
    /hideUI

For a convenient fade-in hotkey, put /showUI into a macro and assign a key to it in your "bindings-cache.wtf" file. E.g.:

    bind ALT+F11 MACRO Your Macro Name

If editing the "bindings-cache.wtf" file puts you off, you could use a keybind addon like "BindPad".

Using /showUI or /hideUI without any arguments takes the current situation's fade in or fade out time. But you can also provide a different transition time. E.g.:

    /showUI 0

to show the UI without any delay.]]
L["<hideUIHelp_desc>"] = "While setting up your desired UI fade effects, it can be annoying when the settings fade out as well. If this box is checked, DynamicCam's settings windows (including their menus and popups), the game's \"Options\" window and the \"Game Menu\" stay visible.\n\nThis setting is global for all situations."
L["Keep settings windows"] = "Keep settings windows"


--------------------------------------------------------------------------------
-- Situation Controls
--------------------------------------------------------------------------------
L["Situation Controls"] = "Situation Controls"
L["<situationControls_help>"] = "Here you control when a situation is active. Knowledge of the WoW UI API may be required. If you are happy with the stock situations of DynamicCam, just ignore this section. But if you want to create custom situations, you can check the stock situations here. You can also modify them, but beware: your changed settings will persist even if future versions of DynamicCam introduce important updates.\n\n"
L["Priority"] = "Priority"
L["The priority of this situation.\nMust be a number."] = "The priority of this situation.\nMust be a number."
L["Restore stock setting"] = "Restore stock setting"
L["Your \"Priority\" deviates from the stock setting for this situation (%s). Click here to restore it."] = "Your \"Priority\" deviates from the stock setting for this situation (%s). Click here to restore it."
L["<priority_desc>"] = "If the conditions of several different DynamicCam situations are fulfilled at the same time, the situation with the highest priority is entered. For example, whenever the condition of \"World Indoors\" is fulfilled, the condition of \"World\" is fulfilled as well. But as \"World Indoor\" has a higher priority than \"World\", it is prioritised. You can also see the priorities of all situations in the drop down menu above.\n\n"
L["Events"] = "Events"
L["Your \"Events\" deviate from the default for this situation. Click here to restore them."] = "Your \"Events\" deviate from the default for this situation. Click here to restore them."
L["<events_desc>"] = [[Here you define all the in-game events upon which DynamicCam should check the condition of this situation, to enter or exit it if applicable.

You can learn about in-game events using WoW's Event Log.
To open it, type this into the console:

  /eventtrace

A list of all possible events can also be found here:
https://warcraft.wiki.gg/wiki/Events

]]
L["Initialisation"] = "Initialisation"
L["Initialisation Script"] = "Initialisation Script"
L["Lua code using the WoW UI API."] = "Lua code using the WoW UI API."
L["Your \"Initialisation Script\" deviates from the stock setting for this situation. Click here to restore it."] = "Your \"Initialisation Script\" deviates from the stock setting for this situation. Click here to restore it."
L["<initialisation_desc>"] = [[The initialisation script of a situation is run once when DynamicCam is loaded (and also when the situation is modified). You would typically put stuff into it which you want to reuse in any of the other scripts (condition, on-enter, on-exit). This can make these other scripts a bit shorter.

For example, the initialisation script of the "Hearth/Teleport" situation defines the table "this.spells", which includes the spell IDs of teleport spells. The condition script can then simply access "this.spells" every time it is executed.

Like in this example, you can share any data object between the scripts of a situation by putting it into the "this" table.

]]
L["Condition"] = "Condition"
L["Condition Script"] = "Condition Script"
L["Lua code using the WoW UI API.\nShould return \"true\" if and only if the situation should be active."] = "Lua code using the WoW UI API.\nShould return \"true\" if and only if the situation should be active."
L["Your \"Condition Script\" deviates from the stock setting for this situation. Click here to restore it."] = "Your \"Condition Script\" deviates from the stock setting for this situation. Click here to restore it."
L["<condition_desc>"] = [[The condition script of a situation is run every time an in-game event of this situation is triggered. The script should return "true" if and only if this situation should be active.

For example, the condition script of the "City" situation uses the WoW API function "IsResting()" to check if you are currently in a resting zone:

  return IsResting()

Likewise, the condition script of the "City - Indoors" situation also uses the WoW API function "IsIndoors()" to also check if you are indoors:

  return IsResting() and IsIndoors()

A list of WoW API functions can be found here:
https://warcraft.wiki.gg/wiki/World_of_Warcraft_API

]]
L["Entering"] = "Entering"
L["On-Enter Script"] = "On-Enter Script"
L["Your \"On-Enter Script\" deviates from the stock setting for this situation. Click here to restore it."] = "Your \"On-Enter Script\" deviates from the stock setting for this situation. Click here to restore it."
L["<executeOnEnter_desc>"] = [[The on-enter script of a situation is run every time the situation is entered.

So far, the only example for this is the "Hearth/Teleport" situation in which we use the WoW API function "UnitCastingInfo()" to determine the cast duration of the current spell. We then assign this to the variables "this.timeToEnter", such that a zoom or rotation (see "Situation Actions") can take exactly as long as the spell cast. (Not all teleport spells have the same cast times.)

]]
L["Exiting"] = "Exiting"
L["On-Exit Script"] = "On-Exit Script"
L["Your \"On-Exit Script\" deviates from the stock setting for this situation. Click here to restore it."] = "Your \"On-Exit Script\" deviates from the stock setting for this situation. Click here to restore it."
L["Exit Delay"] = "Exit Delay"
L["Wait for this many seconds before exiting this situation."] = "Wait for this many seconds before exiting this situation."
L["Your \"Exit Delay\" deviates from the stock setting for this situation. Click here to restore it."] = "Your \"Exit Delay\" deviates from the stock setting for this situation. Click here to restore it."
L["<executeOnExit_desc>"] = [[The on-exit script of a situation is run every time the situation is exited. So far, no situation is using this.

The delay determines how many seconds to wait before exiting the situation. So far, the only example for this is the "Fishing" situation, where the delay gives you time to re-cast your fishing rod without exiting the situation.

]]
L["Export"] = "Export"
L["Coming soon(TM)."] = "Coming soon(TM)."
L["Import"] = "Import"
L["Select the settings you want to export."] = "Select the settings you want to export."
L["Select all and copy the export string below."] = "Select all and copy the export string below."
L["Test view %d"] = "Test view %d"
L["<exportSetView_desc>"] = "You are exporting a Set View. The view configuration is client specific and has to be recreated manually (using Save View) by whoever imports this situation. Please describe below how the importing user should configure the view. Use the \"Test view\" button to switch to your view while writing the description."
L["<import_desc>"] = "If someone shared a DynamicCam situation export string with you, paste it below and hit Accept. The settings it contains then appear as a checkbox tree; tick the ones you want and hit Import to apply them to the situation you currently have selected.\n"
L["Select the settings you want to import."] = "Select the settings you want to import."
L["Paste a situation export string here and hit Accept."] = "Paste a situation export string here and hit Accept."
L["Loaded export from \"%s\". Tick the settings you want and hit Import."] = "Loaded export from \"%s\". Tick the settings you want and hit Import."
L["Imported %d setting(s) into the current situation."] = "Imported %d setting(s) into the current situation."
L["Save current camera to View %d"] = "Save current camera to View %d"
L["<importSetView_desc>"] = "This import includes a Set View. The saved view is client specific, so it cannot be transferred. Recreate it manually: position your camera as described below, then use the button to save it into the imported view slot.\n\nThe exporter's description:"
L["The settings contained in the string are applied to the currently selected situation, overwriting those settings."] = "The settings contained in the string are applied to the currently selected situation, overwriting those settings."
L["Import failed: this is not a valid DynamicCam situation export string."] = "Import failed: this is not a valid DynamicCam situation export string."
L["Restore all stock Situation Controls"] = "Restore all stock Situation Controls"


--------------------------------------------------------------------------------
-- About / Profiles
--------------------------------------------------------------------------------
L["Hello and welcome to DynamicCam!"] = "Hello and welcome to DynamicCam!"
L["<welcomeMessage>"] = [[We're glad that you're here and we hope that you have fun with the addon.

DynamicCam (DC) was started in May 2016 by mpstark when the WoW devs at Blizzard introduced the experimental ActionCam features into the game. The main purpose of DC has been to provide a user interface for the ActionCam settings. Within the game, the ActionCam is still designated as "experimental" and there has been no sign from Blizzard to develop it further. There are some shortcomings, but we should be thankful that ActionCam was left in the game for enthusiast like us to use. :-) DC does not just allow you to change the ActionCam settings but to have different settings for different game situations. Not related to ActionCam, DC also provides features regarding camera zoom and UI fade-out.

The work of mpstark on DC continued until August 2018. While most features worked well for a substantial user base, mpstark had always considered DC to be in beta state and due to his waning investment in WoW he ended up not resuming his work. At that time, Ludius had already begun making adjustments to DC for himself, which was noticed by Weston (aka dernPerkins) who in early 2020 managed to get in touch with mpstark leading to Ludius taking over the development. The first non-beta version 1.0 was released in May 2020 including Ludius's adjustments up to that point. Afterwards, Ludius began to work on an overhaul of DC resulting in version 2.0 being released in Autum 2022.

When mpstark started DC, his focus was on making most customisations in-game instead of having to change the source code. This made it easier to experiment particularly with the different game situations. From version 2.0 on, these advanced settings have been moved to a special section called "Situation Controls". Most users will probably never need it, but for "power users" it is still available. A hazard of making changes there is that saved user settings always override DC's stock settings, even if new versions of DC bring updated stock settings. Hence, a warning is displayed at the top of this page whenever you have stock situations with modified "Situation Controls".

If you think one of DC's stock situations should be changed, you can always create a copy of it with your changes. Feel free to export this new situation and post it on DC's curseforge page. We may then add it as a new stock situtation of its own. You are also welcome to export and post your entire DC profile, as we are always looking for new profile presets which allow newcomers an easier entry to DC. If you find a problem or want to make a suggestion, just leave a note in the curseforge comments or even better use the Issues on GitHub. If you'd like to contribute, also feel free to open a pull request there.

Here are some handy slash commands:

    `/dynamiccam` or `/dc` opens this menu.
    `/zoominfo` or `/zi` prints out the current zoom level.

    `/zoom #1 #2` zooms to zoom level #1 in #2 seconds.
    `/yaw #1 #2` yaws the camera by #1 degrees in #2 seconds (negative #1 to yaw right).
    `/pitch #1 #2` pitches the camera by #1 degrees (negative #1 to pitch up).


]]
L["About"] = "About"
L["The following game situations have \"Situation Controls\" deviating from DynamicCam's stock settings.\n\n"] = "The following game situations have \"Situation Controls\" deviating from DynamicCam's stock settings.\n\n"
L["<situationControlsWarning>"] = "\nIf you are doing this on purpose, it is fine. Just be aware that any updates to these settings by the DynamicCam developers will always be overridden by your modified (possibly outdated) version. You can check the \"Situation Controls\" tab of each situation for details. If you are not aware of any \"Situation Controls\" modifications from your side and simply want to restore the stock control settings for *all* situations, hit this button:"
L["Profiles"] = "Profiles"
L["Manage Profiles"] = "Manage Profiles"
L["<manageProfilesWarning>"] = "Like many addons, DynamicCam uses the \"AceDB-3.0\" library to manage profiles. What you have to understand is that there is nothing like \"Save Profile\" here. You can only create new profiles and you can copy settings from another profile into the currently active one. Whatever change you make for the currently active profile is immediately saved! There is nothing like \"cancel\" or \"discard changes\". The \"Reset Profile\" button only resets to the global default profile.\n\nSo if you like your DynamicCam settings, you should create another profile into which you copy these settings as a backup. When you don't use this backup profile as your active profile, you can experiment with the settings and return to your original profile at any time by selecting your backup profile in the \"Copy from\" box.\n\nIf you want to switch profiles via macro, you can use the following:\n/run DynamicCam.db:SetProfile(\"Profile name here\")\n\n"
L["Profile presets"] = "Profile presets"
L["Import / Export"] = "Import / Export"


--------------------------------------------------------------------------------
-- MouseZoom.lua
--------------------------------------------------------------------------------
L["Current\nZoom\nValue"] = "Current\nZoom\nValue"
L["Reactive\nZoom\nTarget"] = "Reactive\nZoom\nTarget"
L["Reactive Zoom"] = "Reactive Zoom"
L["This graph helps you to\nunderstand how\nReactive Zoom works."] = "This graph helps you to\nunderstand how\nReactive Zoom works."


--------------------------------------------------------------------------------
-- ZoomBasedSettings.lua
--------------------------------------------------------------------------------
L["Zoom-based"] = "Zoom-based"
L["Edit Curve"] = "Edit Curve"
L["<zoomBased_desc>"] = "When enabled, this setting's value changes smoothly based on your camera zoom level instead of using a single fixed value.\n\nUse the checkbox to enable or disable this behavior. Click the gear icon to open the curve editor, where you can add control points to define exactly how the value changes as you zoom in and out."
L["DynamicCam: Zoom-Based Setting"] = "DynamicCam: Zoom-Based Setting"
L["CVAR: "] = "CVAR: "
L["Z\no\no\nm"] = "Z\no\no\nm"
L["Value"] = "Value"
L["Current Zoom/Value:"] = "Current Zoom/Value:"
L["Left-click: add/drag point\nRight-click: remove point"] = "Left-click: add/drag point\nRight-click: remove point"
L["Copy"] = "Copy"
L["<copy_tooltip>"] = "Copy this curve to the clipboard. It can then be pasted into any other curve editor, scaling automatically to fit the target value range."
L["Paste"] = "Paste"
L["<paste_tooltip>"] = "Replace this curve with the one from the clipboard, scaled to fit this setting's value range."
L["<paste_disabled_tooltip>"] = "No curve in the clipboard. Use Copy in any curve editor first."
L["Revert"] = "Revert"
L["<revert_tooltip>"] = "Revert the curve to the last saved state."
L["<revert_disabled_tooltip>"] = "No unsaved changes to revert."
L["Save"] = "Save"
L["<save_tooltip>"] = "Store the current curve. Unsaved changes are lost when closing the editor."
L["<save_disabled_tooltip>"] = "No unsaved changes to store."
L["Close"] = "Close"
L["<close_tooltip>"] = "Close the editor. Any unsaved changes will be discarded."


--------------------------------------------------------------------------------
-- Widgets.lua / SituationExport
--------------------------------------------------------------------------------
L["blank"] = "blank"


--------------------------------------------------------------------------------
-- Core.lua
--------------------------------------------------------------------------------
L["Enter name for custom situation:"] = "Enter name for custom situation:"
L["Cancel"] = "Cancel"
L["Create"] = "Create"
L["While you are using horizontal camera offset, DynamicCam prevents CameraKeepCharacterCentered!"] = "While you are using horizontal camera offset, DynamicCam prevents CameraKeepCharacterCentered!"
L["While you are using horizontal camera offset, DynamicCam prevents CameraReduceUnexpectedMovement!"] = "While you are using horizontal camera offset, DynamicCam prevents CameraReduceUnexpectedMovement!"
L["While you are using vertical camera pitch, DynamicCam prevents CameraKeepCharacterCentered!"] = "While you are using vertical camera pitch, DynamicCam prevents CameraKeepCharacterCentered!"


--------------------------------------------------------------------------------
-- CvarMonitor.lua
--------------------------------------------------------------------------------
L["Disabled"] = "Disabled"
L["Attention"] = "Attention"
L["Your DynamicCam addon lets you adjust horizontal and vertical mouse look speed individually! Just go to the \"Mouse Look\" settings of DynamicCam to make the adjustments there."] = "Your DynamicCam addon lets you adjust horizontal and vertical mouse look speed individually! Just go to the \"Mouse Look\" settings of DynamicCam to make the adjustments there."
L["The \"%s\" setting is disabled by DynamicCam, while you are using the horizontal camera over shoulder offset."] = "The \"%s\" setting is disabled by DynamicCam, while you are using the horizontal camera over shoulder offset."
L["cameraView=%s prevented by DynamicCam!"] = "cameraView=%s prevented by DynamicCam!"


--------------------------------------------------------------------------------
-- DefaultSettings.lua - Situation Names
--------------------------------------------------------------------------------
L["City"] = "City"
L["City (Indoors)"] = "City (Indoors)"
L["World"] = "World"
L["World (Indoors)"] = "World (Indoors)"
L["World (Combat)"] = "World (Combat)"
L["Dungeon/Scenario"] = "Dungeon/Scenario"
L["Dungeon/Scenario (Outdoors)"] = "Dungeon/Scenario (Outdoors)"
L["Dungeon/Scenario (Combat, Boss)"] = "Dungeon/Scenario (Combat, Boss)"
L["Dungeon/Scenario (Combat, Trash)"] = "Dungeon/Scenario (Combat, Trash)"
L["Raid"] = "Raid"
L["Raid (Outdoors)"] = "Raid (Outdoors)"
L["Raid (Combat, Boss)"] = "Raid (Combat, Boss)"
L["Raid (Combat, Trash)"] = "Raid (Combat, Trash)"
L["Arena"] = "Arena"
L["Arena (Combat)"] = "Arena (Combat)"
L["Battleground"] = "Battleground"
L["Battleground (Combat)"] = "Battleground (Combat)"
L["Mounted (any)"] = "Mounted (any)"
L["Mounted (only flying-mount)"] = "Mounted (only flying-mount)"
L["Mounted (only flying-mount + airborne)"] = "Mounted (only flying-mount + airborne)"
L["Mounted (only flying-mount + airborne + Skyriding)"] = "Mounted (only flying-mount + airborne + Skyriding)"
L["Mounted (only flying-mount + Skyriding)"] = "Mounted (only flying-mount + Skyriding)"
L["Mounted (only airborne)"] = "Mounted (only airborne)"
L["Mounted (only airborne + Skyriding)"] = "Mounted (only airborne + Skyriding)"
L["Mounted (only Skyriding)"] = "Mounted (only Skyriding)"
L["Shaman Ghost Wolf"] = "Shaman Ghost Wolf"
L["Druid Travel Form"] = "Druid Travel Form"
L["Dracthyr Soar"] = "Dracthyr Soar"
L["Skyriding Race"] = "Skyriding Race"
L["Taxi"] = "Taxi"
L["Vehicle"] = "Vehicle"
L["Hearth/Teleport"] = "Hearth/Teleport"
L["Annoying Spells"] = "Annoying Spells"
L["NPC Interaction"] = "NPC Interaction"
L["Mailbox"] = "Mailbox"
L["Fishing"] = "Fishing"
L["Gathering"] = "Gathering"
L["Swimming"] = "Swimming"
L["AFK"] = "AFK"
L["Pet Battle"] = "Pet Battle"
L["Professions Frame Open"] = "Professions Frame Open"
L["Camping"] = "Camping"

--------------------------------------------------------------------------------
-- DELETE WHEN OLD DC FRAME GOES
-- Referenced only by the old AceGUI UI (e.g. Options/ControlFactories.lua).
-- Each entry is superseded by a new-UI equivalent (Ui/Controls.lua etc.);
-- remove this whole section once that old frame is removed.
--------------------------------------------------------------------------------
-- Superseded by L["Enable"], now that Reactive Zoom's toggle is named like the
-- one in every other category.
L["Use Reactive Zoom"] = "Use Reactive Zoom"

-- Superseded by <zoomBased_desc>.
L["Enable zoom-based curve for this setting.\n\nWhen enabled, the value will change smoothly based on your camera zoom level instead of using a single fixed value. Click the gear icon to edit the curve."] = "Enable zoom-based curve for this setting.\n\nWhen enabled, the value will change smoothly based on your camera zoom level instead of using a single fixed value. Click the gear icon to edit the curve."
L["Open the curve editor.\n\nAllows you to define exactly how this setting changes as you zoom in and out. You can add control points to create a custom curve."] = "Open the curve editor.\n\nAllows you to define exactly how this setting changes as you zoom in and out. You can add control points to create a custom curve."
