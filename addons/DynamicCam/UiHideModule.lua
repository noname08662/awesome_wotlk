setfenv(1, select(2, ...).env) -- 3.3.5a port: private environment, see Compat.lua
local folderName, Addon = ...


-- For debugging:
-- We have to work with frame name, because some frames do not exist yet at startup.
-- local debugFrameName = "ClassTrainerFrame"


-- Have to store uiHiddenTime and currentConfig globally,
-- because several addons may use this module simultaneously.
if not ludius_UiHideModule then
  ludius_UiHideModule = {}

  -- Flag indicating if the UI is currently faded out.
  ludius_UiHideModule.uiHiddenTime = 0

  -- Save for each addon separately whether they have hidden the UI.
  ludius_UiHideModule.addonsHiddenStatus = {}

  -- The current configuration passed by the addon calling HideUI.
  ludius_UiHideModule.currentConfig = nil

  -- Collect alert frames that are created.
  ludius_UiHideModule.collectedAlertFrames = {}
end

-- For quick access.
local currentConfig = ludius_UiHideModule.currentConfig
local collectedAlertFrames = ludius_UiHideModule.collectedAlertFrames




-- Call Addon.HideUI(fadeOutTime, config) to hide UI keeping configured frames.
-- Call Addon.ShowUI(fadeInTime, true) when entering combat while UI is hidden.
--   This will show the actually hidden frames, that cannot be shown during combat,
--   but the fade out state will remain. You only see tooltips of faded-out frames.
-- Call Addon.ShowUI(fadeInTime, false) to show UI.

-- Accepted options for config argument of HideUI():
--   config.hideFrameRate
--   config.keepAlertFrames
--   config.keepTooltip
--   config.keepMinimap
--   config.keepChatFrame
--   config.keepPartyRaidFrame
--   config.keepTrackingBar
--   config.keepEncounterBar
--   config.keepCustomFrames
--   config.customFramesToKeep
--   config.UIParentAlpha     (while faded out)


-- Lua API
local _G = _G

local tonumber = tonumber
local tinsert = tinsert
local string_find = string.find
local string_match = string.match

local GetTime            = _G.GetTime
local InCombatLockdown   = _G.InCombatLockdown
local UnitInParty        = _G.UnitInParty


local CompactRaidFrameContainer = _G.CompactRaidFrameContainer





-- The user can define custom frames to keep visible.
-- To prevent these user settings from clashing with the other frames,
-- we store the names of frames handled by the addon.

-- Frames whose visibility is defined via explicit UI checkboxes/flags.
local flagFrames = {

  -- config.hideFrameRate
  ["FramerateLabel"] = true,
  ["FramerateText"] = true,

  -- config.keepAlertFrames
  ["CovenantRenownToast"] = true,


  -- config.keepMinimap
  ["MinimapCluster"] = true,
  -- Minimap is needed, because Immersion sets it to IgnoreParentAlpha.
  ["Minimap"] = true,

  -- config.keepTooltip
  ["GameTooltip"] = true,
  ["AceGUITooltip"] = true,
  ["AceConfigDialogTooltip"] = true,
  -- 3.3.5a port
  ["DynamicCamAceGUITooltip"] = true,
  ["DynamicCamAceConfigDialogTooltip"] = true,


  -- config.keepTrackingBar
  -- Retail
  ["StatusTrackingBarManager"] = true,
  ["BT4BarStatus"] = true,
  -- Classic
  ["MainMenuExpBar"] = true,
  ["ReputationWatchBar"] = true,
  -- GW2 UI
  ["GwExperienceFrame"] = true,


  -- config.keepEncounterBar
  ["EncounterBar"] = true,
}



-- config.keepChatFrame
for i = 1, 12, 1 do
  flagFrames["ChatFrame" .. i] = true
  flagFrames["ChatFrame" .. i .. "Tab"] = true
  flagFrames["ChatFrame" .. i .. "EditBox"] = true
  flagFrames["GwChatContainer" .. i] = true
end


-- config.keepPartyRaidFrame
for i = 1, 4, 1 do
  flagFrames["PartyMemberFrame" .. i] = true
  flagFrames["PartyMemberFrame" .. i .. "NotPresentIcon"] = true
end
-- Clients with Edit Mode (retail, Forever, Mists Classic) have no PartyMemberFrameN any more.
-- Their party member frames, as well as the raid-style CompactPartyFrame, are children of PartyFrame.
flagFrames["PartyFrame"] = true



-- Frames which are hidden by default.
local defaultHiddenFrames = {
  ["QuickJoinToastButton"] = true,
  ["PlayerFrame"] = true,
  ["PetFrame"] = true,
  ["TargetFrame"] = true,
  ["BuffFrame"] = true,
  ["DebuffFrame"] = true,
  ["ObjectiveTrackerFrame"] = true,
  -- TODO: Would have to fade every single 3D model separately.
  ["WardrobeFrame"] = true,
  ["CollectionsJournal"] = true,
  -- 3.3.5a port
  ["WatchFrame"] = true,
  ["TemporaryEnchantFrame"] = true,
}




if Bartender4 then
  defaultHiddenFrames["BT4Bar1"] = true
  defaultHiddenFrames["BT4Bar2"] = true
  defaultHiddenFrames["BT4Bar3"] = true
  defaultHiddenFrames["BT4Bar4"] = true
  defaultHiddenFrames["BT4Bar5"] = true
  defaultHiddenFrames["BT4Bar6"] = true
  defaultHiddenFrames["BT4Bar7"] = true
  defaultHiddenFrames["BT4Bar8"] = true
  defaultHiddenFrames["BT4Bar9"] = true
  defaultHiddenFrames["BT4Bar10"] = true
  defaultHiddenFrames["BT4Bar11"] = true
  defaultHiddenFrames["BT4Bar12"] = true
  defaultHiddenFrames["BT4Bar13"] = true
  defaultHiddenFrames["BT4Bar14"] = true
  defaultHiddenFrames["BT4Bar15"] = true
  defaultHiddenFrames["BT4BarBagBar"] = true
  defaultHiddenFrames["BT4BarMicroMenu"] = true
  defaultHiddenFrames["BT4BarStanceBar"] = true
  defaultHiddenFrames["BT4BarPetBar"] = true
else
  defaultHiddenFrames["MainMenuBar"] = true
  defaultHiddenFrames["MultiBarLeft"] = true
  defaultHiddenFrames["MultiBarRight"] = true
  defaultHiddenFrames["MultiBarBottomLeft"] = true
  defaultHiddenFrames["MultiBarBottomRight"] = true
  defaultHiddenFrames["MultiBar5"] = true
  defaultHiddenFrames["MultiBar6"] = true
  defaultHiddenFrames["MultiBar7"] = true
  defaultHiddenFrames["MultiBar8"] = true
  defaultHiddenFrames["ExtraAbilityContainer"] = true
  defaultHiddenFrames["MainMenuBarVehicleLeaveButton"] = true
  defaultHiddenFrames["MicroButtonAndBagsBar"] = true
  defaultHiddenFrames["MultiCastActionBarFrame"] = true
  defaultHiddenFrames["StanceBar"] = true
  defaultHiddenFrames["PetActionBar"] = true
  defaultHiddenFrames["PossessBar"] = true
  -- MainMenuBar became MainActionBar (retail since 11.2.7, Forever, Mists Classic) and PossessBar became
  -- PossessActionBar. The bags and the micro menu are no longer inside MicroButtonAndBagsBar either, but
  -- are children of UIParent on their own. We keep the old names for the clients that still have them.
  defaultHiddenFrames["MainActionBar"] = true
  defaultHiddenFrames["PossessActionBar"] = true
  defaultHiddenFrames["BagsBar"] = true
  defaultHiddenFrames["MicroMenuContainer"] = true
end


local keepDefaultHiddenFramesAsParent = {}


-- We need a function to change a frame's alpha without automatically showing the frame
-- (as done by the original UIFrameFade() defined in UIParent.lua).

if not ludius_FADEFRAMES then ludius_FADEFRAMES = {} end

local frameFadeManager = CreateFrame("FRAME")

