-------------------------------------------------------------------------------
-- DynamicCam on 3.3.5a: the private environment.
--
-- DynamicCam is written for the retail and classic clients. On 3.3.5a every
-- file of the addon, the bundled libraries included, runs in an environment of
-- its own instead of the global one. Each file starts with
--
--   setfenv(1, select(2, ...).env)
--
-- and this file, which the TOC loads first, builds that environment.
--
-- Reads look in the environment first and then in the global table, so the
-- retail API filled in below is visible to DynamicCam and nobody else. Writes
-- still go to the global table (DynamicCam, DynamicCamDB, slash commands,
-- frame names...), except for the few names seeded here, which stay private.
--
-- The most important of those is LibStub. The bundled libraries register in a
-- LibStub of their own, so they never replace another addon's copy of a
-- library, nor get replaced by one. Every 3.3.5a addon ships its own patched
-- Ace3 at the same minor versions, and with equal minors the first addon to
-- load wins, which would have been DynamicCam for most of them. Installing
-- DynamicCam now leaves the libraries of every other addon exactly as they
-- were.
-------------------------------------------------------------------------------

local _, Addon = ...

local env = setmetatable({}, {__index = _G, __newindex = _G})
Addon.env = env
Addon.globals = _G

rawset(env, "_G", env)
rawset(env, "LibStub", false)
rawset(env, "AceGUIEditBoxInsertLink", false)
rawset(env, "AceGUIMultiLineEditBoxInsertLink", false)


-------------------------------------------------------------------------------
-- Retail API the bundled libraries need.
-------------------------------------------------------------------------------

-- Retail's xpcall passes extra arguments on to the function
local nativeXpcall = xpcall
local xpcall = nativeXpcall
if select(2, nativeXpcall(function(arg) return arg end, function() end, true)) ~= true then
  xpcall = function(func, errorHandler, ...)
    local numArgs = select("#", ...)
    if numArgs == 0 then
      return nativeXpcall(func, errorHandler)
    end
    local args = {...}
    return nativeXpcall(function() return func(unpack(args, 1, numArgs)) end, errorHandler)
  end
end
rawset(env, "xpcall", xpcall)


local nativeGeterrorhandler = geterrorhandler
local function ReportError(err)
  if select("#", debuglocals(1)) > 0 then -- already inside the engine's error handler
    return nativeGeterrorhandler()(err)
  end
  securecall(error, err, 0)
  return err
end
rawset(env, "geterrorhandler", function() return ReportError end)


local function errorHandler(err)
  return ReportError(err)
end
rawset(env, "securecallfunction", function(func, ...)
  return select(2, xpcall(func, errorHandler, ...))
end)


