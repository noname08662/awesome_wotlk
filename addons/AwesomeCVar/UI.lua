local addonName, ACVar = ...
local L = ACVar.L
local CONSTANTS = ACVar.CONSTANTS
local CVARS = ACVar.CVARS
local CATEGORY_ORDER = ACVar.CATEGORY_ORDER

local _G = _G
local ipairs = ipairs
local abs = math.abs
local max = math.max
local min = math.min
local floor = math.floor
local concat = table.concat
local huge = math.huge
local pairs = pairs
local tinsert = table.insert
local tremove = table.remove
local tostring = tostring
local format = string.format
local gmatch = string.gmatch
local gsub = string.gsub
local unpack = unpack
local band = bit.band
local bor = bit.bor
local bnot = bit.bnot

local CreateFrame = CreateFrame
local HideUIPanel = HideUIPanel
local PlaySound = PlaySound
local UIParent = UIParent
local UIDropDownMenu_SetSelectedValue = UIDropDownMenu_SetSelectedValue
local UIDropDownMenu_SetText = UIDropDownMenu_SetText
local UIDropDownMenu_Initialize = UIDropDownMenu_Initialize
local UIDropDownMenu_CreateInfo = UIDropDownMenu_CreateInfo
local UIDropDownMenu_AddButton = UIDropDownMenu_AddButton
local CloseDropDownMenus = CloseDropDownMenus
local PanelTemplates_SetTab = PanelTemplates_SetTab
local PanelTemplates_SetNumTabs = PanelTemplates_SetNumTabs

local RESET_TEXT_PADDING = 14
local RESET_MIN_WIDTH = 100

local SECTION_ARROW = "Interface\\ChatFrame\\ChatFrameExpandArrow"
local SECTION_ARROW_SIZE = 14

local function getFrameName(prefix, suffix)
    return addonName.."_"..prefix..(suffix or "")
end

local function createButton(parent, name, text, width, height, template)
    local button = CreateFrame("Button", name, parent, template or "UIPanelButtonTemplate")
    button:SetWidth(width or CONSTANTS.FRAME.BUTTON_WIDTH)
    button:SetHeight(height or CONSTANTS.FRAME.BUTTON_HEIGHT)
    button:SetText(text)
    local fontString = button:GetFontString()
    if fontString and fontString:GetWidth() > ((width or CONSTANTS.FRAME.BUTTON_WIDTH) - 16) then
        fontString:ClearAllPoints()
        fontString:SetPoint("LEFT", button, "LEFT", 8, 0)
        fontString:SetPoint("RIGHT", button, "RIGHT", -8, 0)
    end
    return button
end

-- One small colored line under a card's description
local function createNoteLine(control, anchor, width, color, message)
    local line = control:CreateFontString(nil, "ARTWORK", "GameFontHighlightSmall")
    line:SetPoint("TOPLEFT", anchor, "BOTTOMLEFT", 0, -4)
    line:SetWidth(width)
    line:SetJustifyH("LEFT")
    line:SetTextColor(unpack(color))
    line:SetText(message)
    return line
end

local function createPopupFrame(name, title, message, width, height)
    local frame = CreateFrame("Frame", name, UIParent, "DialogBoxFrame")
    frame:SetPoint("CENTER")
    frame:SetWidth(width or CONSTANTS.FRAME.POPUP_WIDTH)
    frame:SetHeight(height or CONSTANTS.FRAME.POPUP_HEIGHT)
    frame:SetFrameStrata("DIALOG")
    frame:SetToplevel(true)
    frame:Hide()
    frame:SetBackdropColor(0, 0, 0, 0.8)

    if _G[name.."Button"] then
        _G[name.."Button"]:Hide()
    end

    local titleText = frame:CreateFontString(nil, "OVERLAY", "GameFontNormalLarge")
    titleText:SetPoint("TOP", 0, -16)
    titleText:SetText(title)

    local messageText = frame:CreateFontString(nil, "OVERLAY", "GameFontNormal")
    messageText:SetPoint("TOP", titleText, "BOTTOM", 0, -10)
    messageText:SetWidth(frame:GetWidth() - 40)
    messageText:SetJustifyH("CENTER")
    messageText:SetText(message)

    -- Grow to fit longer (translated) messages; 55 leaves room for the bottom buttons
    frame:SetHeight(max(frame:GetHeight(), 16 + titleText:GetHeight() + 10 + messageText:GetHeight() + 55))

    return frame
end