local function UIFrameFadeRemoveFrame(frame)
  tDeleteItem(ludius_FADEFRAMES, frame)
end



-- Changed this to work with GetTime() instead of "elapsed" argument.
-- Because the first elapsed after login is always very long and we want
-- to be able to start a smooth fade out beginning at the first update.
local lastUpdate
local function UIFrameFade_OnUpdate(self)

  local elapsed = 0
  if lastUpdate then
    elapsed = GetTime() - lastUpdate
  end
  lastUpdate = GetTime()

  local index = 1
  local frame, fadeInfo
  while ludius_FADEFRAMES[index] do
    frame = ludius_FADEFRAMES[index]
    fadeInfo = frame.fadeInfo
    -- Reset the timer if there isn't one, this is just an internal counter
    if not fadeInfo.fadeTimer then
      fadeInfo.fadeTimer = 0
    end
    fadeInfo.fadeTimer = fadeInfo.fadeTimer + elapsed

    -- If the fadeTimer is less then the desired fade time then set the alpha otherwise hold the fade state, call the finished function, or just finish the fade
    if tonumber(fadeInfo.fadeTimer) < tonumber(fadeInfo.timeToFade) then
      if fadeInfo.mode == "IN" then
        frame:SetAlpha((fadeInfo.fadeTimer / fadeInfo.timeToFade) * (fadeInfo.endAlpha - fadeInfo.startAlpha) + fadeInfo.startAlpha)
      elseif fadeInfo.mode == "OUT" then
        frame:SetAlpha(((fadeInfo.timeToFade - fadeInfo.fadeTimer) / fadeInfo.timeToFade) * (fadeInfo.startAlpha - fadeInfo.endAlpha) + fadeInfo.endAlpha)
      end

      -- if frame:GetName() == debugFrameName then print("UIFrameFade_OnUpdate", elapsed, frame:GetName(), fadeInfo.fadeTimer, fadeInfo.timeToFade, "Setting alpha", frame:GetAlpha()) end

    else

      -- if frame:GetName() == debugFrameName then print("Last call of UIFrameFade_OnUpdate.", frame:GetName(), "Setting endAlpha", fadeInfo.endAlpha) end

      frame:SetAlpha(fadeInfo.endAlpha)
      -- Complete the fade and call the finished function if there is one
      UIFrameFadeRemoveFrame(frame)
      if fadeInfo.finishedFunc then
        fadeInfo.finishedFunc(fadeInfo.finishedArg1, fadeInfo.finishedArg2, fadeInfo.finishedArg3, fadeInfo.finishedArg4)
        fadeInfo.finishedFunc = nil
      end
    end

    index = index + 1
  end

  if #ludius_FADEFRAMES == 0 then
    self:SetScript("OnUpdate", nil)
    lastUpdate = nil
  end
end

local function UIFrameFade(frame, fadeInfo)
  if not frame then return end

  -- We make sure that we always call this with mode, startAlpha and endAlpha.
  assert(fadeInfo.mode)
  assert(fadeInfo.startAlpha)
  assert(fadeInfo.endAlpha)

  -- if frame:GetName() == debugFrameName then print("UIFrameFade", frame:GetName(), fadeInfo.mode, fadeInfo.startAlpha, fadeInfo.endAlpha) end

  frame.fadeInfo = fadeInfo
  frame:SetAlpha(fadeInfo.startAlpha)

  local index = 1
  while ludius_FADEFRAMES[index] do
    -- If frame is already set to fade then return
    if ludius_FADEFRAMES[index] == frame then
      return
    end
    index = index + 1
  end
  tinsert(ludius_FADEFRAMES, frame)

  if #ludius_FADEFRAMES == 1 then
    frameFadeManager:SetScript("OnUpdate", UIFrameFade_OnUpdate)
  end

end



-- A function to set a frame's alpha depending on mouse over and
-- whether we are fading/faded out or not.
local function SetMouseOverAlpha(frame)
  -- Only do something to frames for which the hovering was activated.
  if frame.ludius_mouseOver == nil then return end

  -- Fading or faded out.
  if frame.ludius_fadeout then

    -- If the mouse is hovering over the status bar, show it with alpha 1.
    if frame.ludius_mouseOver then
      -- In case we are currently fading out,
      -- interrupt the fade out in progress.
      UIFrameFadeRemoveFrame(frame)
      frame.ludius_alreadyOnIt = nil
      frame:SetAlpha(1)

    -- Otherwise use the faded out alpha.
    else
      frame:SetAlpha(frame.ludius_alphaAfterFadeOut)
    end

  end
end



-- ReputationWatchBar and MainMenuExpBar are the old classic status bars. Where they exist we hook those, and
-- everywhere else the status tracking bar containers, which is what this used to decide from the client flavor.
if not ReputationWatchBar then

  local function SetMouseOverFading(barManager)
    -- Have to do this for the single bars.
    -- Otherwise the text does not pop up any more when hovering over the bars.
    -- It seems that OnEnter of a parent prevents the OnEnter of children to be triggered.
    -- But only the OnEnter of single bars shows the bar text.
    for _, frame in pairs(barManager.bars) do
      if not frame.ludius_hooked then
        frame:HookScript("OnEnter", function()
          StatusTrackingBarManager.ludius_mouseOver = true
          SetMouseOverAlpha(StatusTrackingBarManager)
        end)
        frame:HookScript("OnLeave", function()
          StatusTrackingBarManager.ludius_mouseOver = false
          SetMouseOverAlpha(StatusTrackingBarManager)
        end)
        frame.ludius_hooked = true
      end
    end

  end
  SetMouseOverFading(MainStatusTrackingBarContainer)
  SetMouseOverFading(SecondaryStatusTrackingBarContainer)

else

  -- Dirty work around with global flag until fade UI has become a lib to share between addons.
  if not ludius_bars_hooked then
    for _, frame in pairs({ReputationWatchBar, MainMenuExpBar}) do

      frame:HookScript("OnEnter", function()
        ReputationWatchBar.IEF_tempAlpha = ReputationWatchBar:GetAlpha()
        ReputationWatchBar:SetAlpha(1)
        MainMenuExpBar.IEF_tempAlpha = MainMenuExpBar:GetAlpha()
        MainMenuExpBar:SetAlpha(1)
      end )

      frame:HookScript("OnLeave", function()
        if (ReputationWatchBar.IEF_tempAlpha ~= nil) then
          ReputationWatchBar:SetAlpha(ReputationWatchBar.IEF_tempAlpha)
        end
        if (MainMenuExpBar.IEF_tempAlpha ~= nil) then
          MainMenuExpBar:SetAlpha(MainMenuExpBar.IEF_tempAlpha)
        end
      end )
      
    end
    ludius_bars_hooked = true
    
  end
end



if C_AddOns.IsAddOnLoaded("GW2_UI") then
  -- GW2_UI seems to offer no way of hooking any of its functions.
  -- So we have to do it like this.
  local enterWorldFrame = CreateFrame("Frame")
  enterWorldFrame:RegisterEvent("PLAYER_ENTERING_WORLD")
  enterWorldFrame:SetScript("OnEvent", function(_, event, isLogin, isReload)
    if not isLogin and not isReload then return end
    
    if GwExperienceFrame then
      GwExperienceFrame:HookScript("OnEnter", function()
        GwExperienceFrame.ludius_mouseOver = true
        SetMouseOverAlpha(GwExperienceFrame)
      end)
      GwExperienceFrame:HookScript("OnLeave", function()
        GwExperienceFrame.ludius_mouseOver = false
        SetMouseOverAlpha(GwExperienceFrame)
      end)
    end
  end)
end



-- To hide the tooltip of bag items.
-- (While we are actually hiding other frames to suppress their tooltips,
-- this is not practical for the bag, as opening may cause an annoying FPS drop.)
local function GameTooltipHider(self)

  if ludius_UiHideModule.uiHiddenTime == 0 or not self then return end

  local ownerName = nil
  if self:GetOwner() then
    ownerName = self:GetOwner():GetName()
  end
  if ownerName == nil then return end

  if string_find(ownerName, "^ContainerFrame") or ownerName == "ChatFrameChannelButton" then
    self:Hide()
  -- else
    -- print(ownerName)
  end