-- C_Timer.After(seconds, callback)
do
  local pending = {}
  local timerFrame = CreateFrame("Frame")
  timerFrame:Hide()

  local function ByExpiry(a, b)
    if a.ends ~= b.ends then return a.ends < b.ends end
    return a.order < b.order
  end

  local order = 0
  timerFrame:SetScript("OnUpdate", function(self)
    local now = GetTime()

    local due
    for i = #pending, 1, -1 do
      local timer = pending[i]
      if timer.ends <= now then
        due = due or {}
        due[#due + 1] = timer
        tremove(pending, i)
      end
    end
    if #pending == 0 then
      self:Hide()
    end

    if due then
      sort(due, ByExpiry)
      for _, timer in ipairs(due) do
        xpcall(timer.callback, errorHandler)
      end
    end
  end)

  rawset(env, "C_Timer", {
    After = function(seconds, callback)
      order = order + 1
      pending[#pending + 1] = {ends = GetTime() + seconds, order = order, callback = callback}
      timerFrame:Show()
    end,
  })
end


rawset(env, "issecretvalue", function() return false end)
rawset(env, "UnitNameUnmodified", UnitName)
rawset(env, "GetCurrentRegion", function() return nil end)
rawset(env, "GetCurrentRegionName", function() return nil end)

rawset(env, "WOW_PROJECT_MAINLINE", 1)
rawset(env, "WOW_PROJECT_CLASSIC", 2)
rawset(env, "WOW_PROJECT_BURNING_CRUSADE_CLASSIC", 5)
rawset(env, "WOW_PROJECT_WRATH_CLASSIC", 11)
rawset(env, "WOW_PROJECT_ID", 11)



-------------------------------------------------------------------------------
-- Retail API DynamicCam itself needs.
-------------------------------------------------------------------------------

local globals = _G

rawset(env, "SetCVar", function(name, value, ...)
  if value == true then
    value = "1"
  elseif value == false then
    value = "0"
  end
  return globals.SetCVar(name, value, ...)
end)


do
  local function Cast(name, _, text, texture, startTime, endTime, isTradeSkill, castID, notInterruptible)
    if name == nil then return end
    return name, text, texture, startTime, endTime, isTradeSkill, castID, notInterruptible, nil
  end

  local function Channel(name, _, text, texture, startTime, endTime, isTradeSkill, notInterruptible)
    if name == nil then return end
    return name, text, texture, startTime, endTime, isTradeSkill, notInterruptible, nil
  end

  local function Aura(name, _, icon, count, debuffType, duration, expirationTime, source, isStealable, _, spellId)
    if name == nil then return end
    return name, icon, count, debuffType, duration, expirationTime, source, isStealable, nil, spellId
  end

  rawset(env, "UnitCastingInfo", function(unit) return Cast(globals.UnitCastingInfo(unit)) end)
  rawset(env, "UnitChannelInfo", function(unit) return Channel(globals.UnitChannelInfo(unit)) end)
  rawset(env, "UnitBuff", function(...) return Aura(globals.UnitBuff(...)) end)
  rawset(env, "UnitDebuff", function(...) return Aura(globals.UnitDebuff(...)) end)
  rawset(env, "UnitAura", function(...) return Aura(globals.UnitAura(...)) end)
end


-- GetShapeshiftFormID() is the form the player is in
do
  local formOfSpell = {
       [768] = 1,   -- Cat Form
     [33891] = 2,   -- Tree of Life
       [783] = 3,   -- Travel Form
      [1066] = 4,   -- Aquatic Form
      [5487] = 5,   -- Bear Form
      [9634] = 8,   -- Dire Bear Form
      [2645] = 16,  -- Ghost Wolf
      [2457] = 17,  -- Battle Stance
        [71] = 18,  -- Defensive Stance
      [2458] = 19,  -- Berserker Stance
     [47241] = 22,  -- Metamorphosis
     [40120] = 27,  -- Swift Flight Form
     [15473] = 28,  -- Shadowform
     [33943] = 29,  -- Flight Form
      [1784] = 30,  -- Stealth
      [1785] = 30,  -- Stealth (Rank 2)
      [1786] = 30,  -- Stealth (Rank 3)
      [1787] = 30,  -- Stealth (Rank 4)
     [24858] = 31,  -- Moonkin Form
  }

  local formOfName

  rawset(env, "GetShapeshiftFormID", function()
    local index = GetShapeshiftForm()
    if index and index > 0 then
      if not formOfName then
        formOfName = {}
        for spellId, form in pairs(formOfSpell) do
          local name = GetSpellInfo(spellId)
          if name then formOfName[name] = form end
        end
      end
      local _, name = GetShapeshiftFormInfo(index)
      if name and formOfName[name] then return formOfName[name] end
    end

    for i = 1, 40 do
      local name, _, _, _, _, _, _, _, _, _, spellId = globals.UnitBuff("player", i)
      if not name then return nil end
      if formOfSpell[spellId] then return formOfSpell[spellId] end
    end
  end)
end


-- IsEncounterInProgress() is true from a boss encounter's ENCOUNTER_START to its ENCOUNTER_END
rawset(env, "IsEncounterInProgress", function()
  for i = 1, 4 do
    if UnitExists("boss" .. i) then return true end
  end
  return false
end)


do
  local function ActiveQuests(...)
    local quests = {}
    for i = 1, select("#", ...), 4 do
      local title, questLevel, isTrivial, isComplete = select(i, ...)
      quests[#quests + 1] = {
        title = title,
        questLevel = questLevel,
        isTrivial = isTrivial and true or false,
        isComplete = isComplete and true or false,
      }
    end
    return quests
  end

  rawset(env, "C_GossipInfo", {
    GetNumActiveQuests = function() return GetNumGossipActiveQuests() end,
    GetActiveQuests = function() return ActiveQuests(GetGossipActiveQuests()) end,
    GetNumAvailableQuests = function() return GetNumGossipAvailableQuests() end,
  })
end


rawset(env, "SettingsPanel", InterfaceOptionsFrame)


-- AceConfigDialog:AddToBlizOptions()
do
  local categories = {}

  local function NewCategory(frame, name)
    local category = {ID = name, name = name, frame = frame}
    return category
  end

  rawset(env, "Settings", {
    RegisterCanvasLayoutCategory = NewCategory,

    RegisterCanvasLayoutSubcategory = function(parentCategory, frame, name)
      local category = NewCategory(frame, name)
      categories[category.ID] = category
      frame.name = name
      frame.parent = parentCategory.name
      InterfaceOptions_AddCategory(frame)
      return category
    end,

    RegisterAddOnCategory = function(category)
      categories[category.ID] = category
      InterfaceOptions_AddCategory(category.frame)
    end,

    GetCategory = function(categoryID)
      return categories[categoryID]
    end,

    -- Also opens the Interface Options, if they are closed.
    OpenToCategory = function(categoryID)
      local category = categories[categoryID]
      InterfaceOptionsFrame_OpenToCategory(category and category.frame or categoryID)
    end,
  })
end


rawset(env, "C_AddOns", {
  IsAddOnLoaded = IsAddOnLoaded,
})


rawset(env, "C_Texture", {
  GetAtlasInfo = function() return nil end,
})


rawset(env, "SOUNDKIT", {
  GS_TITLE_OPTION_EXIT = "gsTitleOptionExit",
  IG_MAINMENU_OPTION_CHECKBOX_ON = "igMainMenuOptionCheckBoxOn",
  IG_MAINMENU_OPTION_CHECKBOX_OFF = "igMainMenuOptionCheckBoxOff",
})


-- The situation export and import trees (Options/Widgets.lua, BuildSituationTreeWidget)
local BuildScrollBoxList
do
  local Node = {}
  Node.__index = Node

  local function NewNode(provider, parent, data)
    return setmetatable({provider = provider, parent = parent, data = data, nodes = {}, collapsed = false,
                         depth = parent and parent.depth + 1 or 0}, Node)
  end
  function Node:Insert(data)
    local node = NewNode(self.provider, self, data)
    self.nodes[#self.nodes + 1] = node
    self.provider:Changed()
    return node
  end
  function Node:GetNodes() return self.nodes end
  function Node:GetData() return self.data end
  function Node:GetDepth() return self.depth end
  function Node:IsCollapsed() return self.collapsed end
  function Node:SetCollapsed(collapsed)
    self.collapsed = collapsed and true or false
    self.provider:Changed()
  end
  function Node:ToggleCollapsed() self:SetCollapsed(not self.collapsed) end

  local Provider = {}
  Provider.__index = Provider
  function Provider:Insert(data) return self.root:Insert(data) end
  function Provider:GetChildrenNodes() return self.root.nodes end
  function Provider:Changed() if self.onChanged then self.onChanged() end end
  function Provider:ForEach(func, excludeCollapsed)
    local function walk(node)
      for _, child in ipairs(node.nodes) do
        func(child)
        if not (excludeCollapsed and child.collapsed) then walk(child) end
      end
    end
    walk(self.root)
  end

  rawset(env, "CreateTreeDataProvider", function()
    local provider = setmetatable({}, Provider)
    provider.root = NewNode(provider, nil, nil)
    return provider
  end)
  rawset(env, "TreeDataProviderConstants", {IncludeCollapsed = false, ExcludeCollapsed = true})

  local View = {}
  View.__index = View
  function View:SetElementExtentCalculator(func) self.extent = func end
  function View:SetElementInitializer(frameType, func) self.frameType, self.initializer = frameType, func end
  rawset(env, "CreateScrollBoxListTreeListView", function(indent)
    return setmetatable({indent = indent or 0}, View)
  end)

  local function GetElementData(frame) return frame.dcNode end

  local function Layout(box)
    local view, provider = box.dcView, box.dcProvider
    if not view or not provider then return end
    local child = box.dcChild
    local kept = {}
    local y, index, order = 0, 0, {}

    provider:ForEach(function(node)
      index = index + 1
      local frame = box.dcBound[node]
      local fresh = not frame
      if fresh then
        frame = table.remove(box.dcPool) or CreateFrame(view.frameType or "Frame", nil, child)
        frame.GetElementData = GetElementData
        frame.dcNode = node
      end
      kept[node] = frame
      local height = view.extent and view.extent(index, node) or 20
      frame:ClearAllPoints()
      frame:SetPoint("TOPLEFT", child, "TOPLEFT", view.indent * (node.depth - 1), -y)
      frame:SetPoint("RIGHT", child, "RIGHT")
      frame:SetHeight(height)
      frame:Show()
      if fresh and view.initializer then view.initializer(frame, node) end
      order[#order + 1] = frame
      y = y + height
    end, true)

    for i = #box.dcOrder, 1, -1 do
      local frame = box.dcOrder[i]
      if frame.dcNode and not kept[frame.dcNode] then
        frame:Hide()
        frame.dcNode = nil
        box.dcPool[#box.dcPool + 1] = frame
      end
    end
    box.dcBound, box.dcOrder = kept, order
    child:SetHeight(math.max(y, 1))
  end

  local function SetDataProvider(box, provider)
    if box.dcProvider and box.dcProvider ~= provider then box.dcProvider.onChanged = nil end
    -- A new provider: every row is set up again, from the top, on the frames in the order they had.
    for i = #box.dcOrder, 1, -1 do
      local frame = box.dcOrder[i]
      frame:Hide()
      frame.dcNode = nil
      box.dcPool[#box.dcPool + 1] = frame
    end
    box.dcBound, box.dcOrder = {}, {}
    box.dcProvider = provider
    provider.onChanged = function() Layout(box) end
    box.dcScroll:SetVerticalScroll(0)
    Layout(box)
  end

  local function ForEachFrame(box, func)
    for _, frame in ipairs(box.dcOrder) do func(frame) end
  end

  local scrollCount = 0
  BuildScrollBoxList = function(box)
    scrollCount = scrollCount + 1
    local scroll = CreateFrame("ScrollFrame", "DynamicCamTreeScrollFrame" .. scrollCount, box, "UIPanelScrollFrameTemplate")
    scroll:SetAllPoints(box)
    local child = CreateFrame("Frame", nil, scroll)
    child:SetHeight(1)
    scroll:SetScrollChild(child)
    scroll:SetScript("OnSizeChanged", function(_, width) child:SetWidth(width) end)
    box.dcScroll, box.dcChild = scroll, child
    box.dcBound, box.dcPool, box.dcOrder = {}, {}, {}
    box.SetDataProvider, box.ForEachFrame = SetDataProvider, ForEachFrame
  end

  rawset(env, "ScrollUtil", {
    InitScrollBoxListWithScrollBar = function(box, scrollBar, view)
      box.dcView = view
      local bar = _G[box.dcScroll:GetName() .. "ScrollBar"]
      bar:ClearAllPoints()
      bar:SetPoint("TOP", scrollBar, "TOP", 0, -16)
      bar:SetPoint("BOTTOM", scrollBar, "BOTTOM", 0, 16)
      Addon.Skin.ScrollBar(box.dcScroll) -- ElvUI's skin, see Skins/ElvUI.lua
      Layout(box)
    end,
    AddManagedScrollBarVisibilityBehavior = function(box)
      box.dcScroll.scrollBarHideable = true
      ScrollFrame_OnScrollRangeChanged(box.dcScroll)
    end,
  })
end


do
  local templates = {}

  templates.WowScrollBoxList = BuildScrollBoxList
  function templates.MinimalScrollBar(frame)
    frame:SetWidth(16)
  end

  function templates.TooltipBackdropTemplate(frame)
    frame:SetBackdrop({
      bgFile = "Interface\\Tooltips\\UI-Tooltip-Background",
      edgeFile = "Interface\\Tooltips\\UI-Tooltip-Border",
      tile = true, tileSize = 16, edgeSize = 16,
      insets = {left = 5, right = 5, top = 5, bottom = 5},
    })
    frame:SetBackdropColor(TOOLTIP_DEFAULT_BACKGROUND_COLOR.r, TOOLTIP_DEFAULT_BACKGROUND_COLOR.g, TOOLTIP_DEFAULT_BACKGROUND_COLOR.b)
    frame:SetBackdropBorderColor(TOOLTIP_DEFAULT_COLOR.r, TOOLTIP_DEFAULT_COLOR.g, TOOLTIP_DEFAULT_COLOR.b)
  end

  function templates.MinimalSliderTemplate(slider)
    slider:SetOrientation("HORIZONTAL")
    slider:SetHeight(17)
    slider:EnableMouse(true)
    slider:SetBackdrop({
      bgFile = "Interface\\Buttons\\UI-SliderBar-Background",
      edgeFile = "Interface\\Buttons\\UI-SliderBar-Border",
      tile = true, tileSize = 8, edgeSize = 8,
      insets = {left = 3, right = 3, top = 6, bottom = 6},
    })
    slider:SetThumbTexture("Interface\\Buttons\\UI-SliderBar-Button-Horizontal")
  end

  function templates.InputBoxScriptTemplate(editBox)
    editBox:EnableMouse(true)
    editBox:SetScript("OnEscapePressed", EditBox_ClearFocus)
    editBox:SetScript("OnEditFocusLost", EditBox_ClearHighlight)
    editBox:SetScript("OnEditFocusGained", EditBox_HighlightText)
  end

  function templates.FlatPanelBackgroundTemplate(frame)
    frame:SetBackdrop({
      bgFile = "Interface\\DialogFrame\\UI-DialogBox-Background-Dark",
      tile = true, tileSize = 32,
    })
  end
  function templates.NineSlicePanelTemplate(frame)
    frame:SetAllPoints(frame:GetParent())
    frame:SetBackdrop({
      edgeFile = "Interface\\DialogFrame\\UI-DialogBox-Border",
      edgeSize = 32,
    })
  end

  rawset(env, "NineSliceUtil", {ApplyLayoutByName = function() end})

  rawset(env, "CreateFrame", function(frameType, name, parent, template, ...)
    if frameType == "EventFrame" then frameType = "Frame" end
    local builders
    if template then
      local others = {}
      for inherit in template:gmatch("[^,%s]+") do
        if templates[inherit] then
          builders = builders or {}
          builders[#builders + 1] = templates[inherit]
        else
          others[#others + 1] = inherit
        end
      end
      if builders then
        template = #others > 0 and table.concat(others, ", ") or nil
      end
    end

    local frame = globals.CreateFrame(frameType, name, parent, template, ...)
    if builders then
      for _, Build in ipairs(builders) do
        Build(frame)
      end
    end
    return frame
  end)
end


do
  local LINE_TEXTURE = "Interface\\AddOns\\DynamicCam\\Ui\\Textures\\Line"
  local LENGTH_FACTOR = 128 / 126   -- the whole texture over its inner part, along the line
  local WIDTH_FACTOR = 8 / 6        -- and across it

  local function Redraw(line)
    if not line.lineStartTo or not line.lineEndX then return end
    local sx, sy, ex, ey = line.lineStartX, line.lineStartY, line.lineEndX, line.lineEndY
    local dx, dy = ex - sx, ey - sy
    local length = math.sqrt(dx * dx + dy * dy)
    line:ClearAllPoints()
    if length == 0 then
      line:SetPoint("BOTTOMLEFT", line.lineStartTo, line.lineStartPoint, sx, sy)
      line:SetPoint("TOPRIGHT", line.lineStartTo, line.lineStartPoint, sx, sy)
      return
    end

    local ax, ay = dx / length, dy / length   -- along the line; across it is (-ay, ax)
    local l, t = length * LENGTH_FACTOR, line.lineThickness * WIDTH_FACTOR
    local hx = (l * math.abs(ax) + t * math.abs(ay)) / 2
    local hy = (l * math.abs(ay) + t * math.abs(ax)) / 2
    local function U(qx, qy) return 0.5 + (qx * ax + qy * ay) / l end
    local function V(qx, qy) return 0.5 - (qy * ax - qx * ay) / t end
    line:SetTexCoord(U(-hx, hy), V(-hx, hy), U(-hx, -hy), V(-hx, -hy),
                     U(hx, hy), V(hx, hy), U(hx, -hy), V(hx, -hy))
    local cx, cy = (sx + ex) / 2, (sy + ey) / 2
    line:SetPoint("BOTTOMLEFT", line.lineStartTo, line.lineStartPoint, cx - hx, cy - hy)
    line:SetPoint("TOPRIGHT", line.lineStartTo, line.lineStartPoint, cx + hx, cy + hy)
  end

  local function SetThickness(line, thickness)
    line.lineThickness = thickness
    Redraw(line)
  end

  local function SetColorTexture(line, r, g, b, a)
    line:SetVertexColor(r, g, b, a or 1)
  end

  local function SetStartPoint(line, relativePoint, relativeTo, x, y)
    line.lineStartPoint, line.lineStartTo, line.lineStartX, line.lineStartY = relativePoint, relativeTo, x or 0, y or 0
    Redraw(line)
  end

  -- The end is drawn from the start's anchor: every caller passes the same one for both
  local function SetEndPoint(line, _, _, x, y)
    line.lineEndX, line.lineEndY = x or 0, y or 0
    Redraw(line)
  end

  rawset(env, "CreateLine", function(parent, name, layer, ...)
    local line = parent:CreateTexture(name, layer, ...)
    line:SetTexture(LINE_TEXTURE)
    line.lineThickness = 1
    line.SetThickness, line.SetColorTexture = SetThickness, SetColorTexture
    line.SetStartPoint, line.SetEndPoint = SetStartPoint, SetEndPoint
    return line
  end)
end


local colorMethods = {
  GetRGB = function(self) return self.r, self.g, self.b end,
  GetRGBA = function(self) return self.r, self.g, self.b, self.a or 1 end,
}
local function Color(source)
  return setmetatable({GetRGB = colorMethods.GetRGB, GetRGBA = colorMethods.GetRGBA}, {__index = source})
end
rawset(env, "NORMAL_FONT_COLOR", Color(NORMAL_FONT_COLOR))
rawset(env, "GRAY_FONT_COLOR", Color(GRAY_FONT_COLOR))
rawset(env, "LIGHTERGRAY_FONT_COLOR", Color({r = 0.75, g = 0.75, b = 0.75}))
rawset(env, "DISABLED_FONT_COLOR", Color(GRAY_FONT_COLOR))
