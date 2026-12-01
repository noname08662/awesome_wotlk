setfenv(1, select(2, ...).env) -- 3.3.5a port: private environment, see Compat.lua
-------------------------------------------------------------------------------
-- DynamicCam on 3.3.5a: ElvUI's skin on DynamicCam's options.
-------------------------------------------------------------------------------

local folderName, Addon = ...
local globals = Addon.globals

local AceGUI = LibStub("AceGUI-3.0")
local AceConfigDialog, AceConfigDialogMinor = LibStub("AceConfigDialog-3.0")

local RegisterAsWidget, RegisterAsContainer = AceGUI.RegisterAsWidget, AceGUI.RegisterAsContainer

local function Ignore(_, widget) return widget end


local SkinWidget, SkinContainer

local function GetSkins()
  local engine = globals.ElvUI
  local E = type(engine) == "table" and engine[1]
  if type(E) ~= "table" or type(E.GetModule) ~= "function" then return end
  local S = E:GetModule("Skins", true)
  if type(S) == "table" and S.Initialized then return S, E end
end

local function AceSkinOn(E)
  local skins = type(E.private) == "table" and E.private.skins
  if type(skins) ~= "table" then return false end
  if skins.ace3Enable ~= nil then return skins.ace3Enable and true or false end
  return type(skins.ace3) == "table" and skins.ace3.enable and true or false
end

local dummyHooked
local function UpvalueReady(S)
  local LibStub = globals.LibStub
  local shared = type(LibStub) == "table" and LibStub("AceGUI-3.0", true)
  if shared then
    return shared.RegisterAsWidget == S.Ace3_RegisterAsWidget and shared.RegisterAsContainer == S.Ace3_RegisterAsContainer
  end
  if not dummyHooked then
    dummyHooked = true
    S:HookAce3({RegisterAsWidget = Ignore, RegisterAsContainer = Ignore}, 1)
  end
  return true
end

local function FindSkins()
  local S = GetSkins()
  if not S then return end

  if type(S.Ace3_MetaIndex) == "function" then
    -- ElvUI 7
    local wrapped = {}
    S.Ace3_MetaIndex(wrapped, "RegisterAsWidget", Ignore)
    S.Ace3_MetaIndex(wrapped, "RegisterAsContainer", Ignore)
    SkinWidget, SkinContainer = wrapped.RegisterAsWidget, wrapped.RegisterAsContainer
  elseif type(S.Ace3_RegisterAsWidget) == "function" and type(S.Ace3_RegisterAsContainer) == "function" and type(S.HookAce3) == "function" then
    -- ElvUI 6
    SkinWidget = function(lib, widget)
      if UpvalueReady(S) then return S.Ace3_RegisterAsWidget(lib, widget) end
    end
    SkinContainer = function(lib, widget)
      if UpvalueReady(S) then return S.Ace3_RegisterAsContainer(lib, widget) end
    end
  else
    SkinWidget, SkinContainer = Ignore, Ignore
  end

  if type(S.Ace3_SkinTooltip) == "function" then
    xpcall(S.Ace3_SkinTooltip, geterrorhandler(), S, AceConfigDialog, AceConfigDialogMinor)
  end
end


-------------------------------------------------------------------------------
-- DynamicCam's own frames
-------------------------------------------------------------------------------

local Skin = {}
Addon.Skin = Skin

-- ElvUI's E and S while its Ace3 skin is to be applied.
local function Ready()
  local S, E = GetSkins()
  if S and AceSkinOn(E) then return E, S end
end
Addon.ElvUISkinReady = Ready -- Options/ControlFactories.lua: reset button image

local done = setmetatable({}, {__mode = "k"})
local pending = setmetatable({}, {__mode = "k"})
local function When(key, showFrame, apply)
  if done[key] then return end
  local E, S = Ready()
  if E then
    done[key], pending[key] = true, nil
    xpcall(apply, geterrorhandler(), E, S)
  elseif not pending[key] then
    pending[key] = true
    showFrame:HookScript("OnShow", function() When(key, showFrame, apply) end)
  end
end