end



if TooltipDataProcessor then
  TooltipDataProcessor.AddTooltipPostCall(Enum.TooltipDataType.Item, GameTooltipHider)
else
  GameTooltip:HookScript("OnTooltipSetItem", GameTooltipHider)
end
GameTooltip:HookScript("OnTooltipSetDefaultAnchor", GameTooltipHider)
GameTooltip:HookScript("OnShow", GameTooltipHider)



-- Frame properties written by addon code can come back as "secret" values, which
-- cannot be used in a boolean test (see the ignoreParentAlpha tracking below for the
-- case that made us aware of this). The game does not tell us which aspects behave
-- this way, and the taint need not be ours: any other addon writing to the same frame
-- has the same effect. So we read such properties through helpers that are guaranteed
-- to yield a plain boolean, assuming whichever value is harmless if we cannot know.
local function SecretSafeBool(value, valueIfSecret)
  if issecretvalue and issecretvalue(value) then return valueIfSecret end
  return value and true or false
end

-- Assuming "not shown" makes us leave the frame alone.
local function IsShown(frame)
  local shown = frame:IsShown()
  return SecretSafeBool(shown, false)
end

-- Assuming "protected" keeps us from touching the frame while in combat lockdown.
local function IsProtected(frame)
  local protected = frame:IsProtected()
  return SecretSafeBool(protected, true)
end


-- Edit Mode action bars (retail, Forever, Mists Classic) replace Show() and Hide() with Lua functions
-- that store the shown state in the bar and rearrange all bottom or right bars. When addon code calls
-- them, these stored values get tainted. Blizzard's own rearranging of the bars in combat (e.g. when the
-- pet bar appears or disappears) then reads them and gets blocked: "tried to call the protected function
-- MainActionBar:SetPointBase()". So instead we hide these bars by moving them to a hidden parent. This
-- runs none of the bars' Lua code, and Blizzard's layout keeps treating them as shown, so the other bars
-- do not move into their place while the UI is hidden.
local hiddenParent = CreateFrame("Frame", nil, UIParent)
hiddenParent:SetAllPoints()
hiddenParent:Hide()

local function IsEditModeActionBar(frame)
  return frame.EditModeActionBar_OnLoad ~= nil
end

-- SetParent() changes the frame level of the frame, and shifts all its descendants by the same amount.
-- Levels that would drop below 0 end up at the maximum level instead, and shifting back cannot undo
-- that. This breaks UI addons that deliberately put a child frame below its parent: GW2_UI's backdrop
-- of each action button (level 1 below a button at level 52) ended up at level 10000, covering the
-- button's icon and hotkey. So we remember the strata and level of the whole subtree and restore them.
local savedFrameLevels = {}

local function SaveFrameLevels(frame, levels)
  levels[frame] = {frame:GetFrameStrata(), frame:GetFrameLevel()}
  for _, child in ipairs({frame:GetChildren()}) do
    SaveFrameLevels(child, levels)
  end
end

-- Top-down, because changing a parent's level or strata moves its children along.
local function RestoreFrameLevels(frame, levels)
  local saved = levels[frame]
  if saved then
    if frame:GetFrameStrata() ~= saved[1] then frame:SetFrameStrata(saved[1]) end
    if frame:GetFrameLevel() ~= saved[2] then frame:SetFrameLevel(saved[2]) end
  end
  for _, child in ipairs({frame:GetChildren()}) do
    RestoreFrameLevels(child, levels)
  end
end


local function ConditionalHide(frame)
  if not frame then return end

  -- if frame:GetName() == debugFrameName then print("ConditionalHide", frame:GetName(), frame:GetParent():GetName(), frame:IsIgnoringParentAlpha()) end

  -- Checking for combat lockdown is not this function's concern.
  -- Functions calling it must make sure it is not called in combat lockdown.

  -- TODO: What if the combat started while the fade out was already happening???
  if IsProtected(frame) and InCombatLockdown() then
    print("ERROR: Should not try to hide", frame:GetName(), "in combat lockdown!")
  end

  if IsEditModeActionBar(frame) then
    if frame.ludius_parentBeforeFadeOut == nil then
      frame.ludius_parentBeforeFadeOut = frame:GetParent()
      savedFrameLevels[frame] = {}
      SaveFrameLevels(frame, savedFrameLevels[frame])
      frame:SetParent(hiddenParent)
    end
    return
  end

  if frame.ludius_shownBeforeFadeOut == nil then
    -- if frame:GetName() == debugFrameName then print("Remember it was shown", frame:IsShown()) end
    frame.ludius_shownBeforeFadeOut = IsShown(frame)
  end

  if IsShown(frame) then
    frame:Hide()
  end
end


local function ConditionalShow(frame)
  if not frame then return end

  if frame.ludius_parentBeforeFadeOut ~= nil then
    if IsProtected(frame) and InCombatLockdown() then
      print("ERROR: Should not try to show", frame:GetName(), "in combat lockdown!")
    end
    frame:SetParent(frame.ludius_parentBeforeFadeOut)
    if savedFrameLevels[frame] then
      RestoreFrameLevels(frame, savedFrameLevels[frame])
      savedFrameLevels[frame] = nil
    end
    frame.ludius_parentBeforeFadeOut = nil
    return
  end

  if frame.ludius_shownBeforeFadeOut == nil then return end

  -- if frame:GetName() == debugFrameName then print("ConditionalShow", frame:GetName(), frame.ludius_shownBeforeFadeOut) end

  if IsProtected(frame) and InCombatLockdown() then
    print("ERROR: Should not try to show", frame:GetName(), "in combat lockdown!")
  end


  -- If the frame is already shown, we leave it be.
  if not IsShown(frame) then

    -- For party and raid member frames, we cannot rely on ludius_shownBeforeFadeOut,
    -- so some more complex checks are necessary.

    -- Party member frames.
    if string_find(frame:GetName(), "^PartyMemberFrame") then

      -- The NotPresentIcon is taken care of by PartyMemberFrame_UpdateNotPresentIcon below.
      -- So we only handle the actual PartyMemberFrame and do nothing otherwise.
      if string_find(frame:GetName(), "^PartyMemberFrame(%d+)$") then

        -- 3.3.5a port
        if not GetNumGroupMembers then
          if GetPartyMember(frame:GetID()) and not (HIDE_PARTY_INTERFACE == "1" and GetNumRaidMembers() > 0) then
            frame:Show()
            -- We want to do the fade in ourselves.
            frame:SetAlpha(0)
          end

        -- Only show the party member frames, if we are in a party that is not a raid.
        -- (Use CompactRaidFrameContainer:IsShown() instead of UnitInRaid("player") because people might use
        -- an addon like SoloRaidFrame to show the raid frame even while not in raid.)
        elseif UnitInParty("player") and not IsShown(CompactRaidFrameContainer) then
          -- Only for as many frames as there are party members.
          local numGroupMembers = GetNumGroupMembers()
          local frameNumber = tonumber(string_match(frame:GetName(), "^PartyMemberFrame(%d+)"))
          if frameNumber < numGroupMembers then
            frame:Show()
            PartyMemberFrame_UpdateNotPresentIcon(frame)
            -- The above functions set the alpha, but we want to do the fade in ourselves.
            frame:SetAlpha(0)
            frame.notPresentIcon:SetAlpha(0)
          end
        end

      end


    -- Only show the CompactRaidFrameContainer, if the player is still in a party.
    elseif frame == CompactRaidFrameContainer then

      -- (Again also use CompactRaidFrameContainer:IsShown() because people might use
      -- an addon like SoloRaidFrame to show the raid frame even while not in raid.)
      if UnitInParty("player") or IsShown(CompactRaidFrameContainer) then
        frame:Show()
      end


    elseif frame.ludius_shownBeforeFadeOut then
      -- if frame:GetName() == debugFrameName then print("Have to show it again!") end
      frame:Show()
    end

  end

  frame.ludius_shownBeforeFadeOut = nil
end