local function getValueLabel(cvarDef, value)
    if cvarDef.type == "toggle" then
        return value == cvarDef.max and L.MODE_ENABLED or L.MODE_DISABLED
    elseif cvarDef.type == "mode" then
        for _, mode in ipairs(cvarDef.modes) do
            if mode.value == value then return mode.label end
        end
    elseif cvarDef.type == "dropdown" then
        return cvarDef.options[value]
    elseif cvarDef.type == "flags" then
        local labels = {}
        for _, flag in ipairs(cvarDef.flags) do
            if band(tonumber(value) or 0, flag.value) ~= 0 then labels[#labels + 1] = flag.label end
        end
        if #labels > 1 and #labels == #cvarDef.flags then return L.VALUE_ALL end
        return #labels > 0 and concat(labels, ", ") or L.MODE_DISABLED
    elseif cvarDef.valueLabels and cvarDef.valueLabels[value] then
        return cvarDef.valueLabels[value]
    end
    return tostring(value)
end

-- Steps by UTF-8 character so multibyte labels are never cut mid-character.
local function setTruncatedText(fontString, text, maxWidth)
    fontString:SetText(text)
    if fontString:GetStringWidth() <= maxWidth then return end
    local chars = {}
    for char in gmatch(text,"[%z\1-\127\194-\244][\128-\191]*") do chars[#chars + 1] = char end
    local lo, hi = 0, #chars - 1
    while lo < hi do
        local mid = floor((lo + hi + 1) / 2)
        fontString:SetText(concat(chars, "", 1, mid).."...")
        if fontString:GetStringWidth() <= maxWidth then lo = mid else hi = mid - 1 end
    end
    fontString:SetText((gsub(concat(chars, "", 1, lo), "%s+$", "")).."...")
end

local function fitResetButton(button, maxWidth)
    local fontString = button:GetFontString()
    fontString:ClearAllPoints()
    fontString:SetPoint("CENTER")
    fontString:SetWidth(0)
    local naturalWidth = fontString:GetStringWidth() + 2 * RESET_TEXT_PADDING
    local width = max(RESET_MIN_WIDTH, min(naturalWidth, maxWidth))
    button:SetWidth(width)
    if naturalWidth > width then
        fontString:SetWidth(width - 2 * RESET_TEXT_PADDING)
    end
end

local function createResetButton(control, widgetFrame, cvarDef, x, y)
    local defaultLabel = getValueLabel(cvarDef, cvarDef.default) or tostring(cvarDef.default)
    local button = CreateFrame("Button", getFrameName(cvarDef.name, "ResetButton"), widgetFrame, "UIPanelButtonTemplate")
    button:SetHeight(20)
    button:SetText(format(L.RESET_TO, defaultLabel))
    fitResetButton(button, huge)
    button:SetPoint("TOPRIGHT", control, x, y)
    button:Disable()
    button:SetScript("OnClick", function()
        ACVar:SetCVarValue(cvarDef.name, cvarDef.default)
        ACVar:PrintCVarChange(cvarDef.name, cvarDef.default,
            (cvarDef.type == "mode" or cvarDef.type == "flags"
                or (cvarDef.valueLabels and cvarDef.valueLabels[cvarDef.default])) and defaultLabel or nil)
        ACVar:UpdateUIForCVar(cvarDef)
        PlaySound("igMainMenuOptionFaerTab")
    end)
    return button
end

function ACVar:UpdateResetButtonState(cvarDef, currentValue)
    local resetButton = _G[getFrameName(cvarDef.name, "ResetButton")]
    if resetButton then
        if self.FormatNumber(currentValue) ~= self.FormatNumber(cvarDef.default) then
            resetButton:Enable()
        else
            resetButton:Disable()
        end
    end
end

function ACVar:UpdateUIForCVar(cvarDef)
    if self.IsReadOnly(cvarDef) then return end
    local cvarName = cvarDef.name
    local currentValue = self:GetCVarValue(cvarName)
    if cvarDef.type == "toggle" then
        _G[getFrameName(cvarName, "Checkbox")]:SetChecked(currentValue == cvarDef.max)
    elseif cvarDef.type == "slider" then
        local slider = _G[getFrameName(cvarName, "Slider")]
        slider.isUpdating = true
        slider:SetValue(currentValue or 0)
        slider.isUpdating = nil
        _G[getFrameName(cvarName, "SliderValue")]:SetText(getValueLabel(cvarDef, currentValue))
    elseif cvarDef.type == "mode" then
        for i, mode in ipairs(cvarDef.modes) do
            _G[getFrameName(cvarName, "Radio"..i)]:SetChecked(currentValue == mode.value)
        end
    elseif cvarDef.type == "flags" then
        for i, flag in ipairs(cvarDef.flags) do
            _G[getFrameName(cvarName, "Flag"..i)]:SetChecked(band(tonumber(currentValue) or 0, flag.value) ~= 0)
        end
    elseif cvarDef.type == "dropdown" then
        local dropdown = _G[getFrameName(cvarName, "Dropdown")]
        UIDropDownMenu_SetSelectedValue(dropdown, currentValue)
        local label = cvarDef.options[currentValue] or tostring(currentValue)
        UIDropDownMenu_SetText(dropdown, label)
    end
    self:UpdateResetButtonState(cvarDef, currentValue)
end

local function getCVar(cvarName)
    return ACVar:GetCVarValue(cvarName)
end

local function fitContentHeight(content)
    content:SetScript("OnUpdate", nil)
    local lastControl = content.lastControl
    if lastControl and lastControl:GetBottom() then
        content:SetHeight(content:GetTop() - lastControl:GetBottom() + 20)
    end
end

local function layoutCardOnce(control)
    control:SetScript("OnUpdate", nil)
    control:layoutCard()
    control:GetParent():SetScript("OnUpdate", fitContentHeight)
end

local function applyCardHeight(control)
    if control.baseHeight then
        control:SetHeight(control.baseHeight + (control.reasonShown and CONSTANTS.FRAME.REASON_LINE_HEIGHT or 0))
    end
end

local function syncReason(control)
    local holder = control.reasonHolder
    if not holder then return end
    if control.reasonShown and control:IsShown() then
        holder:Show()
    else
        holder:Hide()
    end
end

local function anchorControls(content)
    local last
    for _, control in ipairs(content.controls) do
        if control:IsShown() then
            control:ClearAllPoints()
            if not last then
                control:SetPoint("TOPLEFT", 10, -15)
            elseif control.isHeader then
                control:SetPoint("TOPLEFT", last, "BOTTOMLEFT", 0, -25)
            else
                control:SetPoint("TOPLEFT", last, "BOTTOMLEFT", 0, last.isHeader and -4 or -15)
            end
            last = control
        end
    end
    content.lastControl = last
    content:SetScript("OnUpdate", fitContentHeight)
end

local function setSectionCollapsed(header, collapsed)
    CloseDropDownMenus()
    header.collapsed = collapsed
    ACVar.DB.collapsedSections[header.sectionName] = collapsed or nil
    if collapsed then
        header.arrow:SetTexCoord(0, 1, 0, 1)
    else
        header.arrow:SetTexCoord(0, 1, 1, 1, 0, 0, 1, 0)
    end
    for _, member in ipairs(header.members) do
        if collapsed then member:Hide() else member:Show() end
        syncReason(member)
    end
    anchorControls(header:GetParent())
end

function ACVar:UpdateDependencies()
    for _, cvarList in pairs(CVARS) do
        for _, cvarDef in ipairs(cvarList) do
            local control = cvarDef.requires and _G[getFrameName(cvarDef.name, "Control")]
            if control then
                local active = cvarDef.requires.test(getCVar)
                control:SetAlpha(active and 1 or CONSTANTS.DIMMED_ALPHA)
                if control.reasonShown ~= not active then
                    control.reasonShown = not active
                    syncReason(control)
                    applyCardHeight(control)
                    control:GetParent():SetScript("OnUpdate", fitContentHeight)
                end
            end
        end
    end
end

function ACVar:UpdateAllUI()
    for _, cvarList in pairs(CVARS) do
        for _, cvarDef in ipairs(cvarList) do
            self:UpdateUIForCVar(cvarDef)
        end
    end
    self:UpdateDependencies()
end

function ACVar:ToggleFrame(tabName)
    if self.Frame then
        local category = self.ResolveCategory(tabName)
        if self.Frame:IsShown() and not (category and category ~= self.CurrentCategory) then
            self:HideFrame()
        else
            self:ShowFrame(tabName)
        end
    end
end

-- Public API: AwesomeCVar:ToggleFrame([tabName])
-- tabName: "Rendering", "World", "Nameplates", "TextToSpeech", "Interaction", "Other" or "About" (case and spaces ignored),
-- the localized tab name, or the former "Camera"/"UI" tabs (now part of "Rendering")
_G["AwesomeCVar"].ToggleFrame = function(self, tabName) ACVar:ToggleFrame(tabName) end

function ACVar:ShowFrame(tabName)
    if self.Frame then
        self.Frame:Show()
        self:UpdateAllUI()

        if _G["AwesomeCVarMinimapCheck"] then
            _G["AwesomeCVarMinimapCheck"]:SetChecked(not self.DB.minimap.hide)
        end
        if _G["AwesomeCVarGameMenuCheck"] then
            _G["AwesomeCVarGameMenuCheck"]:SetChecked(self.DB.showGameMenuButton)
        end
        if _G["AwesomeCVarChatMessagesCheck"] then
            _G["AwesomeCVarChatMessagesCheck"]:SetChecked(self.DB.showChatMessages)
        end
        if _G["AwesomeCVarVersionAlertsCheck"] then
            _G["AwesomeCVarVersionAlertsCheck"]:SetChecked(self.DB.showVersionAlerts)
        end

        local category = self.ResolveCategory(tabName)
        if self._SelectTab and self.TabsByName and category and self.TabsByName[category] then
            self._SelectTab(self.TabsByName[category])
        end
        PlaySound("igMainMenuContinue")
    end
end

function ACVar:HideFrame()
    if self.Frame then
        self.Frame:Hide()
        PlaySound("igMainMenuOptionFaerTab")
    end
end

function ACVar:ResetFramePosition(silent)
    if self.Frame then
        self.DB.frameWidth, self.DB.frameHeight = nil, nil
        self.Frame:SetWidth(CONSTANTS.FRAME.MAIN_WIDTH)
        self.Frame:SetHeight(CONSTANTS.FRAME.MAIN_HEIGHT)
        self.Frame:ClearAllPoints()
        self.Frame:SetPoint("CENTER")
        for _, header in ipairs(self.SectionHeaders) do
            if header.collapsed then setSectionCollapsed(header, false) end
        end
        if not silent then
            self:PrintMessage(L.MSG_FRAME_RESET)
        end
    end
end

local function setClosesOnEscape(frameName, enabled)
    for i = #UISpecialFrames, 1, -1 do
        if UISpecialFrames[i] == frameName then
            tremove(UISpecialFrames, i)
        end
    end
    if enabled then
        tinsert(UISpecialFrames, frameName)
    end
end

function ACVar:CreateDefaultConfirmationPopup()
    if self.DefaultConfirmationPopup then return end

    local frame = createPopupFrame("AwesomeCVarDefaultConfirmationPopup", L.RESET_POPUP_TITLE, L.RESET_POPUP_TEXT)
    self.DefaultConfirmationPopup = frame

    local okayButton = createButton(frame, "AwesomeCVar_ConfirmResetButton", _G.OKAY)
    okayButton:SetPoint("BOTTOM", frame, "BOTTOM", -60, 20)
    okayButton:SetScript("OnClick", function()
        for _, cvarList in pairs(CVARS) do
            for _, cvarDef in ipairs(cvarList) do
                if not ACVar.IsReadOnly(cvarDef) then
                    self:SetCVarValue(cvarDef.name, cvarDef.default)
                end
            end
        end
        self:ResetFramePosition(true)
        if self.DB.showChatMessages then
            self:PrintMessage(L.MSG_DEFAULTS_RESET)
        end
        self:UpdateAllUI()
        frame:Hide()
        PlaySound("igMainMenuClose")
    end)

    local cancelButton = createButton(frame, "AwesomeCVar_CancelResetButton", _G.CANCEL)
    cancelButton:SetPoint("BOTTOM", frame, "BOTTOM", 60, 20)
    cancelButton:SetScript("OnClick", function()
        frame:Hide()
        PlaySound("igMainMenuOptionFaerTab")
    end)

    local escapeRestorer = CreateFrame("Frame")
    escapeRestorer:Hide()
    escapeRestorer:SetScript("OnUpdate", function(restorer)
        restorer:Hide()
        setClosesOnEscape("AwesomeCVarFrame", true)
    end)

    frame:SetScript("OnShow", function(self)
        self:Raise()
        setClosesOnEscape("AwesomeCVarFrame", false)
        PlaySound("igMainMenuOpen")
    end)
    frame:SetScript("OnHide", function()
        escapeRestorer:Show()
    end)

    setClosesOnEscape("AwesomeCVarDefaultConfirmationPopup", true)
end

function ACVar:AddGameMenuButton()
    local button = ACVar.GameMenuButton or CreateFrame("Button", "GameMenuButtonAwesomeCVar", _G.GameMenuFrame, "GameMenuButtonTemplate")
    if not button then return end

    button:SetText(L.ADDON_NAME_SHORT)
    button:ClearAllPoints()
    button:SetPoint("TOP", _G.GameMenuButtonContinue, "BOTTOM", 0, -1)
    button:SetScript("OnClick", function()
        self:ToggleFrame()
        HideUIPanel(_G.GameMenuFrame)
    end)
    button:SetScript("OnShow", function()
        if not self.DB.showGameMenuButton then
            button:Hide()
            return
        end
        button:SetScript("OnUpdate", function()
            local anchor, anchorBottom
            for _, child in ipairs({ _G.GameMenuFrame:GetChildren() }) do
                if child ~= button and child:IsShown() and child:GetObjectType() == "Button" then
                    local bottom = child:GetBottom()
                    if bottom and (not anchorBottom or bottom < anchorBottom) then
                        anchorBottom, anchor = bottom, child
                    end
                end
            end

            button:ClearAllPoints()
            button:SetPoint("TOP", anchor or _G.GameMenuButtonContinue, "BOTTOM", 0, -1)
            if not self.MenuExtended then
                _G.GameMenuFrame:SetHeight(_G.GameMenuFrame:GetHeight() + 24)
                self.MenuExtended = true
            end
            button:SetScript("OnUpdate", nil)
        end)
    end)
    button:SetScript("OnHide", function()
        if self.MenuExtended then
            _G.GameMenuFrame:SetHeight(_G.GameMenuFrame:GetHeight() - 24)
            self.MenuExtended = false
        end
    end)
    ACVar.GameMenuButton = button
end

function ACVar:CreateMainFrame()
    local frame = CreateFrame("Frame", "AwesomeCVarFrame", UIParent, "UIPanelDialogTemplate")
    self.Frame = frame

    frame:SetFrameStrata("DIALOG") -- not above game popups such as invites and ready checks
    frame:SetToplevel(true)
    frame:SetClampedToScreen(true)
    frame:SetWidth(max(CONSTANTS.FRAME.MAIN_WIDTH, min(self.DB.frameWidth or 0, UIParent:GetWidth())))
    frame:SetHeight(max(CONSTANTS.FRAME.MAIN_HEIGHT, min(self.DB.frameHeight or 0, UIParent:GetHeight())))
    frame:SetPoint("CENTER")
    frame:SetMovable(true)
    frame:SetResizable(true)
    frame:SetMinResize(CONSTANTS.FRAME.MAIN_WIDTH, CONSTANTS.FRAME.MAIN_HEIGHT)
    frame:SetMaxResize(UIParent:GetWidth(), UIParent:GetHeight())
    frame:EnableMouse(true)
    frame:RegisterForDrag("LeftButton")
    frame:SetScript("OnDragStart", frame.StartMoving)
    frame:SetScript("OnDragStop", frame.StopMovingOrSizing)
    frame:Hide()

    frame.numTabs = 0

    setClosesOnEscape("AwesomeCVarFrame", true)

    local titleFontString = frame:CreateFontString(nil, "OVERLAY", "GameFontNormalMed3")
    titleFontString:SetPoint("TOP", 0, -8)
    titleFontString:SetText(L.MAIN_FRAME_TITLE)

    local tabStrip = CreateFrame("Frame", nil, frame)
    tabStrip:SetPoint("TOPLEFT", 20, -30)
    tabStrip:SetPoint("TOPRIGHT", -12, -30)
    tabStrip:SetHeight(CONSTANTS.FRAME.TAB_HEIGHT)
    local tabs, panels = {}, {}
    local currentPanel = nil
    local prevTab = nil

    local function selectTab(tab)
        if currentPanel then currentPanel:Hide() end
        local panel = panels[tab.categoryName]
        panel:Show()
        if abs(panel:GetScrollChild():GetWidth() - panel:GetWidth()) > 0.5 then
            panel:GetScript("OnSizeChanged")(panel, panel:GetWidth())
        end
        currentPanel = panel
        ACVar.CurrentCategory = tab.categoryName
        PanelTemplates_SetTab(frame, tab:GetID())
        ACVar:UpdateAllUI()
    end
    self._SelectTab = selectTab
    self.SectionHeaders = {}

    for _, categoryName in ipairs(CATEGORY_ORDER) do
        frame.numTabs = frame.numTabs + 1

        local tab = CreateFrame("CheckButton", "AwesomeCVarFrameTab"..frame.numTabs, tabStrip, "OptionsFrameTabButtonTemplate")
        tab.categoryName = categoryName
        tab:SetID(frame.numTabs)

        tab:SetText(ACVar.CATEGORY_NAMES[categoryName])
        tab:SetHeight(CONSTANTS.FRAME.TAB_HEIGHT)
        tab:SetWidth(tab:GetTextWidth() + 30)

        if prevTab then
            tab:SetPoint("LEFT", prevTab, "RIGHT", -16, 0)
        else
            tab:SetPoint("TOPLEFT", 0, 0)
        end
        prevTab = tab

        local panel = CreateFrame("ScrollFrame", "AwesomeCVarScrollFrame_"..categoryName, frame, "UIPanelScrollFrameTemplate")
        panel:SetPoint("TOPLEFT", 16, -61)
        panel:SetPoint("BOTTOMRIGHT", frame, "BOTTOMRIGHT", -36, 64)
        panel:Hide()

        local subPanel = CreateFrame("Frame", "AwesomeCVarFramePanel_"..categoryName, panel)
        subPanel:SetPoint("TOPLEFT", panel, "TOPLEFT", 0, 6)
        subPanel:SetPoint("BOTTOMRIGHT", panel, "BOTTOMRIGHT", 0, -6)
        subPanel:SetBackdrop({
            bgFile = "Interface/Tooltips/UI-Tooltip-Background",
            edgeFile = "Interface/Tooltips/UI-Tooltip-Border",
            tile = true, tileSize = 12, edgeSize = 12,
            insets = { left = 0, right = 0, top = 0, bottom = 0 }
        })
        subPanel:SetBackdropColor(0.3, 0.3, 0.3, 0.8)
        subPanel:SetBackdropBorderColor(0.5, 0.5, 0.5, 1)
        subPanel:SetFrameLevel(panel:GetFrameLevel())

        local content = CreateFrame("Frame", "AwesomeCVarFrameContent_"..categoryName, subPanel)
        content:SetSize(panel:GetSize())
        content.controls = {}
        panel:SetScrollChild(content)
        panel:SetScript("OnSizeChanged", function(_, width)
            content:SetWidth(width)
            for _, control in ipairs(content.controls) do
                control:SetScript("OnUpdate", layoutCardOnce)
            end
        end)
        panels[categoryName] = panel
        tinsert(tabs, tab)

        tab:SetScript("OnClick", function(self)
            selectTab(self)
            PlaySound("igCharacterInfoTab")
        end)

        local cvarList = CVARS[categoryName]
        local currentHeader = nil

        for _, cvarDef in ipairs(cvarList) do
            local isHeader = cvarDef.type == "header"
            local control = CreateFrame(isHeader and "Button" or "Frame", getFrameName(cvarDef.name, "Control"), content)
            control:SetWidth(content:GetWidth() - 35)
            control.isHeader = isHeader
            tinsert(content.controls, control)
            if isHeader then
                control.sectionName = cvarDef.name
                control.members = {}
                currentHeader = control
                tinsert(ACVar.SectionHeaders, control)
            elseif currentHeader then
                tinsert(currentHeader.members, control)
            end

            local paddingLeft, paddingRight, paddingTop, paddingBottom = 12, -12, -10, 10
            if isHeader then
                paddingLeft, paddingRight, paddingTop, paddingBottom = 2 + SECTION_ARROW_SIZE + 2, 0, 0, 0
            else
                control:SetBackdrop({
                    bgFile = "Interface/Tooltips/UI-Tooltip-Background",
                    edgeFile = "Interface/Tooltips/UI-Tooltip-Border",
                    tile = true, tileSize = 12, edgeSize = 12,
                    insets = { left = 3, right = 3, top = 3, bottom = 3 }
                })
                control:SetBackdropColor(0.15, 0.15, 0.15, 0.6)
                control:SetBackdropBorderColor(0.4, 0.4, 0.4, 0.8)
            end

            local text = control:CreateFontString(nil, "ARTWORK", "GameFontNormalLarge")
            text:SetPoint("TOPLEFT", control, "TOPLEFT", paddingLeft, paddingTop)
            text:SetJustifyH("LEFT")
            text:SetText(cvarDef.label)
            if isHeader then
                local font, size, flags = text:GetFont()
                text:SetFont(font, size + 2, flags)
                local rule = control:CreateTexture(nil, "ARTWORK")
                rule:SetTexture(1, 0.82, 0, 0.25)
                rule:SetHeight(1)
                rule:SetPoint("LEFT", text, "RIGHT", 8, 0)
                rule:SetPoint("RIGHT", control, "RIGHT")

                local arrow = control:CreateTexture(nil, "ARTWORK")
                arrow:SetTexture(SECTION_ARROW)
                arrow:SetWidth(SECTION_ARROW_SIZE)
                arrow:SetHeight(SECTION_ARROW_SIZE)
                arrow:SetPoint("RIGHT", text, "LEFT", -2, 0)
                control.arrow = arrow
                arrow:SetTexCoord(0, 1, 1, 1, 0, 0, 1, 0)
                control:SetScript("OnClick", function(self)
                    setSectionCollapsed(self, not self.collapsed)
                    PlaySound(self.collapsed and "igMainMenuOptionCheckBoxOff" or "igMainMenuOptionCheckBoxOn")
                end)
                control:SetScript("OnEnter", function() text:SetTextColor(1, 1, 1) end)
                control:SetScript("OnLeave", function() text:SetTextColor(1, 0.82, 0) end)
            else
                text:SetWidth(control:GetWidth() + (paddingRight - paddingLeft))
            end

            local descText
            if cvarDef.desc then
                descText = control:CreateFontString(nil, "ARTWORK", "GameFontHighlightSmall")
                descText:SetPoint("TOPLEFT", text, "BOTTOMLEFT", 0, -8)
                descText:SetWidth(control:GetWidth() + (paddingRight - paddingLeft))
                descText:SetJustifyH("LEFT")
                descText:SetTextColor(unpack(CONSTANTS.COLORS.DESC_TEXT))
                descText:SetText(cvarDef.desc)
            end

            local noteWidth = control:GetWidth() + (paddingRight - paddingLeft)
            local perfText
            if cvarDef.perf then
                perfText = createNoteLine(control, descText or text, noteWidth, CONSTANTS.COLORS.PERF_TEXT,
                    format(L.PERF_FORMAT, cvarDef.perf))
            end

            local restartText
            if cvarDef.restart then
                restartText = createNoteLine(control, perfText or descText or text, noteWidth,
                    CONSTANTS.COLORS.RESTART_TEXT, L.REQUIRES_RESTART)
            end

            -- Widget, anchored below label/desc/perf/restart
            local widgetFrame = CreateFrame("Frame", getFrameName(cvarDef.name, "Widget"), control)
            widgetFrame:SetPoint("TOPLEFT", restartText or perfText or descText or text, "BOTTOMLEFT", 0, -8)
            widgetFrame:SetPoint("RIGHT", control, "RIGHT", paddingRight, 0)

            if cvarDef.type == "toggle" then
                widgetFrame:SetHeight(25)
                local checkbox = CreateFrame("CheckButton", getFrameName(cvarDef.name, "Checkbox"), widgetFrame, "UICheckButtonTemplate")
                checkbox:SetPoint("LEFT", widgetFrame, "LEFT", 0, 0)
                checkbox.cvarDef = cvarDef
                checkbox:SetScript("OnClick", function(self)
                    local checked = self:GetChecked()
                    local newVal = checked and self.cvarDef.max or self.cvarDef.min
                    ACVar:SetCVarValue(self.cvarDef.name, newVal)
                    ACVar:UpdateResetButtonState(self.cvarDef, newVal)
                    ACVar:PrintCVarChange(self.cvarDef.name, newVal)
                    if self.cvarDef.name == "luaSwap" and checked then
                        ACVar:WarnLuaSwapProfiler()
                    end
                    PlaySound(checked and "igMainMenuOptionCheckBoxOn" or "igMainMenuOptionCheckBoxOff")
                end)

            elseif cvarDef.type == "slider" then
                widgetFrame:SetHeight(40)
                local slider = CreateFrame("Slider", getFrameName(cvarDef.name, "Slider"), widgetFrame, "OptionsSliderTemplate")
                _G[slider:GetName().."Low"]:SetText(cvarDef.min)
                _G[slider:GetName().."High"]:SetText(cvarDef.max)
                slider:SetMinMaxValues(cvarDef.min, cvarDef.max)
                slider:SetValueStep(cvarDef.step or 1)
                slider:SetPoint("TOPLEFT", widgetFrame, "TOPLEFT", 0, -8)
                slider:SetPoint("RIGHT", widgetFrame)

                local valueText = widgetFrame:CreateFontString(getFrameName(cvarDef.name, "SliderValue"), "ARTWORK", "GameFontNormal")
                valueText:SetPoint("TOP", slider, "BOTTOM", 0, -2)
                slider.cvarDef = cvarDef
                slider.valueText = valueText

                slider:SetScript("OnValueChanged", function(self, val)
                    if self.isUpdating then return end
                    val = ACVar.FormatNumber(val)
                    self.valueText:SetText(getValueLabel(self.cvarDef, val))
                    ACVar:SetCVarValue(self.cvarDef.name, val)
                    self.pendingValue = val
                    ACVar:UpdateResetButtonState(self.cvarDef, val)
                end)
                slider:SetScript("OnMouseUp", function(self)
                    if self.pendingValue then
                        local labels = self.cvarDef.valueLabels
                        ACVar:PrintCVarChange(self.cvarDef.name, self.pendingValue, labels and labels[self.pendingValue])
                        self.pendingValue = nil
                    end
                end)

            elseif cvarDef.type == "dropdown" then
                widgetFrame:SetHeight(40)
                local dropdown = CreateFrame("Frame", getFrameName(cvarDef.name, "Dropdown"), widgetFrame, "UIDropDownMenuTemplate")
                dropdown:SetPoint("TOPLEFT", widgetFrame, -16, 0)
                dropdown:SetPoint("TOPRIGHT", widgetFrame)
                dropdown.cvarDef = cvarDef
                dropdown.relativeTo = dropdown
                dropdown.point = "TOPLEFT"
                dropdown.relativePoint = "BOTTOMLEFT"
                dropdown.xOffset = 18
                dropdown.yOffset = 2

                control.dropdown = dropdown

                local function getCurrentValue()
                    return ACVar:GetCVarValue(cvarDef.name) or cvarDef.default
                end
                local function setClosedLabel(val)
                    UIDropDownMenu_SetText(dropdown, cvarDef.options[val] or tostring(val))
                    UIDropDownMenu_SetSelectedValue(dropdown, val)
                end
                local function getMinMaxIndex(t)
                    local minK, maxK
                    for k in pairs(t) do
                        if type(k) == "number" then
                            if not minK or k < minK then minK = k end
                            if not maxK or k > maxK then maxK = k end
                        end
                    end
                    return minK or 0, maxK or -1
                end
                UIDropDownMenu_Initialize(dropdown, function(self, level)
                    local cur = getCurrentValue()
                    local minK, maxK = getMinMaxIndex(cvarDef.options)
                    for i = minK, maxK do
                        local label = cvarDef.options[i]
                        if label ~= nil then
                            local info = UIDropDownMenu_CreateInfo()
                            info.text = label
                            info.value = i
                            info.checked = (i == cur)
                            info.func = function()
                                UIDropDownMenu_SetSelectedValue(dropdown, i)
                                UIDropDownMenu_SetText(dropdown, label)
                                ACVar:SetCVarValue(cvarDef.name, i)
                                ACVar:UpdateResetButtonState(cvarDef, i)
                                ACVar:PrintCVarChange(cvarDef.name, i)
                                PlaySound("igMainMenuOptionCheckBoxOn")
                                CloseDropDownMenus()
                            end
                            UIDropDownMenu_AddButton(info, level)
                        end
                    end
                    _G["DropDownList"..(level or 1)].maxWidth = _G[dropdown:GetName().."Middle"]:GetWidth() + paddingRight
                end)
                setClosedLabel(getCurrentValue())


            elseif cvarDef.type == "mode" then
                control.radios = {}
                for j, mode in ipairs(cvarDef.modes) do
                    local radio = CreateFrame("CheckButton", getFrameName(cvarDef.name, "Radio"..j), widgetFrame, "UIRadioButtonTemplate")
                    local label = radio:CreateFontString(nil, "OVERLAY", "GameFontNormal")
                    label:SetPoint("TOPLEFT", radio, "TOPRIGHT", 5, -2)
                    label:SetJustifyH("LEFT")
                    label:SetJustifyV("TOP")
                    label:SetWordWrap(true)
                    label:SetNonSpaceWrap(false)
                    label:SetText(mode.label)

                    radio.cvarDef = cvarDef
                    radio.modeValue = mode.value
                    radio.modeLabel = mode.label
                    radio.label = label
                    radio:SetScript("OnClick", function(self)
                        for k = 1, #self.cvarDef.modes do
                            _G[getFrameName(self.cvarDef.name, "Radio"..k)]:SetChecked(false)
                        end
                        self:SetChecked(true)
                        ACVar:SetCVarValue(self.cvarDef.name, self.modeValue)
                        ACVar:UpdateResetButtonState(self.cvarDef, self.modeValue)
                        ACVar:PrintCVarChange(self.cvarDef.name, self.modeValue, self.modeLabel)
                        PlaySound("igMainMenuOptionCheckBoxOn")
                    end)
                    tinsert(control.radios, radio)
                end

            elseif cvarDef.type == "flags" then
                -- one checkbox per bit; laid out like the mode radios (control.radios)
                control.radios = {}
                for j, flag in ipairs(cvarDef.flags) do
                    local check = CreateFrame("CheckButton", getFrameName(cvarDef.name, "Flag"..j), widgetFrame, "UICheckButtonTemplate")
                    check:SetWidth(24)
                    check:SetHeight(24)
                    local label = check:CreateFontString(nil, "OVERLAY", "GameFontNormal")
                    label:SetPoint("TOPLEFT", check, "TOPRIGHT", 2, -6)
                    label:SetJustifyH("LEFT")
                    label:SetJustifyV("TOP")
                    label:SetWordWrap(true)
                    label:SetNonSpaceWrap(false)
                    label:SetText(flag.label)

                    check.cvarDef = cvarDef
                    check.flagValue = flag.value
                    check.label = label
                    check:SetScript("OnClick", function(self)
                        local current = tonumber(ACVar:GetCVarValue(self.cvarDef.name)) or self.cvarDef.default
                        local newVal = self:GetChecked() and bor(current, self.flagValue) or band(current, bnot(self.flagValue))
                        ACVar:SetCVarValue(self.cvarDef.name, newVal)
                        ACVar:UpdateResetButtonState(self.cvarDef, newVal)
                        ACVar:PrintCVarChange(self.cvarDef.name, newVal, getValueLabel(self.cvarDef, newVal))
                        PlaySound(self:GetChecked() and "igMainMenuOptionCheckBoxOn" or "igMainMenuOptionCheckBoxOff")
                    end)
                    tinsert(control.radios, check)
                end

            elseif cvarDef.type == "link" then
                -- read-only URL box: click selects it for Ctrl+C, the button copies through CopyToClipboard
                widgetFrame:SetHeight(24)
                local url = cvarDef.url
                local editBox = CreateFrame("EditBox", getFrameName(cvarDef.name, "EditBox"), widgetFrame, "InputBoxTemplate")
                editBox:SetAutoFocus(false)
                editBox:SetHeight(20)
                editBox:SetPoint("LEFT", widgetFrame, "LEFT", 6, 0)
                editBox:SetPoint("RIGHT", widgetFrame, "RIGHT", -96, 0)
                editBox:SetText(url)
                editBox:SetCursorPosition(0)
                editBox:SetScript("OnTextChanged", function(self)
                    if self:GetText() ~= url then
                        self:SetText(url)
                        self:HighlightText()
                    end
                end)
                editBox:SetScript("OnEditFocusGained", function(self) self:HighlightText() end)
                editBox:SetScript("OnEditFocusLost", function(self) self:HighlightText(0, 0) end)
                editBox:SetScript("OnEscapePressed", function(self) self:ClearFocus() end)
                editBox:SetScript("OnEnterPressed", function(self) self:ClearFocus() end)

                local copyButton = createButton(widgetFrame, getFrameName(cvarDef.name, "CopyButton"), L.COPY, 86, 22)
                copyButton:SetPoint("RIGHT", widgetFrame, "RIGHT", 0, 0)
                copyButton:SetScript("OnClick", function()
                    if _G.CopyToClipboard then
                        _G.CopyToClipboard(url)
                        ACVar:PrintMessage(L.MSG_COPIED)
                        PlaySound("igMainMenuOptionCheckBoxOn")
                    else
                        editBox:SetFocus()
                    end
                end)

            elseif cvarDef.type ~= "description" and not isHeader then
                widgetFrame:SetHeight(20)
                text:SetText(text:GetText().." (Unsupported type: "..tostring(cvarDef.type)..")")
            else
                widgetFrame:SetHeight(0)
            end

            local resetButton
            if not ACVar.IsReadOnly(cvarDef) then
                resetButton = createResetButton(control, widgetFrame, cvarDef, paddingRight, paddingTop)
            end

            local reason
            if cvarDef.requires then
                local holder = CreateFrame("Frame", nil, content)
                holder:SetAllPoints(control)
                holder:SetFrameLevel(control:GetFrameLevel() + 10)
                holder:Hide()
                reason = holder:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
                reason:SetPoint("BOTTOMLEFT", holder, "BOTTOMLEFT", paddingLeft, paddingBottom)
                reason:SetJustifyH("LEFT")
                reason:SetWordWrap(false)
                reason:SetTextColor(unpack(CONSTANTS.COLORS.INACTIVE_TEXT))
                reason:SetText(format(L.DISABLED_REASON, cvarDef.requires.reason))
                control.reasonHolder = holder
            end

            function control:layoutCard()
                self:SetWidth(content:GetWidth() - 35)
                local innerWidth = self:GetWidth() + (paddingRight - paddingLeft)
                if not isHeader then
                    if resetButton then
                        fitResetButton(resetButton, innerWidth - min(text:GetStringWidth(), innerWidth / 2) - 8)
                    end
                    text:SetWidth(resetButton and (innerWidth - resetButton:GetWidth() - 8) or innerWidth)
                end
                if descText then descText:SetWidth(innerWidth) end
                if perfText then perfText:SetWidth(innerWidth) end
                if restartText then restartText:SetWidth(innerWidth) end
                if reason then reason:SetWidth(innerWidth) end
                if self.dropdown then UIDropDownMenu_SetWidth(self.dropdown, self:GetWidth() - 40) end

                local descH = descText and (descText:GetStringHeight() + 8 + 8) or 0
                local perfH = perfText and (perfText:GetStringHeight() + 4) or 0
                local restartH = restartText and (restartText:GetStringHeight() + 4) or 0

                if (cvarDef.type == "mode" or cvarDef.type == "flags") and self.radios then
                    local totalH = 0
                    local prevRadio
                    for i, radio in ipairs(self.radios) do
                        local radioW = radio:GetWidth()
                        if not radioW or radioW == 0 then radioW = 16 end
                        local radioH = radio:GetHeight()
                        if not radioH or radioH == 0 then radioH = 16 end
                        radio.label:SetWidth(control:GetWidth() - 24 - radioW - 5)
                        local h = max(radioH, radio.label:GetStringHeight() + 2)
                        local labelW = min(radio.label:GetStringWidth(), radio.label:GetWidth())
                        radio:SetHitRectInsets(0, -(5 + labelW), 0, -(h - radioH))

                        radio:ClearAllPoints()
                        if prevRadio then
                            radio:SetPoint("TOPLEFT", prevRadio, "TOPLEFT", 0, -(prevRadio.itemHeight + 4))
                        else
                            radio:SetPoint("TOPLEFT", widgetFrame, "TOPLEFT", 0, 0)
                        end
                        radio.itemHeight = h

                        totalH = totalH + h + (i < #self.radios and 4 or 0)
                        prevRadio = radio
                    end
                    widgetFrame:SetHeight(totalH)
                end

                local widgetH = (cvarDef.type ~= "description" and not isHeader) and (widgetFrame:GetHeight() + 8) or 0
                self.baseHeight = abs(paddingTop) + text:GetStringHeight() + descH + perfH + restartH + widgetH + paddingBottom
                applyCardHeight(self)
            end
            control:SetScript("OnUpdate", layoutCardOnce)
        end

        anchorControls(content)
    end

    for _, header in ipairs(self.SectionHeaders) do
        if self.DB.collapsedSections[header.sectionName] then setSectionCollapsed(header, true) end
    end

    self.TabsByName = {}
    for _, tab in ipairs(tabs) do
        self.TabsByName[tab.categoryName] = tab
    end

    if #tabs > 0 then
        PanelTemplates_SetNumTabs(frame, frame.numTabs)
        selectTab(self.TabsByName[ACVar.DEFAULT_CATEGORY] or tabs[1])
    end

    local okayButton = createButton(frame, "AwesomeCVarOkayButton", _G.OKAY)
    okayButton:SetPoint("BOTTOMRIGHT", -24, 16)
    okayButton:SetScript("OnClick", function()
        ACVar:HideFrame()
    end)

    local resizeGrip = CreateFrame("Button", "AwesomeCVarResizeGrip", frame)
    resizeGrip:SetSize(16, 16)
    resizeGrip:SetPoint("BOTTOMRIGHT", -6, 6)
    resizeGrip:SetNormalTexture("Interface\\ChatFrame\\UI-ChatIM-SizeGrabber-Up")
    resizeGrip:SetHighlightTexture("Interface\\ChatFrame\\UI-ChatIM-SizeGrabber-Highlight")
    resizeGrip:SetPushedTexture("Interface\\ChatFrame\\UI-ChatIM-SizeGrabber-Down")
    resizeGrip:SetScript("OnMouseDown", function()
        frame:StartSizing("BOTTOMRIGHT")
    end)
    resizeGrip:SetScript("OnMouseUp", function()
        frame:StopMovingOrSizing()
        ACVar.DB.frameWidth, ACVar.DB.frameHeight = frame:GetWidth(), frame:GetHeight()
    end)

    local defaultsButton = createButton(frame, "AwesomeCVarDefaultsButton", _G.DEFAULTS)
    defaultsButton:SetPoint("BOTTOMLEFT", 16, 16)
    defaultsButton:SetScript("OnClick", function()
        self.DefaultConfirmationPopup:Show()
    end)

    -- Labels share the row between Defaults and Okay evenly and are cut with "..." past their share;
    -- the tooltip always shows the full label.
    local optionChecks = {}
    local function createOptionCheck(name, label, tooltip, checked, onClick)
        local check = CreateFrame("CheckButton", name, frame, "UICheckButtonTemplate")
        local previous = optionChecks[#optionChecks]
        if previous then
            check:SetPoint("LEFT", _G[previous:GetName().."Text"], "RIGHT", 12, 0)
        else
            check:SetPoint("LEFT", defaultsButton, "RIGHT", 12, 0)
        end
        check.label, check.tooltip = label, tooltip
        check:SetChecked(checked)
        check:SetScript("OnClick", function(self)
            onClick(self:GetChecked() and true or false)
            PlaySound("igMainMenuOptionCheckBoxOn")
        end)
        check:SetScript("OnEnter", function(self)
            _G.GameTooltip:SetOwner(self, "ANCHOR_TOP")
            _G.GameTooltip:AddLine(self.label)
            _G.GameTooltip:AddLine(self.tooltip, 1, 1, 1, true)
            _G.GameTooltip:Show()
        end)
        check:SetScript("OnLeave", function() _G.GameTooltip:Hide() end)
        optionChecks[#optionChecks + 1] = check
    end

    createOptionCheck("AwesomeCVarMinimapCheck", L.MINIMAP_ICON, L.MINIMAP_ICON_DESC, not ACVar.DB.minimap.hide,
        function(checked)
            ACVar.DB.minimap.hide = not checked
            ACVar:UpdateMinimapButton()
        end)
    createOptionCheck("AwesomeCVarGameMenuCheck", L.GAME_MENU_BUTTON, L.GAME_MENU_BUTTON_DESC, ACVar.DB.showGameMenuButton,
        function(checked)
            ACVar.DB.showGameMenuButton = checked
            ACVar:UpdateGameMenuButton()
        end)
    createOptionCheck("AwesomeCVarChatMessagesCheck", L.CHAT_MESSAGES, L.CHAT_MESSAGES_DESC, ACVar.DB.showChatMessages,
        function(checked) ACVar.DB.showChatMessages = checked end)
    createOptionCheck("AwesomeCVarVersionAlertsCheck", L.VERSION_ALERTS, L.VERSION_ALERTS_DESC, ACVar.DB.showVersionAlerts,
        function(checked) ACVar.DB.showVersionAlerts = checked end)

    -- Refit on show too: the ElvUI skin resizes the boxes after creation.
    local function fitOptionLabels()
        local available = frame:GetWidth() - (16 + defaultsButton:GetWidth()) - (24 + okayButton:GetWidth()) - 12
        for _, check in ipairs(optionChecks) do
            local _, _, _, textX = _G[check:GetName().."Text"]:GetPoint(1)
            available = available - 12 - check:GetWidth() - (textX or 0)
        end
        local maxWidth = max(0, floor(available / #optionChecks))
        for _, check in ipairs(optionChecks) do
            local text = _G[check:GetName().."Text"]
            local _, _, _, textX = text:GetPoint(1)
            setTruncatedText(text, check.label, maxWidth)
            -- The label hovers and clicks as the checkbox.
            check:SetHitRectInsets(0, -((textX or 0) + text:GetStringWidth()), 0, 0)
        end
    end
    frame:HookScript("OnSizeChanged", fitOptionLabels)
    frame:HookScript("OnShow", fitOptionLabels)
    fitOptionLabels()
end