local function Backing(E, texture, frame)
  local function Color()
    local c = E.media.backdropcolor
    texture:SetTexture(c[1], c[2], c[3], 1)
  end
  texture:SetInside(frame)
  Color()
  frame:HookScript("OnShow", Color)
end

function Skin.Window(f, backing)
  When(f, f, function(E, S)
    f.Bg:SetBackdrop(nil)
    f.NineSlice:SetBackdrop(nil)
    f:SetTemplate("Transparent")
    S:HandleCloseButton(f.CloseButton, f)
    Backing(E, backing, f)
  end)
end

function Skin.Backing(texture, frame)
  When(texture, frame, function(E) Backing(E, texture, frame) end)
end

function Skin.Buttons(...)
  for i = 1, select("#", ...) do
    local button = select(i, ...)
    When(button, button, function(_, S)
      S:HandleButton(button)
      button:HookScript("OnEnter", function(self)
        if self.dcActive == false then S.SetOriginalBackdrop(self) end
      end)
    end)
  end
end

function Skin.CheckBox(checkbox)
  When(checkbox, checkbox, function(_, S) S:HandleCheckBox(checkbox) end)
end

function Skin.Slider(slider)
  When(slider, slider, function(_, S) S:HandleSliderFrame(slider) end)
end

function Skin.ScrollBar(scrollFrame)
  When(scrollFrame, scrollFrame, function(_, S) S:HandleScrollBar(globals[scrollFrame:GetName() .. "ScrollBar"]) end)
end

function Skin.Box(box, scrollFrame)
  When(box, box, function(_, S)
    box:SetTemplate("Transparent")
    if scrollFrame then S:HandleScrollBar(globals[scrollFrame:GetName() .. "ScrollBar"]) end
  end)
end

local WHITE, GREY = {1, 1, 1}, {0.5, 0.5, 0.5}
local function Tint(c, ...)
  for i = 1, select("#", ...) do select(i, ...):SetVertexColor(c[1], c[2], c[3]) end
end

function Skin.ExpandButton(button)
  When(button, button, function(E, S)
    local normal = button:GetNormalTexture()
    local path = normal and normal:GetTexture()
    local state = type(path) == "string" and path:find("MinusButton", 1, true) and "-" or "+"
    button:SetNormalTexture(E.Media.Textures.Plus)
    button:SetPushedTexture(E.Media.Textures.Plus)
    button:SetDisabledTexture(E.Media.Textures.Plus)
    S:HandleCollapseExpandButton(button, state)
    local function Lit(lit)
      Tint(lit and E.media.rgbvaluecolor or WHITE, button:GetNormalTexture(), button:GetPushedTexture())
    end
    button:HookScript("OnEnter", function() Lit(true) end)
    button:HookScript("OnLeave", function() Lit(false) end)
    button:HookScript("OnHide", function() Lit(false) end)   -- a row recycled under the mouse
  end)
end

local ARROW_SIZE = 14
function Skin.ArrowButton(button, direction, showFrame)
  When(button, showFrame or button, function(E)
    local locked, lit = false, false
    local function Color()
      Tint(locked and GREY or (lit and E.media.rgbvaluecolor or WHITE), button:GetNormalTexture(),
           button:GetPushedTexture())
    end
    button:SetNormalTexture(E.Media.Textures.ArrowUp)
    button:SetPushedTexture(E.Media.Textures.ArrowUp)
    for _, texture in ipairs({button:GetNormalTexture(), button:GetPushedTexture()}) do
      if direction == "down" then texture:SetTexCoord(0, 1, 1, 0) else texture:SetTexCoord(0, 1, 0, 1) end
      texture:ClearAllPoints()
      texture:SetSize(ARROW_SIZE, ARROW_SIZE)
      texture:SetPoint("CENTER")
    end
    button:GetHighlightTexture():SetTexture(nil)
    button.dcSetLocked = function(isLocked)
      locked = isLocked and true or false
      Color()
    end
    button:HookScript("OnEnter", function() lit = true Color() end)
    button:HookScript("OnLeave", function() lit = false Color() end)
    button.dcSetLocked(InCombatLockdown())
  end)
end


local OwnWidget = {}