-- Once addon code calls frame:SetIgnoreParentAlpha(), the return value of
-- frame:IsIgnoringParentAlpha() becomes a tainted "secret boolean" that
-- cannot be tested in addon code. We track the state ourselves instead.
local trackedIgnoreParentAlpha = {}


-- To prevent other addons (Immersion, I'm looking in your direction) from
-- setting Minimap's and MinimapCluster's ignoreParentAlpha to false, when this module does not.
local function ParentAlphaGuard(self, ignoreParentAlpha)
  -- print(self:GetName(), "SetIgnoreParentAlpha", ignoreParentAlpha, self.ludius_intendedIgnoreParentAlpha)
  if self.ludius_intendedIgnoreParentAlpha ~= nil and ignoreParentAlpha ~= self.ludius_intendedIgnoreParentAlpha then
    trackedIgnoreParentAlpha[self] = self.ludius_intendedIgnoreParentAlpha
    self:SetIgnoreParentAlpha(self.ludius_intendedIgnoreParentAlpha)
  else
    -- External code changed it and we're not overriding; update tracking.
    trackedIgnoreParentAlpha[self] = ignoreParentAlpha
  end
end

-- 3.3.5a port
if MinimapCluster.SetIgnoreParentAlpha then
  hooksecurefunc(MinimapCluster, "SetIgnoreParentAlpha", ParentAlphaGuard)
  hooksecurefunc(Minimap, "SetIgnoreParentAlpha", ParentAlphaGuard)
end




-- 3.3.5a port: 3.3.5a frames have no SetIgnoreParentAlpha
local canIgnoreParentAlpha = UIParent.SetIgnoreParentAlpha ~= nil
local parentAlphaHolder
local movedFrom = {}       -- frame -> its parent before we moved it
local waitingFrames = {}   -- frames to move once they can be moved
local wantedInside = {}    -- the dock -> the frames inside it that are to ignore their parent's alpha
local placeOnHide = {}     -- frames whose OnHide we hooked to move them then
local ownWindows = {}      -- DynamicCam's own windows, moved even while shown
local blizzardWindows = {"GameMenuFrame", "InterfaceOptionsFrame", "VideoOptionsFrame", "AudioOptionsFrame"}
local isBlizzardWindow = {}
local PlaceFrame

if not canIgnoreParentAlpha then
  parentAlphaHolder = CreateFrame("Frame", nil, nil)
  parentAlphaHolder:SetAllPoints(UIParent)
end

-- Gives parentAlphaHolder UIParent's scale and visibility, unless it is protected in combat.
local function SyncParentAlphaHolder()
  if InCombatLockdown() and IsProtected(parentAlphaHolder) then return end
  if parentAlphaHolder:GetScale() ~= UIParent:GetScale() then parentAlphaHolder:SetScale(UIParent:GetScale()) end
  if UIParent:IsShown() then parentAlphaHolder:Show() else parentAlphaHolder:Hide() end
end

local function PlaceWaitingFrames()
  for frame in pairs(waitingFrames) do PlaceFrame(frame) end
end

if parentAlphaHolder then
  SyncParentAlphaHolder()
  UIParent:HookScript("OnShow", SyncParentAlphaHolder)
  UIParent:HookScript("OnHide", SyncParentAlphaHolder)
  -- The client sets UIParent's scale itself (CGGameUI::SetUIScale), not through SetScale, and signals this event.
  local placementFrame = CreateFrame("Frame")
  placementFrame:RegisterEvent("UPDATE_FLOATING_CHAT_WINDOWS")
  placementFrame:RegisterEvent("DISPLAY_SIZE_CHANGED")
  placementFrame:RegisterEvent("PLAYER_REGEN_ENABLED")
  placementFrame:SetScript("OnEvent", function(_, event)
    SyncParentAlphaHolder()
    if event == "PLAYER_REGEN_ENABLED" then PlaceWaitingFrames() end
  end)
  if type(ChatEdit_DeactivateChat) == "function" then
    hooksecurefunc("ChatEdit_DeactivateChat", function() C_Timer.After(0, PlaceWaitingFrames) end)
  end
end

local function IsInside(frame, ancestor)
  local parent = frame:GetParent()
  while parent do
    if parent == ancestor then return true end
    parent = parent:GetParent()
  end
  return false
end

-- The frame that moves for a frame: the dock for a docked chat tab, else the frame itself.
local function MovingFrame(frame)
  if GeneralDockManager and IsInside(frame, GeneralDockManager) then return GeneralDockManager end
  return frame
end

-- Whether the frame is moved (or inside a moved frame), so that it no longer fades with its old parents.
local function IsMovedOut(frame)
  return parentAlphaHolder ~= nil and (frame == parentAlphaHolder or IsInside(frame, parentAlphaHolder))
end

local function IsInUse(frame)
  local box = ACTIVE_CHAT_EDIT_BOX
  return box ~= nil and (box == frame or IsInside(box, frame))
end

local function MoveFrame(frame, parent)
  local own, onHide, onShow = ownWindows[frame]
  if own then
    onHide, onShow = frame:GetScript("OnHide"), frame:GetScript("OnShow")
    frame:SetScript("OnHide", nil)
    frame:SetScript("OnShow", nil)
  end
  local levels = {}
  if frame.GetFrameStrata then SaveFrameLevels(frame, levels) end
  frame:SetParent(parent)
  if frame.GetFrameStrata then RestoreFrameLevels(frame, levels) end
  if own then
    frame:SetScript("OnHide", onHide)
    frame:SetScript("OnShow", onShow)
  end
end

-- Moves the frame where it belongs now, if it can be moved now; otherwise it waits.
PlaceFrame = function(frame)
  if movedFrom[frame] ~= nil and frame:GetParent() ~= parentAlphaHolder then
    movedFrom[frame] = nil
  end
  local from = movedFrom[frame]
  local wanted = trackedIgnoreParentAlpha[frame] == true or (wantedInside[frame] ~= nil and next(wantedInside[frame]) ~= nil)
  waitingFrames[frame] = nil
  if wanted == (from ~= nil) then return end
  if wanted and not IsInside(frame, UIParent) then return end

  local whileHidden = not ownWindows[frame]
    and (frame.ludius_collected or isBlizzardWindow[frame] or (frame.GetObjectType and frame:GetObjectType() == "GameTooltip"))
  if (InCombatLockdown() and IsProtected(frame)) or (not ownWindows[frame] and IsInUse(frame))
     or (whileHidden and frame:IsVisible()) then
    waitingFrames[frame] = true
    if whileHidden and not placeOnHide[frame] then
      placeOnHide[frame] = true
      frame:HookScript("OnHide", function(self)
        if waitingFrames[self] then C_Timer.After(0, function() PlaceFrame(self) end) end
      end)
    end
    return
  end

  if wanted then
    SyncParentAlphaHolder()
    movedFrom[frame] = frame:GetParent()
    MoveFrame(frame, parentAlphaHolder)
  else
    movedFrom[frame] = nil
    MoveFrame(frame, from)
  end
end


local function IsIgnoringParentAlpha(frame)
  local tracked = trackedIgnoreParentAlpha[frame]
  if tracked ~= nil then
    return tracked
  end
  -- 3.3.5a port
  if not canIgnoreParentAlpha then return false end
  -- We have not modified this frame yet, but another addon may well have.
  return SecretSafeBool(frame:IsIgnoringParentAlpha(), false)
end

local function TrackSetIgnoreParentAlpha(frame, ignoreParentAlpha)
  trackedIgnoreParentAlpha[frame] = ignoreParentAlpha
  -- 3.3.5a port
  if not canIgnoreParentAlpha then
    local moving = MovingFrame(frame)
    if moving ~= frame then
      wantedInside[moving] = wantedInside[moving] or {}
      wantedInside[moving][frame] = ignoreParentAlpha or nil
    end
    PlaceFrame(moving)
    return
  end
  frame:SetIgnoreParentAlpha(ignoreParentAlpha)
end

-- 3.3.5a port
Addon.KeepOwnWindow335 = function(frame, keep)
  if canIgnoreParentAlpha or not frame then return end
  ownWindows[frame] = true
  TrackSetIgnoreParentAlpha(frame, keep and true or false)
end

-- Blizzard's game menu and options windows, while the UI is faded (HideUI's config.keepSettingsWindows).
local function KeepBlizzardWindows335(keep)
  if canIgnoreParentAlpha then return end
  for _, name in ipairs(blizzardWindows) do
    local frame = _G[name]
    if frame then
      isBlizzardWindow[frame] = true
      if (trackedIgnoreParentAlpha[frame] == true) ~= keep then TrackSetIgnoreParentAlpha(frame, keep) end
    end
  end
end


-- To restore frames to their pre-hide ignore-parent-alpha state,
-- we remember it in the ludius_ignoreParentAlphaBeforeFadeOut variable.
local function ConditionalSetIgnoreParentAlpha(frame, ignoreParentAlpha)
  -- if frame:GetName() == debugFrameName then print("ConditionalSetIgnoreParentAlpha", ignoreParentAlpha) end

  if not frame or ignoreParentAlpha == nil then return end

  if frame.ludius_ignoreParentAlphaBeforeFadeOut == nil then
    frame.ludius_ignoreParentAlphaBeforeFadeOut = IsIgnoringParentAlpha(frame)
  end

  if IsIgnoringParentAlpha(frame) ~= ignoreParentAlpha then
    frame.ludius_intendedIgnoreParentAlpha = ignoreParentAlpha
    TrackSetIgnoreParentAlpha(frame, ignoreParentAlpha)
  end
end

local function ConditionalResetIgnoreParentAlpha(frame)
  -- if frame:GetName() == debugFrameName then print("ConditionalResetIgnoreParentAlpha") end

  if not frame or frame.ludius_ignoreParentAlphaBeforeFadeOut == nil then return end

  if IsIgnoringParentAlpha(frame) ~= frame.ludius_ignoreParentAlphaBeforeFadeOut then
    frame.ludius_intendedIgnoreParentAlpha = frame.ludius_ignoreParentAlphaBeforeFadeOut
    TrackSetIgnoreParentAlpha(frame, frame.ludius_ignoreParentAlphaBeforeFadeOut)
  end
  frame.ludius_ignoreParentAlphaBeforeFadeOut = nil
end




-- The alert frames have to be dealt with as they are created.
-- https://www.wowinterface.com/forums/showthread.php?p=337803
-- For testing:
-- /run UIParent:SetAlpha(0.5)
-- /run NewMountAlertSystem:ShowAlert("123") NewMountAlertSystem:ShowAlert("123")
-- /run CovenantRenownToast:ShowRenownLevelUpToast(C_Covenants.GetActiveCovenantID(), 40)


-- A flag for alert frames that are created/collected while the UI is hidden.
local currentAlertFramesIgnoreParentAlpha = false

local function AlertFramesSetIgnoreParentAlpha(ignoreParentAlpha)
  currentAlertFramesIgnoreParentAlpha = ignoreParentAlpha
  for _, v in pairs(collectedAlertFrames) do
    ConditionalSetIgnoreParentAlpha(v, ignoreParentAlpha)
  end
end

local function AlertFramesResetIgnoreParentAlpha()
  currentAlertFramesIgnoreParentAlpha = false
  for _, v in pairs(collectedAlertFrames) do
    ConditionalResetIgnoreParentAlpha(v)
  end
end


local function CollectAlertFrame(arg1, arg2)
  local frame = arg2 or arg1
  -- print("CollectAlertFrame", frame, currentAlertFramesIgnoreParentAlpha, frame and frame.ludius_collected)

  if frame and not frame.ludius_collected then
    tinsert(collectedAlertFrames, frame)
    frame.ludius_collected = true
  end

  if frame and currentAlertFramesIgnoreParentAlpha and not IsIgnoringParentAlpha(frame) then
    ConditionalSetIgnoreParentAlpha(frame, currentAlertFramesIgnoreParentAlpha)
  end
end

-- 3.3.5a port
for _, subSystem in pairs(AlertFrame.alertFrameSubSystems or {}) do
  local pool = type(subSystem) == "table" and subSystem.alertFramePool
  if type(pool) == "table" and type(pool.resetterFunc) == "function" then
    hooksecurefunc(pool, "resetterFunc", CollectAlertFrame)
  end
end

if AlertFrame_ShowNewAlert then
  hooksecurefunc("AlertFrame_ShowNewAlert", CollectAlertFrame)
end

-- 3.3.5a port
if not AlertFrame_ShowNewAlert then
  local function CollectAlertFrames335()
    for _, name in ipairs({"AchievementAlertFrame1", "AchievementAlertFrame2", "DungeonCompletionAlertFrame1"}) do
      if _G[name] then CollectAlertFrame(_G[name]) end
    end
  end
  CollectAlertFrames335()
  if type(AchievementAlertFrame_ShowAlert) == "function" then hooksecurefunc("AchievementAlertFrame_ShowAlert", CollectAlertFrames335) end
  if type(DungeonCompletionAlertFrame_ShowAlert) == "function" then hooksecurefunc("DungeonCompletionAlertFrame_ShowAlert", CollectAlertFrames335) end
end