local function OnBackdrop(owner, ...)
  if not owner.backdrop then return end
  for i = 1, select("#", ...) do
    local texture = select(i, ...)
    if texture then
      texture:SetParent(owner.backdrop)
      texture:SetDrawLayer("OVERLAY")
    end
  end
end

function OwnWidget.Icon(widget, _, S)
  local frame = widget.frame
  frame:CreateBackdrop()
  frame.backdrop:SetOutside(widget.image)
  OnBackdrop(frame, widget.image)
  frame:HookScript("OnEnter", S.SetModifiedBackdrop)
  frame:HookScript("OnLeave", S.SetOriginalBackdrop)
end

function OwnWidget.DynamicCam_ZoomBasedControl(widget, E, S)
  local checkbox, editBtn = widget.checkbox, widget.editBtn
  S:HandleCheckBox(checkbox, true)

  checkbox:HookScript("OnClick", function(self)
    if not editBtn then return end
    if not self:GetChecked() then
      editBtn:SetAlpha(0.5)
      editBtn:Disable()
      return
    end
    editBtn:SetAlpha(1)
    editBtn:Enable()
  end)

  editBtn:ClearAllPoints()
  editBtn:SetPoint("LEFT", checkbox, "RIGHT", 0, 0)
  editBtn:CreateBackdrop("Transparent", true)
  editBtn.backdrop:SetInside(nil, 4, 4)
  OnBackdrop(checkbox, checkbox:GetCheckedTexture(), checkbox:GetDisabledCheckedTexture(),
             checkbox:GetDisabledTexture())

  for _, key in ipairs({"noHighlightNormalCoords", "noHighlightPressedCoords", "highlightNormalCoords",
                        "highlightPressedCoords", "disabledCoords"}) do
    widget[key] = E.TexCoords
  end

  for _, texture in ipairs({widget.editIcon, widget.editPushed, widget.editDisabled}) do
    texture:SetTexture("Interface\\AddOns\\" .. folderName .. "\\Ui\\Textures\\ElvUIGear.tga")
    texture:SetTexCoord(unpack(E.TexCoords))
  end
  widget.editHighlight:SetTexture(nil)
  Tint(GREY, widget.editDisabled)

  OnBackdrop(editBtn, widget.editIcon, widget.editPushed, widget.editDisabled)
  for _, texture in ipairs({widget.editIcon, widget.editPushed, widget.editHighlight, widget.editDisabled}) do
    texture:ClearAllPoints()
    texture:SetAllPoints(editBtn.backdrop)
  end

  local lit = false
  local function Color()
    Tint((lit or widget.isEditorOpen) and E.media.rgbvaluecolor or WHITE, widget.editIcon, widget.editPushed)
  end
  hooksecurefunc(widget.editIcon, "SetTexCoord", Color)
  editBtn:HookScript("OnEnter", function() lit = true Color() end)
  editBtn:HookScript("OnLeave", function() lit = false Color() end)
  editBtn:HookScript("OnHide", function() lit = false Color() end)
  editBtn:HookScript("OnEnter", S.SetModifiedBackdrop)
  editBtn:HookScript("OnLeave", S.SetOriginalBackdrop)
  Color()

  checkbox:GetScript("OnClick")(checkbox)
  hooksecurefunc(checkbox, "SetAlpha", function(self)
    checkbox:GetScript("OnClick")(checkbox)
  end)
end

local function SkinOwnWidget(widget)
  local skin = OwnWidget[widget.type]
  if not skin then return end
  local E, S = Ready()
  if E then skin(widget, E, S) end
end


function AceGUI:RegisterAsWidget(widget)
  if not SkinWidget then FindSkins() end
  if SkinWidget then xpcall(SkinWidget, geterrorhandler(), self, widget) end
  local registered = RegisterAsWidget(self, widget)
  xpcall(SkinOwnWidget, geterrorhandler(), widget)
  return registered
end

function AceGUI:RegisterAsContainer(widget)
  if not SkinContainer then FindSkins() end
  if SkinContainer then xpcall(SkinContainer, geterrorhandler(), self, widget) end
  return RegisterAsContainer(self, widget)
end