-- targetIgnoreParentAlpha == true:  frame ignores parent alpha, and itself fades to targetAlpha (maybe different from UIParent's alpha).
-- targetIgnoreParentAlpha == false: frame adheres to parent alpha, but gets hidden, if targetAlpha (UIParent's alpha) is 0.
--
-- targetIgnoreParentAlpha == nil: Ignoring this frame!
-- This is needed for example, if the keeping or fading of a frame should be governed by another addon.
-- Like MinimapCluster is governed by Immersion and should therefore not be modified by IEF.
-- FadeInFrame() will automatically ignore non-faded frames as it will not find our ludius_ flags.
local function DoFadeOutFrame(frame, duration, targetIgnoreParentAlpha, targetAlpha)

  if not frame or targetIgnoreParentAlpha == nil then return end
  
  

  -- If another addon is already handling this, we don't touch it.
  if frame.ludius_alreadyOnIt ~= nil and frame.ludius_alreadyOnIt ~= folderName then
    return
  else
    frame.ludius_alreadyOnIt = folderName
  end

  assert(targetAlpha)

  -- Prevent callback functions of currently active timers.
  UIFrameFadeRemoveFrame(frame)

  -- if frame:GetName() == debugFrameName then print("FadeOutFrame", frame:GetName(), duration, targetIgnoreParentAlpha, frame:IsIgnoringParentAlpha(), targetAlpha, frame:GetAlpha()) end


  -- If a frame to be kept is not a direct child of UIParent,
  -- we have to make sure that the parent does not get hidden later.
  -- (e.g. In classic, the status tracking bars are children of MainMenuBar,
  -- which normally is in defaultHiddenFrames.)
  -- 3.3.5a port
  local function KeepParents()
    local currentParent = frame:GetParent()
    while currentParent and currentParent ~= UIParent and currentParent ~= WorldFrame do
      keepDefaultHiddenFramesAsParent[currentParent] = true
      currentParent = currentParent:GetParent()
    end
  end
  if targetIgnoreParentAlpha and targetAlpha > 0 and canIgnoreParentAlpha then
    KeepParents()
  end


  -- ludius_alphaBeforeFadeOut is only set, if this is a fresh FadeOutFrame().
  -- It is set to nil after a FadeOutFrame() is completed.
  -- Otherwise, we might falsely assume a wrong ludius_alphaBeforeFadeOut
  -- value while a fade-in is still in progress.
  if frame.ludius_alphaBeforeFadeOut == nil then
    frame.ludius_alphaBeforeFadeOut = frame:GetAlpha()
  end


  -- To use UIFrameFade() which is the same as UIFrameFadeOut, but with a callback function.
  local fadeInfo = {}
  fadeInfo.mode = "OUT"
  fadeInfo.timeToFade = duration
  fadeInfo.finishedArg1 = frame
  fadeInfo.finishedArg2 = targetAlpha
  fadeInfo.finishedFunc = function(finishedArg1, finishedArg2)
    -- if finishedArg1:GetName() == debugFrameName then print("Fade out finished", finishedArg1:GetName(), finishedArg2) end
    if finishedArg2 == 0 and (not IsProtected(finishedArg1) or not InCombatLockdown()) and not keepDefaultHiddenFramesAsParent[finishedArg1] then
      -- if finishedArg1:GetName() == debugFrameName then print("...and hiding!", finishedArg2) end
      ConditionalHide(finishedArg1)
    end

    finishedArg1.ludius_alreadyOnIt = nil
  end




  -- Frame should henceforth ignore parent alpha.
  if targetIgnoreParentAlpha then

    -- This is to let SetMouseOverAlpha() know whether we are
    -- currently fading/faded in or fading/faded out.
    -- Notice that we cannot use ludius_alphaBeforeFadeOut or ludius_alphaAfterFadeOut as this flag,
    -- because ludius_fadeout is unset at the beginning of a fade out
    -- and ludius_alphaBeforeFadeOut is unset at the end of a fade out.
    -- For an OnEnter/OnLeave during fade out, we do not want the alpha to change.
    frame.ludius_fadeout = true
    -- This is to let SetMouseOverAlpha() know which
    -- alpha to go back to OnLeave while the frame is faded or fading out.
    frame.ludius_alphaAfterFadeOut = targetAlpha
    SetMouseOverAlpha(frame)


    -- Frame was adhering to parent alpha before.
    -- Start the fade with parent's current alpha.
    if not IsIgnoringParentAlpha(frame) then
      local parent = frame:GetParent()
      fadeInfo.startAlpha = parent and parent:GetAlpha() or 1

    -- Frame was already ignoring parent alpha before.
    else
      fadeInfo.startAlpha = frame:GetAlpha()

    end
    fadeInfo.endAlpha = targetAlpha

    ConditionalSetIgnoreParentAlpha(frame, true)
    -- 3.3.5a port
    if targetAlpha > 0 and not canIgnoreParentAlpha and not IsMovedOut(frame) then
      KeepParents()
    end


  -- Frame should henceforth adhere to parent alpha.
  else

    -- Frame was ignoring parent alpha before.
    -- Start the fade with the frame's alpha, fade to UIParent's target alpha
    -- and only then unset ignore parent alpha.
    -- Notice that the frame's alpha is not overridden by parent alpha but combined.
    -- So we have to set the child's alpha to 1 at the same time as we stop ignoring
    -- parent alpha.
    if IsIgnoringParentAlpha(frame) then

      fadeInfo.startAlpha = frame:GetAlpha()
      fadeInfo.endAlpha = targetAlpha

      fadeInfo.finishedFunc = function(finishedArg1, finishedArg2)
        -- if finishedArg1:GetName() == debugFrameName then print("Fade out finished", finishedArg1:GetName(), finishedArg2) end
        finishedArg1:SetAlpha(1)
        ConditionalSetIgnoreParentAlpha(finishedArg1, false)
        if finishedArg2 == 0 and (not IsProtected(finishedArg1) or not InCombatLockdown()) and not keepDefaultHiddenFramesAsParent[finishedArg1] then
          ConditionalHide(finishedArg1)
        end

        finishedArg1.ludius_alreadyOnIt = nil
      end

    -- Frame was already adhering to parent alpha.
    -- We are not changing it.
    else

      -- if frame:GetName() == debugFrameName then print("was already adhering to parent alpha") end

      fadeInfo.startAlpha = frame:GetAlpha()
      fadeInfo.endAlpha = frame:GetAlpha()
    end

  end


  -- Cannot rely on UIFrameFade to finish within the same frame.
  if duration == 0 then
    frame:SetAlpha(fadeInfo.endAlpha)
    fadeInfo.finishedFunc(frame, targetAlpha)

  -- This is for some frames to not being shown in between two consecutive fade-outs that are both hiding them.
  elseif (frame == MinimapCluster or frame == ObjectiveTrackerFrame) and targetAlpha == 0 and targetIgnoreParentAlpha == false and frame:GetParent():GetAlpha() == 0 and IsShown(frame) then
    fadeInfo.finishedFunc(frame, targetAlpha)

  else
    -- if frame:GetName() == debugFrameName then print("Starting fade with", fadeInfo.startAlpha, fadeInfo.endAlpha, fadeInfo.mode, fadeInfo.timeToFade) end
    UIFrameFade(frame, fadeInfo)
  end

end


-- A single misbehaving frame must not abort the whole fade and with it whatever else
-- the calling addon is doing. So we fade every frame on its own and let a failure skip
-- just that frame. Each distinct failure is reported once, so it can still be diagnosed
-- instead of vanishing silently.
local reportedFadeErrors = {}
local function ReportFadeError(frame, errorMessage)
  local frameName = "unknown frame"
  if frame then
    local gotName, name = pcall(frame.GetName, frame)
    if gotName and name then frameName = name end
  end
  if reportedFadeErrors[frameName] then return end
  reportedFadeErrors[frameName] = true
  print(folderName .. ": Could not fade", frameName, "-", errorMessage)
end


local function FadeOutFrame(frame, duration, targetIgnoreParentAlpha, targetAlpha)
  local ok, errorMessage = pcall(DoFadeOutFrame, frame, duration, targetIgnoreParentAlpha, targetAlpha)
  if not ok then ReportFadeError(frame, errorMessage) end
end


local function DoFadeInFrame(frame, duration, enteringCombat)

  if not frame then return end

  -- If another addon is already handling this, we don't touch it.
  if frame.ludius_alreadyOnIt ~= nil and frame.ludius_alreadyOnIt ~= folderName then
    -- print(folderName, "not touching", frame:GetName())
    return
  else
    frame.ludius_alreadyOnIt = folderName
  end


  -- Prevent callback functions of currently active timers.
  UIFrameFadeRemoveFrame(frame)

  -- Only do something if we have touched this frame before.
  if frame.ludius_shownBeforeFadeOut == nil and frame.ludius_parentBeforeFadeOut == nil and frame.ludius_alphaBeforeFadeOut == nil and frame.ludius_ignoreParentAlphaBeforeFadeOut == nil then
    frame.ludius_alreadyOnIt = nil
    return
  end

  -- if frame:GetName() == debugFrameName then print("FadeInFrame", frame:GetName(), frame:IsIgnoringParentAlpha()) end


  if enteringCombat then
    -- When entering combat we have to show protected frames, which cannot be shown any more during combat.
    if IsProtected(frame) then
      ConditionalShow(frame)
    end
    frame.ludius_alreadyOnIt = nil
    -- But we do not yet do the fade in.
    return
  else
    ConditionalShow(frame)
  end


  -- To use UIFrameFade() which is the same as UIFrameFadeOut, but with a callback function.
  local fadeInfo = {}
  fadeInfo.mode = "IN"
  fadeInfo.timeToFade = duration
  fadeInfo.finishedArg1 = frame
  fadeInfo.finishedFunc = function(finishedArg1)
      finishedArg1.ludius_alphaBeforeFadeOut = nil
      finishedArg1.ludius_alphaAfterFadeOut = nil
      finishedArg1.ludius_alreadyOnIt = nil
    end


  -- Frame should henceforth ignore parent alpha.
  if frame.ludius_ignoreParentAlphaBeforeFadeOut == true then

    -- Frame was adhering to parent alpha before.
    -- Start the fade with parent's current alpha.
    if not IsIgnoringParentAlpha(frame) then
      fadeInfo.startAlpha = frame:GetParent():GetAlpha()
    -- Frame was already ignoring parent alpha before.
    else
      fadeInfo.startAlpha = frame:GetAlpha()
    end
    fadeInfo.endAlpha = frame.ludius_alphaBeforeFadeOut

    ConditionalResetIgnoreParentAlpha(frame)

  -- Frame should henceforth adhere to parent alpha.
  elseif frame.ludius_ignoreParentAlphaBeforeFadeOut == false then

    -- Frame was ignoring parent alpha before.
    -- Start the fade with the frame's alpha, fade to UIParent's target alpha
    -- (which is always 1 when we fade the UI back in) and only then unset
    -- ignore parent alpha.
    if IsIgnoringParentAlpha(frame) then
      fadeInfo.startAlpha = frame:GetAlpha()
      fadeInfo.endAlpha = 1

      fadeInfo.finishedFunc = function(finishedArg1)
        ConditionalResetIgnoreParentAlpha(finishedArg1)
        finishedArg1.ludius_alphaBeforeFadeOut = nil
        finishedArg1.ludius_alphaAfterFadeOut = nil
        finishedArg1.ludius_alreadyOnIt = nil
      end

    -- Frame was already adhering to parent alpha.
    -- We are not changing it.
    else
      fadeInfo.startAlpha = frame:GetAlpha()
      fadeInfo.endAlpha = frame:GetAlpha()
    end

  -- No stored value in ludius_ignoreParentAlphaBeforeFadeOut.
  else
    fadeInfo.startAlpha = frame:GetAlpha()
    fadeInfo.endAlpha = frame.ludius_alphaBeforeFadeOut or frame:GetAlpha()
  end

  -- if frame:GetName() == debugFrameName then print("Starting fade with", fadeInfo.startAlpha, fadeInfo.endAlpha, fadeInfo.mode) end


  -- Cannot rely on UIFrameFade to finish within the same frame.
  if duration == 0 then
    frame:SetAlpha(fadeInfo.endAlpha)
    fadeInfo.finishedFunc(frame)
  else
    UIFrameFade(frame, fadeInfo)
  end

  -- We can do this always when fading in.
  frame.ludius_fadeout = nil
  SetMouseOverAlpha(frame)

end


local function FadeInFrame(frame, duration, enteringCombat)
  local ok, errorMessage = pcall(DoFadeInFrame, frame, duration, enteringCombat)
  if not ok then ReportFadeError(frame, errorMessage) end
end


-- So the GameTooltip stays hidden while UI is faded.
local hideGameTooltip = nil
GameTooltip:HookScript("OnShow", function(self)
  if hideGameTooltip and self:GetOwner() == UIParent then
    self:Hide()
  end
end)


Addon.HideUI = function(fadeOutTime, config)

  -- print("HideUI", folderName, fadeOutTime, config.UIParentAlpha)

  keepDefaultHiddenFramesAsParent = {}


  -- Remember that the UI is faded.
  ludius_UiHideModule.uiHiddenTime = GetTime()
  ludius_UiHideModule.addonsHiddenStatus[folderName] = true

  currentConfig = config

  if config.hideFrameRate then
    -- The framerate label is a child of WorldFrame, while we just fade UIParent.
    -- That's why we have to set targetIgnoreParentAlpha to true.
    FadeOutFrame(FramerateLabel, fadeOutTime, true, config.UIParentAlpha)
    FadeOutFrame(FramerateText, fadeOutTime, true, config.UIParentAlpha)
  end

  AlertFramesSetIgnoreParentAlpha(config.keepAlertFrames)
  -- 3.3.5a port
  if config.keepSettingsWindows then KeepBlizzardWindows335(true) end
  FadeOutFrame(CovenantRenownToast, fadeOutTime, config.keepAlertFrames, config.keepAlertFrames and 1 or config.UIParentAlpha)

  FadeOutFrame(MinimapCluster, fadeOutTime, config.keepMinimap, config.keepMinimap and 1 or config.UIParentAlpha)
  -- Minimap is needed, because Immersion sets it to IgnoreParentAlpha.
  FadeOutFrame(Minimap, fadeOutTime, config.keepMinimap, config.keepMinimap and 1 or config.UIParentAlpha)

  FadeOutFrame(GameTooltip, fadeOutTime, config.keepTooltip, config.keepTooltip and 1 or config.UIParentAlpha)
  C_Timer.After(fadeOutTime, function()
    -- The UI may have been faded back in while we waited. Setting the flag now would keep
    -- suppressing tooltips until the next ShowUI().
    if ludius_UiHideModule.uiHiddenTime == 0 then return end
    hideGameTooltip = (config.keepTooltip == false)
  end)
  -- 3.3.5a port
  local shoppingTooltip1, shoppingTooltip2, shoppingTooltip3 = unpack(GameTooltip.shoppingTooltips)
  FadeOutFrame(shoppingTooltip1, fadeOutTime, config.keepTooltip, config.keepTooltip and 1 or config.UIParentAlpha)
  FadeOutFrame(shoppingTooltip2, fadeOutTime, config.keepTooltip, config.keepTooltip and 1 or config.UIParentAlpha)
  FadeOutFrame(shoppingTooltip3, fadeOutTime, config.keepTooltip, config.keepTooltip and 1 or config.UIParentAlpha)

  FadeOutFrame(AceGUITooltip, fadeOutTime, config.keepTooltip, config.keepTooltip and 1 or config.UIParentAlpha)
  FadeOutFrame(AceConfigDialogTooltip, fadeOutTime, config.keepTooltip, config.keepTooltip and 1 or config.UIParentAlpha)
  -- 3.3.5a port
  FadeOutFrame(DynamicCamAceGUITooltip, fadeOutTime, config.keepTooltip, config.keepTooltip and 1 or config.UIParentAlpha)
  FadeOutFrame(DynamicCamAceConfigDialogTooltip, fadeOutTime, config.keepTooltip, config.keepTooltip and 1 or config.UIParentAlpha)


  for i = 1, 12, 1 do
    if _G["ChatFrame" .. i] then
      FadeOutFrame(_G["ChatFrame" .. i], fadeOutTime, config.keepChatFrame, config.keepChatFrame and 1 or config.UIParentAlpha)
      FadeOutFrame(_G["ChatFrame" .. i .. "Tab"], fadeOutTime, config.keepChatFrame, config.keepChatFrame and 1 or config.UIParentAlpha)
      FadeOutFrame(_G["ChatFrame" .. i .. "EditBox"], fadeOutTime, config.keepChatFrame, config.keepChatFrame and 1 or config.UIParentAlpha)
    end

    if _G["GwChatContainer" .. i] then
      FadeOutFrame(_G["GwChatContainer" .. i], fadeOutTime, config.keepChatFrame, config.keepChatFrame and 1 or config.UIParentAlpha)
    end
  end


  -- Status tracking bars.
  -- Retail
  FadeOutFrame(StatusTrackingBarManager, fadeOutTime, config.keepTrackingBar, config.keepTrackingBar and config.trackingBarAlpha or config.UIParentAlpha)
  FadeOutFrame(BT4BarStatus, fadeOutTime, config.keepTrackingBar, config.keepTrackingBar and config.trackingBarAlpha or config.UIParentAlpha)
  -- Classic
  FadeOutFrame(MainMenuExpBar, fadeOutTime, config.keepTrackingBar, config.keepTrackingBar and config.trackingBarAlpha or config.UIParentAlpha)
  FadeOutFrame(ReputationWatchBar, fadeOutTime, config.keepTrackingBar, config.keepTrackingBar and config.trackingBarAlpha or config.UIParentAlpha)
  -- GW2 UI
  FadeOutFrame(GwExperienceFrame, fadeOutTime, config.keepTrackingBar, config.keepTrackingBar and config.trackingBarAlpha or config.UIParentAlpha)


  FadeOutFrame(EncounterBar, fadeOutTime, config.keepEncounterBar, config.keepEncounterBar and 1 or config.UIParentAlpha)

  FadeOutFrame(CompactRaidFrameContainer, fadeOutTime, config.keepPartyRaidFrame, config.keepPartyRaidFrame and 1 or config.UIParentAlpha)
  FadeOutFrame(PartyFrame, fadeOutTime, config.keepPartyRaidFrame, config.keepPartyRaidFrame and 1 or config.UIParentAlpha)
  -- 3.3.5a port: 3.3.5a has no PartyFrame
  if not PartyFrame then
    for i = 1, 4, 1 do
      FadeOutFrame(_G["PartyMemberFrame" .. i], fadeOutTime, config.keepPartyRaidFrame, config.keepPartyRaidFrame and 1 or config.UIParentAlpha)
    end
  end



  -- Non-configurable frames that we just want to hide in case UIParentAlpha is 0.
  for k in pairs(defaultHiddenFrames) do
    -- Using "not not" to convert nil to false.
    local keepFrame = not not config.keepCustomFrames and not not config.customFramesToKeep[k]
    FadeOutFrame(_G[k], fadeOutTime, keepFrame, keepFrame and 1 or config.UIParentAlpha)
  end


  -- Keep frames that are in config.customFramesToKeep but not in defaultHiddenFrames or flagFrames.
  if config.keepCustomFrames then
    for k in pairs(config.customFramesToKeep) do
      -- print(k, _G[k])
      if not defaultHiddenFrames[k] and not flagFrames[k] then

        -- If the frame does not exist yet (e.g. ClassTrainerFrame), try again after a short time.
        if not _G[k] then
          C_Timer.After(0.3, function()
            -- The UI may have been faded back in while we waited. Fading the frame out now would
            -- leave it ignoring parent alpha with no fade-in left to undo it.
            if ludius_UiHideModule.uiHiddenTime == 0 then return end
            FadeOutFrame(_G[k], fadeOutTime, true, 1)
          end)
        else
          -- At the moment we are not supporting custom alphas for kept frames, so we set it to 1.
          FadeOutFrame(_G[k], fadeOutTime, true, 1)
        end
      end
    end
  end

  if Addon.frameShowTimer then LibStub("AceTimer-3.0"):CancelTimer(Addon.frameShowTimer) end

end




-- If enteringCombat we only show the hidden frames (which cannot be shown
-- during combat lockdown). But we skip the SetIgnoreParentAlpha(false).
-- This can be done when the intended ShowUI() is called.
Addon.ShowUI = function(fadeInTime, enteringCombat)

  -- Just to be on the safe side.
  keepDefaultHiddenFramesAsParent = {}

  ludius_UiHideModule.addonsHiddenStatus[folderName] = false

  -- Only do something once per closing.
  if ludius_UiHideModule.uiHiddenTime == 0 then return end

  -- print("ShowUI", folderName, fadeInTime, enteringCombat)

  -- Remembered before currentConfig is cleared, because the custom frames that were kept during
  -- the fade-out have to be faded back in below.
  local hiddenConfig = currentConfig

  if not enteringCombat then
    ludius_UiHideModule.uiHiddenTime = 0
    currentConfig = nil
  end

  FadeInFrame(FramerateLabel, fadeInTime, enteringCombat)
  FadeInFrame(FramerateText, fadeInTime, enteringCombat)


  FadeInFrame(CompactRaidFrameContainer, fadeInTime, enteringCombat)
  FadeInFrame(PartyFrame, fadeInTime, enteringCombat)
  -- 3.3.5a port
  if not PartyFrame then
    for i = 1, 4, 1 do
      FadeInFrame(_G["PartyMemberFrame" .. i], fadeInTime, enteringCombat)
    end
  end


  for k in pairs(defaultHiddenFrames) do
    FadeInFrame(_G[k], fadeInTime, enteringCombat)
  end


  -- The counterpart of the customFramesToKeep loop in HideUI(). Without it, the frames kept during
  -- the fade-out hold on to the SetIgnoreParentAlpha(true) that made them stay visible, which makes
  -- them immune to every later fade. We do this regardless of keepCustomFrames, because the setting
  -- may have been switched off since the fade-out, and a frame we never touched is skipped by
  -- FadeInFrame() anyway.
  if hiddenConfig and hiddenConfig.customFramesToKeep then
    for k in pairs(hiddenConfig.customFramesToKeep) do
      if not defaultHiddenFrames[k] and not flagFrames[k] then
        FadeInFrame(_G[k], fadeInTime, enteringCombat)
      end
    end
  end


  -- Fade in the (possibly only partially) faded status bar.
  -- Retail.
  FadeInFrame(StatusTrackingBarManager, fadeInTime, enteringCombat)
  FadeInFrame(BT4BarStatus, fadeInTime, enteringCombat)
  -- Classic
  FadeInFrame(MainMenuExpBar, fadeInTime, enteringCombat)
  FadeInFrame(ReputationWatchBar, fadeInTime, enteringCombat)
  -- GW2 UI
  FadeInFrame(GwExperienceFrame, fadeInTime, enteringCombat)


  FadeInFrame(CovenantRenownToast, fadeInTime, enteringCombat)

  FadeInFrame(MinimapCluster, fadeInTime, enteringCombat)
  FadeInFrame(Minimap, fadeInTime, enteringCombat)

  hideGameTooltip = false
  FadeInFrame(GameTooltip, fadeInTime, enteringCombat)
  -- 3.3.5a port
  local shoppingTooltip1, shoppingTooltip2, shoppingTooltip3 = unpack(GameTooltip.shoppingTooltips)
  FadeInFrame(shoppingTooltip1, fadeInTime, enteringCombat)
  FadeInFrame(shoppingTooltip2, fadeInTime, enteringCombat)
  FadeInFrame(shoppingTooltip3, fadeInTime, enteringCombat)

  FadeInFrame(AceGUITooltip, fadeInTime, enteringCombat)
  FadeInFrame(AceConfigDialogTooltip, fadeInTime, enteringCombat)
  -- 3.3.5a port
  FadeInFrame(DynamicCamAceGUITooltip, fadeInTime, enteringCombat)
  FadeInFrame(DynamicCamAceConfigDialogTooltip, fadeInTime, enteringCombat)


  for i = 1, 12, 1 do
    if _G["ChatFrame" .. i] then
      FadeInFrame(_G["ChatFrame" .. i], fadeInTime, enteringCombat)
      FadeInFrame(_G["ChatFrame" .. i .. "Tab"], fadeInTime, enteringCombat)
      FadeInFrame(_G["ChatFrame" .. i .. "EditBox"], fadeInTime, enteringCombat)
    end

    if _G["GwChatContainer" .. i] then
      FadeInFrame(_G["GwChatContainer" .. i], fadeInTime, enteringCombat)
    end
  end


  FadeInFrame(EncounterBar, fadeInTime, enteringCombat)


  -- Cancel timers that may still be in progress.
  if Addon.frameShowTimer then LibStub("AceTimer-3.0"):CancelTimer(Addon.frameShowTimer) end

  if not enteringCombat then
    -- Reset the IgnoreParentAlpha after the UI fade-in is finished.
    Addon.frameShowTimer = LibStub("AceTimer-3.0"):ScheduleTimer(function()
      AlertFramesResetIgnoreParentAlpha()
      KeepBlizzardWindows335(false) -- 3.3.5a port
    end, fadeInTime)
  end

end



-- If party/raid members join/leave while the UI is faded, we prevent the frames from being shown again.
-- This code is similar to the respective part of HideUI(), see comments there.

-- We have to do the OnShow hook, because the GROUP_ROSTER_UPDATE event comes too late.
for i = 1, 4, 1 do
  if _G["PartyMemberFrame" .. i] then
    _G["PartyMemberFrame" .. i]:HookScript("OnShow", function()
      if not currentConfig or ludius_UiHideModule.uiHiddenTime == 0 then return end
      FadeOutFrame(_G["PartyMemberFrame" .. i .. "NotPresentIcon"], 0, true, currentConfig.keepPartyRaidFrame and 1 or currentConfig.UIParentAlpha)
      FadeOutFrame(_G["PartyMemberFrame" .. i], 0, currentConfig.keepPartyRaidFrame, currentConfig.keepPartyRaidFrame and 1 or currentConfig.UIParentAlpha)
    end)
  end
end



-- The CompactRaidFrameContainer frame gets shown every time the raid roster changes.
-- While the UI is hidden, we have to hide it again.
-- 3.3.5a port: 3.3.5a has no CompactRaidFrameContainer
if CompactRaidFrameContainer then
  CompactRaidFrameContainer:HookScript("OnShow", function()
    if not currentConfig or ludius_UiHideModule.uiHiddenTime == 0 then return end
    if currentConfig.keepPartyRaidFrame == false then
      FadeOutFrame(CompactRaidFrameContainer, 0, false, currentConfig.UIParentAlpha)
    end
  end)
end

