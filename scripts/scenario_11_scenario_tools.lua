-- Name: Scenario Toolkit
-- Description: Empty sandbox with reusable game master tools for spawning ships, stations, and terrain, managing player ships and selections, and declaring victory.
-- Type: Development

--- Scenario
-- @script scenario_11_scenario_tools

require("utils.lua")
require("ee.lua")

local spawn_counts = {1, 2, 3, 4, 5, 8, 12}

local station_templates = {
    "Small Station",
    "Medium Station",
    "Large Station",
    "Huge Station"
}

local station_spacings = {
    {label = "1U",  distance =  1000},
    {label = "2U",  distance =  2000},
    {label = "5U",  distance =  5000},
    {label = "10U", distance = 10000},
    {label = "20U", distance = 20000},
    {label = "50U", distance = 50000},
}

local factions = {
    "Human Navy",
    "Kraylor",
    "Exuari",
    "Independent",
    "Arlenians",
    "Ghosts",
    "Ktlitans",
    "TSN",
    "USN",
    "CUF"
}

local fleet_roles = {
    {key = "mixed",    label = "Mixed"},
    {key = "strike",   label = "Strike craft"},
    {key = "frigate",  label = "Frigates"},
    {key = "corvette", label = "Corvettes"},
    {key = "capital",  label = "Capitals"},
    {key = "carrier",  label = "Carrier"},
    {key = "support",  label = "Support"},
}

local fleet_formations = {
    {key = "wedge",   label = "Wedge"},
    {key = "line",    label = "Line abreast"},
    {key = "column",  label = "Column"},
    {key = "box",     label = "Box"},
    {key = "scatter", label = "Scatter"},
    {key = "none",    label = "None"},
}

local fleet_orders = {
    {key = "roaming", label = "Roaming"},
    {key = "defend",  label = "Defend location"},
    {key = "stand",   label = "Stand ground"},
    {key = "idle",    label = "Idle"},
}

local fleet_spacing = 1200
local minefield_row_separation = 1000
local minefield_max_mine_spacing = 1000

local field_sizes = {
    {label = "Small",  radius = 15000, asteroids =  80, visuals =  80, nebulae =  8, minefield_rows = 1},
    {label = "Medium", radius = 25000, asteroids = 200, visuals = 200, nebulae = 15, minefield_rows = 2},
    {label = "Large",  radius = 40000, asteroids = 450, visuals = 450, nebulae = 25, minefield_rows = 4},
}

local state = {
    station_template_index = 1,
    station_faction_index = 1,
    station_count_index = 1,
    station_spacing_index = 4,
    fleet_faction_index = 1,
    fleet_role_index = 1,
    fleet_count_index = 3,
    fleet_formation_index = 1,
    fleet_order_index = 1,
    field_size_index = 2,
    victory_faction_index = 1,
    cpu_templates = {},
}

local click_placement_active = false
local spawnMenu
local stationMenu
local fleetSpawnerMenu
local terrainMenu
local playerShipsMenu
local controlCodesMenu
local selectionMenu
local scenarioMenu
local helpMenu
local confirmDestroySelectedMenu
local confirmDestroyUnselectedMenu
local confirmClearNonPlayerMenu
local playersVictoryConfirm
local factionVictoryMenu

local function cancelPlacement()
    if click_placement_active then
        click_placement_active = false
        onGMClick(nil)
    end
end

local function beginClickPlacement(message, on_click, cancel_menu)
    click_placement_active = false
    onGMClick(nil)
    clearGMFunctions()
    addGMFunction(_("buttonGM", "< Cancel placement"), cancel_menu)
    addGMMessage(message)
    click_placement_active = true
    onGMClick(function(x, y)
        click_placement_active = false
        onGMClick(nil)
        on_click(x, y)
    end)
end

local function validSelection()
    local result = {}
    for _, obj in ipairs(getGMSelection()) do
        if obj ~= nil and obj:isValid() then
            table.insert(result, obj)
        end
    end
    return result
end

local function randomPointInRadius(cx, cy, radius)
    local direction = random(0, 360)
    local distance_from_center = math.sqrt(math.random()) * radius
    local dx, dy = vectorFromAngle(direction, distance_from_center)
    return cx + dx, cy + dy
end

local function getPlayersFaction()
    local active_ships = getActivePlayerShips()
    if #active_ships > 0 then
        local faction = active_ships[1]:getFaction()
        if faction ~= nil and faction ~= "" then return faction end
    end
    return "Human Navy"
end

local function getObjectTypeName(obj)
    if isObjectType(obj, "PlayerSpaceship") then return _("msgGM", "Player ship") end
    if isObjectType(obj, "CpuShip") then return _("msgGM", "CPU ship") end
    if isObjectType(obj, "SpaceStation") then return _("msgGM", "Station") end
    if isObjectType(obj, "Asteroid") then return _("msgGM", "Asteroid") end
    if isObjectType(obj, "VisualAsteroid") then return _("msgGM", "Visual asteroid") end
    if isObjectType(obj, "Nebula") then return _("msgGM", "Nebula") end
    if isObjectType(obj, "Planet") then return _("msgGM", "Planet") end
    if isObjectType(obj, "BlackHole") then return _("msgGM", "Black hole") end
    if isObjectType(obj, "WormHole") then return _("msgGM", "Wormhole") end
    if isObjectType(obj, "Artifact") then return _("msgGM", "Artifact") end
    if isObjectType(obj, "SupplyDrop") then return _("msgGM", "Supply drop") end
    if isObjectType(obj, "WarpJammer") then return _("msgGM", "Warp jammer") end
    if isObjectType(obj, "ScanProbe") then return _("msgGM", "Scan probe") end
    if isObjectType(obj, "Mine") then return _("msgGM", "Mine") end
    return _("msgGM", "Object")
end

local function describeObject(obj)
    local kind = getObjectTypeName(obj)
    if obj.components and obj.components.typename then
        local type_name = obj.components.typename.type_name
        if type_name ~= nil and type_name ~= "" then
            kind = string.format("%s: %s", kind, type_name)
        end
    end
    local label = kind
    local callsign = obj:getCallSign()
    if callsign ~= nil and callsign ~= "" and callsign ~= "?" then
        label = string.format("%s (%s)", callsign, kind)
    end
    local faction = obj:getFaction()
    if faction ~= nil and faction ~= "" then
        label = string.format("%s [%s]", label, faction)
    end
    local x, y = obj:getPosition()
    local out = string.format("%s at %.0f, %.0f (%s)", label, x, y, obj:getSectorName())
    local hull_max = obj:getHullMax()
    if hull_max > 0 then
        out = out .. string.format(_("msgGM", ", hull %.0f/%.0f"), obj:getHull(), hull_max)
    end
    local shield_count = obj:getShieldCount()
    if shield_count > 0 then
        local shields = {}
        for i = 1, shield_count do
            shields[#shields+1] = string.format("%.0f/%.0f", obj:getShieldLevel(i - 1), obj:getShieldMax(i - 1))
        end
        out = out .. string.format(_("msgGM", ", shields %s"), table.concat(shields, ", "))
    end
    return out
end

local function repairEntity(obj)
    if obj == nil or not obj:isValid() then return false end
    local repaired = false
    if obj:getHullMax() > 0 then
        obj:setHull(obj:getHullMax())
        repaired = true
    end
    local shield_count = obj:getShieldCount()
    if shield_count > 0 then
        local levels = {}
        for i = 1, shield_count do
            levels[i] = obj:getShieldMax(i - 1)
        end
        obj:setShields(table.unpack(levels))
        repaired = true
    end
    if obj:hasSystem("reactor") then
        obj:setEnergy(obj:getMaxEnergy())
        repaired = true
    end
    for _, system in ipairs(SYSTEMS) do
        if obj:hasSystem(system) then
            local health_max = obj:getSystemHealthMax(system)
            if type(health_max) == "number" and health_max > 0 then
                obj:setSystemHealth(system, health_max)
                obj:setSystemHackedLevel(system, 0)
                obj:setSystemHeat(system, 0)
                repaired = true
            end
        end
    end
    local tube_count = obj:getWeaponTubeCount()
    if tube_count > 0 then
        for _, weapon_type in ipairs(MISSILE_TYPES) do
            local max_stock = obj:getWeaponStorageMax(weapon_type)
            if max_stock ~= nil and max_stock > 0 then
                obj:setWeaponStorage(weapon_type, max_stock)
            end
        end
        repaired = true
    end
    if isObjectType(obj, "PlayerSpaceship") then
        local template = __ship_templates[obj:getTypeName()]
        if template ~= nil and template.__type == "playership" then
            if template.science_scanner then obj:setCanScan(true) else obj:setCanScan(false) end
            if template.hacking_device then obj:setCanHack(true) else obj:setCanHack(false) end
            if template.scan_probe_launcher then
                obj:setCanLaunchProbe(true)
                local max_probes = obj:getMaxScanProbeCount()
                if type(max_probes) == "number" and max_probes > 0 then
                    obj:setScanProbeCount(max_probes)
                end
            else
                obj:setCanLaunchProbe(false)
            end
            if template.combat_maneuvering_thrusters then
                obj:setCanCombatManeuver(true)
            else
                obj:setCanCombatManeuver(false)
            end
            if template.self_destruct then obj:setCanSelfDestruct(true) else obj:setCanSelfDestruct(false) end
        end
        repaired = true
    end
    return repaired
end

local function templateIsCarrier(template)
    if template.docking_bay == nil then return false end
    if template.docking_bay.internal_dock_classes ~= nil then
        local starfighter_class = _("class", "Starfighter")
        for _, dock_class in ipairs(template.docking_bay.internal_dock_classes) do
            if dock_class == starfighter_class then return true end
        end
    end
    if template.docking_port ~= nil and template.docking_port.dock_subclass == _("subclass", "Carrier") then
        return true
    end
    return false
end

local function templateIsFighter(template)
    if template.docking_port == nil then return false end
    local dock_class = template.docking_port.dock_class
    if dock_class == _("class", "Starfighter") then return true end
    if dock_class == _("class", "Exuari") then
        local dock_subclass = template.docking_port.dock_subclass
        if dock_subclass ~= _("subclass", "Artillery")
            and dock_subclass ~= _("subclass", "Striker")
            and dock_subclass ~= _("subclass", "Frigate")
            and dock_subclass ~= _("subclass", "Carrier")
        then
            return true
        end
    end
    return false
end

local function getFleetRoleKey(template)
    if template.docking_port == nil then return "support" end
    local dock_class = template.docking_port.dock_class
    local dock_subclass = template.docking_port.dock_subclass
    if dock_class == _("class", "Starfighter") then return "strike" end
    if dock_class == _("class", "Frigate") then
        if dock_subclass == _("subclass", "Light transport") then return "support" end
        return "frigate"
    end
    if dock_class == _("class", "Corvette") then
        if dock_subclass == _("subclass", "Freighter")
            or dock_subclass == _("subclass", "Support")
        then
            return "support"
        end
        return "corvette"
    end
    if dock_class == _("class", "Dreadnought") then return "capital" end
    if dock_class == _("class", "Satellite") then return "support" end
    if dock_class == _("class", "Exuari") then
        if dock_subclass == _("subclass", "Carrier") then return "carrier" end
        if dock_subclass == _("subclass", "Frigate")
            or dock_subclass == _("subclass", "Artillery")
        then
            return "frigate"
        end
        return "strike"
    end
    return "support"
end

local function populateCpuTemplates()
    local result = {}
    if __ship_templates ~= nil then
        for key, template in pairs(__ship_templates) do
            if (template.__type == nil or template.__type == "ship") and not template.__hidden then
                table.insert(result, {
                    key = key,
                    role = getFleetRoleKey(template),
                    is_carrier = templateIsCarrier(template),
                    is_fighter = templateIsFighter(template),
                })
            end
        end
    end
    table.sort(result, function(a, b) return a.key < b.key end)
    state.cpu_templates = result
end

local function getFleetTemplatePool(role_key)
    local pool = {}
    for _, entry in ipairs(state.cpu_templates) do
        if role_key == "mixed" then
            if entry.role ~= "capital" and entry.role ~= "carrier" and entry.role ~= "support" then
                table.insert(pool, entry.key)
            end
        elseif role_key == "carrier" then
            if entry.is_carrier then
                table.insert(pool, entry.key)
            end
        elseif entry.role == role_key then
            table.insert(pool, entry.key)
        end
    end
    if #pool == 0 then
        for _, entry in ipairs(state.cpu_templates) do
            table.insert(pool, entry.key)
        end
    end
    return pool
end

local function getFighterTemplatePool()
    local pool = {}
    for _, entry in ipairs(state.cpu_templates) do
        if entry.is_fighter then
            table.insert(pool, entry.key)
        end
    end
    if #pool == 0 then
        for _, entry in ipairs(state.cpu_templates) do
            if entry.role == "strike" then
                table.insert(pool, entry.key)
            end
        end
    end
    return pool
end

local function shuffledCopy(list)
    local copy = {}
    for i, value in ipairs(list) do
        copy[i] = value
    end
    for i = #copy, 2, -1 do
        local j = math.random(1, i)
        copy[i], copy[j] = copy[j], copy[i]
    end
    return copy
end

local function pickFleetTemplates(pool, count)
    local picks = {}
    local available = {}
    while #picks < count do
        if #available == 0 then
            available = shuffledCopy(pool)
            if #available == 0 then break end
        end
        picks[#picks+1] = table.remove(available)
    end
    return picks
end

local function getFormationOffset(formation_key, index, count)
    if formation_key == "wedge" then
        if index == 0 then return 0, 0 end
        local row = math.ceil(index / 2)
        local side = 1
        if index % 2 == 1 then side = -1 end
        return -row * 0.8, side * row
    elseif formation_key == "line" then
        return 0, index - (count - 1) / 2
    elseif formation_key == "column" then
        return -index * 1.2, 0
    elseif formation_key == "box" then
        local cols = math.ceil(math.sqrt(count))
        local rows = math.ceil(count / cols)
        local col = index % cols
        local row = math.floor(index / cols)
        return -(row - (rows - 1) / 2) * 1.2, (col - (cols - 1) / 2) * 1.2
    end
    return 0, 0
end

local function getLeadShipIndex(formation_key, count)
    if count <= 1 or formation_key == "none" or formation_key == "scatter" then
        return 1
    end
    local lead_index = 1
    local best_forward = nil
    local best_lateral_abs = nil
    for index = 1, count do
        local forward_units, lateral_units = getFormationOffset(formation_key, index - 1, count)
        local lateral_abs = math.abs(lateral_units)
        if best_forward == nil
            or forward_units > best_forward + 0.0001
            or (math.abs(forward_units - best_forward) <= 0.0001 and lateral_abs < best_lateral_abs)
        then
            lead_index = index
            best_forward = forward_units
            best_lateral_abs = lateral_abs
        end
    end
    return lead_index
end

local function buildCarrierFleetTemplates(count, lead_index)
    local carriers = getFleetTemplatePool("carrier")
    local fighters = getFighterTemplatePool()
    if #carriers == 0 or #fighters == 0 then
        return {}
    end
    local carrier_name = carriers[math.random(1, #carriers)]
    local fighter_names = pickFleetTemplates(fighters, count - 1)
    local result = {}
    local fighter_index = 1
    for index = 1, count do
        if index == lead_index then
            result[#result+1] = carrier_name
        elseif fighter_names[fighter_index] ~= nil then
            result[#result+1] = fighter_names[fighter_index]
            fighter_index = fighter_index + 1
        end
    end
    return result
end

local function spawnFleet(cx, cy)
    local faction = factions[state.fleet_faction_index]
    local role = fleet_roles[state.fleet_role_index]
    local count = spawn_counts[state.fleet_count_index]
    local formation = fleet_formations[state.fleet_formation_index]
    local order = fleet_orders[state.fleet_order_index]
    local lead_index = getLeadShipIndex(formation.key, count)
    local template_names
    if role.key == "carrier" then
        template_names = buildCarrierFleetTemplates(count, lead_index)
    else
        template_names = pickFleetTemplates(getFleetTemplatePool(role.key), count)
    end
    if #template_names == 0 then
        addGMMessage(_("msgGM", "No CPU ship templates are available for this fleet role."))
        fleetSpawnerMenu()
        return
    end
    local fleet_heading = random(0, 360)
    local scatter_radius = fleet_spacing * math.max(2, math.ceil(math.sqrt(#template_names)))
    local entries = {}
    for index, template_name in ipairs(template_names) do
        local ship = CpuShip():setTemplate(template_name):setFaction(faction)
        local pos_x, pos_y = cx, cy
        local ship_heading = fleet_heading
        local forward_units, lateral_units = nil, nil
        if formation.key == "scatter" then
            local angle = random(0, 360)
            local distance_from_center = math.sqrt(math.random()) * scatter_radius
            local ox, oy = vectorFromAngle(angle, distance_from_center)
            pos_x, pos_y = cx + ox, cy + oy
            ship_heading = random(0, 360)
        elseif formation.key ~= "none" then
            forward_units, lateral_units = getFormationOffset(formation.key, index - 1, #template_names)
            local forward_x, forward_y = vectorFromAngle(fleet_heading, forward_units * fleet_spacing, true)
            local right_x, right_y = vectorFromAngle(fleet_heading + 90, lateral_units * fleet_spacing, true)
            pos_x = cx + forward_x + right_x
            pos_y = cy + forward_y + right_y
        end
        ship:setPosition(pos_x, pos_y)
        ship:setHeading(ship_heading)
        entries[#entries+1] = {
            ship = ship,
            x = pos_x,
            y = pos_y,
            heading = ship_heading,
            forward_units = forward_units,
            lateral_units = lateral_units,
        }
    end

    local function applyOrder(ship)
        if order.key == "roaming" then
            ship:orderRoaming()
        elseif order.key == "defend" then
            ship:orderDefendLocation(cx, cy)
        elseif order.key == "stand" then
            ship:orderStandGround()
        elseif order.key == "idle" then
            ship:orderIdle()
        end
    end

    if formation.key == "none" then
        for _, entry in ipairs(entries) do
            applyOrder(entry.ship)
        end
    else
        local lead = entries[lead_index]
        applyOrder(lead.ship)
        for index, entry in ipairs(entries) do
            if index ~= lead_index then
                local offset_forward, offset_lateral
                if formation.key == "scatter" then
                    local dx = entry.x - lead.x
                    local dy = entry.y - lead.y
                    local forward_x, forward_y = vectorFromAngle(lead.heading, 1, true)
                    local right_x, right_y = vectorFromAngle(lead.heading + 90, 1, true)
                    offset_forward = dx * forward_x + dy * forward_y
                    offset_lateral = dx * right_x + dy * right_y
                else
                    offset_forward = (entry.forward_units - lead.forward_units) * fleet_spacing
                    offset_lateral = (entry.lateral_units - lead.lateral_units) * fleet_spacing
                end
                entry.ship:orderFlyFormation(lead.ship, offset_forward, offset_lateral)
            end
        end
    end

    local message = string.format(
        _("msgGM", "Spawned fleet of %d ship(s) at %.0f, %.0f.\nFaction: %s\nRole: %s\nFormation: %s\nOrders: %s"),
        #entries, cx, cy, faction, _("buttonGM", role.label), _("buttonGM", formation.label), _("buttonGM", order.label)
    )
    if formation.key ~= "none" or role.key == "carrier" then
        message = string.format(_("msgGM", "%s\nLead: %s"), message, entries[lead_index].ship:getCallSign())
    end
    addGMMessage(message)
    fleetSpawnerMenu()
end

local function spawnFleetAtClick()
    local faction = factions[state.fleet_faction_index]
    local role = fleet_roles[state.fleet_role_index]
    local count = spawn_counts[state.fleet_count_index]
    local formation = fleet_formations[state.fleet_formation_index]
    local order = fleet_orders[state.fleet_order_index]
    beginClickPlacement(
        string.format(
            _("msgGM", "Click the GM map to spawn a fleet.\nFleet: %d x %s (%s)\nFormation: %s\nOrders: %s"),
            count, _("buttonGM", role.label), faction, _("buttonGM", formation.label), _("buttonGM", order.label)
        ),
        function(x, y)
            spawnFleet(x, y)
        end,
        fleetSpawnerMenu
    )
end

local function getShipControlCode(ship)
    if ship.components ~= nil and ship.components.player_control ~= nil then
        return ship.components.player_control.control_code
    end
    return ship.control_code
end

local function setShipControlCode(ship, code)
    ship.control_code = code
    ship:setControlCode(code)
end

local function generateControlCode(used_codes)
    local characters = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"
    local code
    repeat
        local parts = {}
        for i = 1, 8 do
            local index = math.random(1, #characters)
            parts[i] = string.sub(characters, index, index)
        end
        code = table.concat(parts)
    until not used_codes[code]
    used_codes[code] = true
    return code
end

local function listControlCodes()
    local active_ships = getActivePlayerShips()
    if #active_ships == 0 then
        addGMMessage(_("msgGM", "There are no active player ships."))
        return
    end
    local entries = {}
    local code_count = 0
    for ship_index = 1, #active_ships do
        local ship = active_ships[ship_index]
        local code = getShipControlCode(ship)
        if code == "" then code = nil end
        if code ~= nil then code_count = code_count + 1 end
        entries[#entries+1] = {
            name = ship:getCallSign(),
            code = code,
            faction = ship:getFaction(),
        }
    end
    table.sort(entries, function(a, b) return a.name < b.name end)
    local lines = {}
    if code_count == #entries then
        lines[#lines+1] = string.format(_("msgGM", "%d player ships and their control codes:"), #entries)
    elseif code_count == 0 then
        lines[#lines+1] = string.format(_("msgGM", "%d player ships, none have control codes:"), #entries)
    else
        lines[#lines+1] = string.format(_("msgGM", "Player ships and their control codes (%d/%d set):"), code_count, #entries)
    end
    for entry_index = 1, #entries do
        local entry = entries[entry_index]
        local faction = entry.faction
        if faction == nil or faction == "" then faction = "?" end
        if entry.code ~= nil then
            lines[#lines+1] = string.format(_("msgGM", "%s: %s (%s)"), entry.name, entry.code, faction)
        else
            lines[#lines+1] = string.format(_("msgGM", "%s: <none> (%s)"), entry.name, faction)
        end
    end
    addGMMessage(table.concat(lines, "\n"))
    log(table.concat(lines, "\n"))
end

local function addMissingControlCodes()
    local active_ships = getActivePlayerShips()
    if #active_ships == 0 then
        addGMMessage(_("msgGM", "There are no active player ships."))
        return
    end
    local used_codes = {}
    for ship_index = 1, #active_ships do
        local ship = active_ships[ship_index]
        local code = getShipControlCode(ship)
        if code ~= nil and code ~= "" then
            used_codes[string.upper(code)] = true
        end
    end
    local assigned = 0
    for ship_index = 1, #active_ships do
        local ship = active_ships[ship_index]
        local code = getShipControlCode(ship)
        if code == nil or code == "" then
            setShipControlCode(ship, generateControlCode(used_codes))
            assigned = assigned + 1
        end
    end
    if assigned == 0 then
        addGMMessage(_("msgGM", "All active player ships already have control codes."))
    end
    listControlCodes()
end

local function clearAllControlCodes()
    local active_ships = getActivePlayerShips()
    if #active_ships == 0 then
        addGMMessage(_("msgGM", "There are no active player ships."))
        return
    end
    local cleared = 0
    for ship_index = 1, #active_ships do
        local ship = active_ships[ship_index]
        local code = getShipControlCode(ship)
        if code ~= nil and code ~= "" then cleared = cleared + 1 end
        setShipControlCode(ship, "")
    end
    if cleared == 0 then
        addGMMessage(_("msgGM", "No active player ships had control codes. Nothing cleared."))
    else
        addGMMessage(string.format(_("msgGM", "Cleared control codes from %d player ship(s)."), cleared))
    end
end

local function showPlayerShips()
    local active_ships = getActivePlayerShips()
    if #active_ships == 0 then
        addGMMessage(_("msgGM", "There are no active player ships."))
        return
    end
    local lines = {string.format(_("msgGM", "%d active player ships:"), #active_ships)}
    for _, ship in ipairs(active_ships) do
        lines[#lines+1] = describeObject(ship)
    end
    addGMMessage(table.concat(lines, "\n"))
end

local function changeSelectedReputation(amount)
    local selected = validSelection()
    if #selected == 0 then
        addGMMessage(_("msgGM", "No objects selected. Select one or more entities with a faction on the GM screen first."))
        return
    end
    local seen_factions = {}
    local lines = {}
    for selected_index = 1, #selected do
        local obj = selected[selected_index]
        local faction = obj:getFaction()
        if faction ~= nil and faction ~= "" and not seen_factions[faction] then
            seen_factions[faction] = true
            if amount > 0 then
                obj:addReputationPoints(amount)
                lines[#lines+1] = string.format(
                    _("msgGM", "%s reputation is now %d."),
                    faction, math.floor(obj:getReputationPoints())
                )
            else
                if obj:takeReputationPoints(-amount) then
                    lines[#lines+1] = string.format(
                        _("msgGM", "%s reputation is now %d."),
                        faction, math.floor(obj:getReputationPoints())
                    )
                else
                    lines[#lines+1] = string.format(
                        _("msgGM", "%s does not have enough reputation to deduct %d."),
                        faction, -amount
                    )
                end
            end
        end
    end
    if #lines == 0 then
        addGMMessage(_("msgGM", "No selected objects have a faction to change reputation for."))
        return
    end
    addGMMessage(table.concat(lines, "\n"))
end

local function repairAndResupplyPlayers()
    local active_ships = getActivePlayerShips()
    if #active_ships == 0 then
        addGMMessage(_("msgGM", "There are no active player ships to repair and resupply."))
        return
    end
    local repaired_count = 0
    for _, ship in ipairs(active_ships) do
        if repairEntity(ship) then repaired_count = repaired_count + 1 end
    end
    addGMMessage(string.format(_("msgGM", "Repaired and resupplied %d player ship(s)."), repaired_count))
end

local function spawnStations(cx, cy)
    local template = station_templates[state.station_template_index]
    local faction = factions[state.station_faction_index]
    local count = spawn_counts[state.station_count_index]
    local station_spacing = station_spacings[state.station_spacing_index]
    local radius = 0
    if count > 1 then
        -- Chord between adjacent stations: 2 * radius * sin(pi / count) = station_spacing.distance.
        radius = station_spacing.distance / (2 * math.sin(math.pi / count))
    end
    local start_angle = random(0, 360)
    local spawned = 0
    for index = 0, count - 1 do
        local angle = start_angle + index * 360 / count
        local offset_x, offset_y = vectorFromAngle(angle, radius)
        SpaceStation()
            :setTemplate(template)
            :setFaction(faction)
            :setRotation(random(0, 360))
            :setPosition(cx + offset_x, cy + offset_y)
        spawned = spawned + 1
    end
    addGMMessage(string.format(
        _("msgGM", "Spawned %d %s station(s) for %s around %.0f, %.0f; adjacent stations are %s apart."),
        spawned, template, faction, cx, cy, station_spacing.label
    ))
    return spawned
end

local function spawnStationsAtClick()
    local template = station_templates[state.station_template_index]
    local faction = factions[state.station_faction_index]
    local count = spawn_counts[state.station_count_index]
    local spacing = station_spacings[state.station_spacing_index]
    beginClickPlacement(
        string.format(
            _("msgGM", "Click the GM map to place %d %s station(s) around the clicked point for %s; adjacent stations will be %s apart."),
            count, template, faction, spacing.label
        ),
        function(x, y)
            spawnStations(x, y)
            stationMenu()
        end,
        stationMenu
    )
end

local function placeAsteroidFieldAtClick()
    local field = field_sizes[state.field_size_index]
    local label = _("buttonGM", field.label)
    beginClickPlacement(
        string.format(_("msgGM", "Click the GM map to place a %s asteroid field."), label),
        function(cx, cy)
            for _ = 1, field.asteroids do
                local x, y = randomPointInRadius(cx, cy, field.radius)
                Asteroid():setPosition(x, y):setSize(random(100, 500))
            end
            for _ = 1, field.visuals do
                local x, y = randomPointInRadius(cx, cy, field.radius)
                VisualAsteroid():setPosition(x, y):setSize(random(100, 500))
            end
            addGMMessage(string.format(
                _("msgGM", "Placed a %s asteroid field at %.0f, %.0f: %d asteroids and %d visual asteroids."),
                label, cx, cy, field.asteroids, field.visuals
            ))
            terrainMenu()
        end,
        terrainMenu
    )
end

local function placeNebulaClusterAtClick()
    local field = field_sizes[state.field_size_index]
    local label = _("buttonGM", field.label)
    beginClickPlacement(
        string.format(_("msgGM", "Click the GM map to place a %s nebula cluster."), label),
        function(cx, cy)
            for _ = 1, field.nebulae do
                local x, y = randomPointInRadius(cx, cy, field.radius)
                Nebula():setPosition(x, y)
            end
            addGMMessage(string.format(
                _("msgGM", "Placed a %s nebula cluster at %.0f, %.0f with %d nebulae."),
                label, cx, cy, field.nebulae
            ))
            terrainMenu()
        end,
        terrainMenu
    )
end

local function spawnMinefield(start_x, start_y, end_x, end_y)
    local dx = end_x - start_x
    local dy = end_y - start_y
    local length = math.sqrt(dx * dx + dy * dy)
    if length < 1 then
        addGMMessage(_("msgGM", "Minefield start and end points must be different."))
        return 0
    end
    local direction_x = dx / length
    local direction_y = dy / length
    local perpendicular_x = -direction_y
    local perpendicular_y = direction_x
    local intervals = math.max(1, math.ceil(length / minefield_max_mine_spacing))
    local row_count = field_sizes[state.field_size_index].minefield_rows
    local mine_count = 0
    for point_index = 0, intervals do
        local fraction = point_index / intervals
        local center_x = start_x + dx * fraction
        local center_y = start_y + dy * fraction
        for row_index = 0, row_count - 1 do
            local row_offset = (row_index - (row_count - 1) / 2) * minefield_row_separation
            local mine_x = center_x + perpendicular_x * row_offset
            local mine_y = center_y + perpendicular_y * row_offset
            Mine():setPosition(mine_x, mine_y)
            mine_count = mine_count + 1
        end
    end
    addGMMessage(string.format(
        _("msgGM", "Placed a minefield of %d mines in %d row(s) between %.0f, %.0f and %.0f, %.0f.\nRow length: %.1fU. Mine spacing along rows: %.2fU. Row separation: %.1fU."),
        mine_count, row_count, start_x, start_y, end_x, end_y,
        length / 1000, (length / intervals) / 1000, minefield_row_separation / 1000
    ))
    return mine_count
end

local function placeMinefieldAtClick()
    beginClickPlacement(
        _("msgGM", "Click the GM map to set where the minefield begins."),
        function(start_x, start_y)
            beginClickPlacement(
                _("msgGM", "Click the GM map to set where the minefield ends."),
                function(end_x, end_y)
                    spawnMinefield(start_x, start_y, end_x, end_y)
                    terrainMenu()
                end,
                terrainMenu
            )
        end,
        terrainMenu
    )
end

local function inspectSelection()
    local selected = validSelection()
    if #selected == 0 then
        addGMMessage(_("msgGM", "No objects selected. Select one or more objects on the GM screen first."))
        return
    end
    local lines = {string.format(_("msgGM", "Selected objects (%d):"), #selected)}
    local limit = math.min(#selected, 20)
    for i = 1, limit do
        lines[#lines+1] = describeObject(selected[i])
    end
    if #selected > limit then
        lines[#lines+1] = string.format(_("msgGM", "... and %d more object(s)."), #selected - limit)
    end
    addGMMessage(table.concat(lines, "\n"))
end

local function repairSelection()
    local selected = validSelection()
    if #selected == 0 then
        addGMMessage(_("msgGM", "No objects selected. Select one or more objects on the GM screen first."))
        return
    end
    local repaired_count = 0
    for _, obj in ipairs(selected) do
        if repairEntity(obj) then repaired_count = repaired_count + 1 end
    end
    if repaired_count == 0 then
        addGMMessage(_("msgGM", "No repairable objects in the selection."))
    else
        addGMMessage(string.format(_("msgGM", "Repaired and resupplied %d selected object(s)."), repaired_count))
    end
end

local function moveSelectionToClick()
    local selected = validSelection()
    if #selected == 0 then
        addGMMessage(_("msgGM", "No objects selected. Select one or more objects on the GM screen first."))
        return
    end
    local entries = {}
    local sum_x, sum_y = 0, 0
    for _, obj in ipairs(selected) do
        local x, y = obj:getPosition()
        entries[#entries+1] = {obj = obj, x = x, y = y}
        sum_x = sum_x + x
        sum_y = sum_y + y
    end
    local center_x = sum_x / #selected
    local center_y = sum_y / #selected
    for _, entry in ipairs(entries) do
        entry.dx = entry.x - center_x
        entry.dy = entry.y - center_y
    end
    beginClickPlacement(
        _("msgGM", "Click the GM map to move the selected objects there."),
        function(target_x, target_y)
            local moved = 0
            for _, entry in ipairs(entries) do
                if entry.obj:isValid() then
                    entry.obj:setPosition(target_x + entry.dx, target_y + entry.dy)
                    moved = moved + 1
                end
            end
            addGMMessage(string.format(_("msgGM", "Moved %d selected object(s)."), moved))
            selectionMenu()
        end,
        selectionMenu
    )
end

local function destroySelection()
    local selected = validSelection()
    if #selected == 0 then
        addGMMessage(_("msgGM", "No objects selected. Select one or more objects on the GM screen first."))
        return
    end
    local destroyed = 0
    for _, obj in ipairs(selected) do
        if obj:isValid() then
            obj:destroy()
            destroyed = destroyed + 1
        end
    end
    addGMMessage(string.format(_("msgGM", "Destroyed %d selected object(s)."), destroyed))
    selectionMenu()
end

local function showScenarioStatus()
    local objects = getAllObjects()
    local cpu_ships, stations, other_objects = 0, 0, 0
    for _, obj in ipairs(objects) do
        if isObjectType(obj, "CpuShip") then
            cpu_ships = cpu_ships + 1
        elseif isObjectType(obj, "SpaceStation") then
            stations = stations + 1
        elseif not isObjectType(obj, "PlayerSpaceship") then
            other_objects = other_objects + 1
        end
    end
    local active_ships = getActivePlayerShips()
    local lines = {
        string.format(_("msgGM", "Scenario time: %s"), formatTime(getScenarioTime())),
        string.format(_("msgGM", "Active player ships: %d"), #active_ships),
        string.format(_("msgGM", "All objects: %d"), #objects),
        string.format(_("msgGM", "  CPU ships: %d"), cpu_ships),
        string.format(_("msgGM", "  Stations: %d"), stations),
        string.format(_("msgGM", "  Other objects/terrain: %d"), other_objects),
    }
    addGMMessage(table.concat(lines, "\n"))
end

local function deleteUnselectedObjects()
    local selected = validSelection()
    local destroyed = 0
    for _, obj in ipairs(getAllObjects()) do
        if obj:isValid() and not isObjectType(obj, "PlayerSpaceship") then
            local is_selected = false
            for _, selected_obj in ipairs(selected) do
                if obj == selected_obj then
                    is_selected = true
                    break
                end
            end
            if not is_selected then
                obj:destroy()
                destroyed = destroyed + 1
            end
        end
    end
    addGMMessage(string.format(
        _("msgGM", "Destroyed %d unselected object(s). Selected objects and player ships were kept."),
        destroyed
    ))
    selectionMenu()
end

local function clearNonPlayerObjects()
    local destroyed = 0
    for _, obj in ipairs(getAllObjects()) do
        if obj:isValid() and not isObjectType(obj, "PlayerSpaceship") then
            obj:destroy()
            destroyed = destroyed + 1
        end
    end
    addGMMessage(string.format(
        _("msgGM", "Destroyed %d non-player object(s). Player ships were kept."),
        destroyed
    ))
end

function mainGMButtons()
    cancelPlacement()
    clearGMFunctions()
    addGMFunction(_("buttonGM", "Spawn entities >"), spawnMenu)
    addGMFunction(_("buttonGM", "Player ships >"), playerShipsMenu)
    addGMFunction(_("buttonGM", "Modify selection >"), selectionMenu)
    addGMFunction(_("buttonGM", "Scenario tools >"), scenarioMenu)
    addGMFunction(_("buttonGM", "Help >"), helpMenu)
end

spawnMenu = function()
    cancelPlacement()
    clearGMFunctions()
    addGMFunction(_("buttonGM", "< Main"), mainGMButtons)
    addGMFunction(_("buttonGM", "Spawn stations >"), stationMenu)
    addGMFunction(_("buttonGM", "Spawn fleet >"), fleetSpawnerMenu)
    addGMFunction(_("buttonGM", "Spawn terrain >"), terrainMenu)
end

fleetSpawnerMenu = function()
    cancelPlacement()
    clearGMFunctions()
    addGMFunction(_("buttonGM", "< Spawn entities"), spawnMenu)
    local faction = factions[state.fleet_faction_index]
    addGMFunction(string.format(_("buttonGM", "Faction: %s"), faction), function()
        state.fleet_faction_index = state.fleet_faction_index % #factions + 1
        fleetSpawnerMenu()
    end)
    local role = fleet_roles[state.fleet_role_index]
    local pool_count = #getFleetTemplatePool(role.key)
    addGMFunction(string.format(_("buttonGM", "Role: %s (%d types)"), _("buttonGM", role.label), pool_count), function()
        state.fleet_role_index = state.fleet_role_index % #fleet_roles + 1
        fleetSpawnerMenu()
    end)
    local count = spawn_counts[state.fleet_count_index]
    addGMFunction(string.format(_("buttonGM", "Size: %d ship(s)"), count), function()
        state.fleet_count_index = state.fleet_count_index % #spawn_counts + 1
        fleetSpawnerMenu()
    end)
    local formation = fleet_formations[state.fleet_formation_index]
    addGMFunction(string.format(_("buttonGM", "Formation: %s"), _("buttonGM", formation.label)), function()
        state.fleet_formation_index = state.fleet_formation_index % #fleet_formations + 1
        fleetSpawnerMenu()
    end)
    local order = fleet_orders[state.fleet_order_index]
    addGMFunction(string.format(_("buttonGM", "Orders: %s"), _("buttonGM", order.label)), function()
        state.fleet_order_index = state.fleet_order_index % #fleet_orders + 1
        fleetSpawnerMenu()
    end)
    addGMFunction(_("buttonGM", "Spawn fleet"), spawnFleetAtClick)
end

stationMenu = function()
    cancelPlacement()
    clearGMFunctions()
    addGMFunction(_("buttonGM", "< Spawn entities"), spawnMenu)
    local template = station_templates[state.station_template_index]
    addGMFunction(string.format(_("buttonGM", "Template: %s"), template), function()
        state.station_template_index = state.station_template_index % #station_templates + 1
        stationMenu()
    end)
    local faction = factions[state.station_faction_index]
    addGMFunction(string.format(_("buttonGM", "Faction: %s"), faction), function()
        state.station_faction_index = state.station_faction_index % #factions + 1
        stationMenu()
    end)
    local count = spawn_counts[state.station_count_index]
    addGMFunction(string.format(_("buttonGM", "Number: %d station(s)"), count), function()
        state.station_count_index = state.station_count_index % #spawn_counts + 1
        stationMenu()
    end)
    local spacing = station_spacings[state.station_spacing_index]
    addGMFunction(string.format(_("buttonGM", "Spacing: %s"), spacing.label), function()
        state.station_spacing_index = state.station_spacing_index % #station_spacings + 1
        stationMenu()
    end)
    addGMFunction(_("buttonGM", "Spawn stations"), spawnStationsAtClick)
end

terrainMenu = function()
    cancelPlacement()
    clearGMFunctions()
    addGMFunction(_("buttonGM", "< Spawn entities"), spawnMenu)
    local field = field_sizes[state.field_size_index]
    addGMFunction(string.format(_("buttonGM", "Field size: %s"), _("buttonGM", field.label)), function()
        state.field_size_index = state.field_size_index % #field_sizes + 1
        terrainMenu()
    end)
    addGMFunction(_("buttonGM", "Asteroid field"), placeAsteroidFieldAtClick)
    addGMFunction(_("buttonGM", "Nebula cluster"), placeNebulaClusterAtClick)
    addGMFunction(_("buttonGM", "Minefield"), placeMinefieldAtClick)
end

playerShipsMenu = function()
    cancelPlacement()
    clearGMFunctions()
    addGMFunction(_("buttonGM", "< Main"), mainGMButtons)
    addGMFunction(_("buttonGM", "List player ships"), showPlayerShips)
    addGMFunction(_("buttonGM", "Repair/supply players"), repairAndResupplyPlayers)
    addGMFunction(_("buttonGM", "+50 reputation"), function() changeSelectedReputation(50) end)
    addGMFunction(_("buttonGM", "-50 reputation"), function() changeSelectedReputation(-50) end)
    addGMFunction(_("buttonGM", "Control codes >"), controlCodesMenu)
end

controlCodesMenu = function()
    cancelPlacement()
    clearGMFunctions()
    addGMFunction(_("buttonGM", "< Player ships"), playerShipsMenu)
    addGMFunction(_("buttonGM", "List control codes"), listControlCodes)
    addGMFunction(_("buttonGM", "Add control codes"), addMissingControlCodes)
    addGMFunction(_("buttonGM", "Clear control codes"), clearAllControlCodes)
end

selectionMenu = function()
    cancelPlacement()
    clearGMFunctions()
    addGMFunction(_("buttonGM", "< Main"), mainGMButtons)
    addGMFunction(_("buttonGM", "Inspect selection"), inspectSelection)
    addGMFunction(_("buttonGM", "Repair/supply selection"), repairSelection)
    addGMFunction(_("buttonGM", "Move selection"), moveSelectionToClick)
    addGMFunction(_("buttonGM", "Destroy selection >"), confirmDestroySelectedMenu)
    addGMFunction(_("buttonGM", "Destroy unselected >"), confirmDestroyUnselectedMenu)
end

confirmDestroySelectedMenu = function()
    cancelPlacement()
    clearGMFunctions()
    addGMFunction(_("buttonGM", "< Modify selection"), selectionMenu)
    addGMFunction(_("buttonGM", "Confirm: Destroy select."), destroySelection)
end

confirmDestroyUnselectedMenu = function()
    cancelPlacement()
    clearGMFunctions()
    addGMFunction(_("buttonGM", "< Modify selection"), selectionMenu)
    addGMFunction(_("buttonGM", "Confirm: Destroy unselect."), deleteUnselectedObjects)
end

scenarioMenu = function()
    cancelPlacement()
    clearGMFunctions()
    addGMFunction(_("buttonGM", "< Main"), mainGMButtons)
    addGMFunction(_("buttonGM", "Players win >"), playersVictoryConfirm)
    addGMFunction(_("buttonGM", "Other faction wins >"), factionVictoryMenu)
    addGMFunction(_("buttonGM", "Show scenario status"), showScenarioStatus)
    addGMFunction(_("buttonGM", "Clear non-player >"), confirmClearNonPlayerMenu)
end

confirmClearNonPlayerMenu = function()
    cancelPlacement()
    clearGMFunctions()
    addGMFunction(_("buttonGM", "< Scenario tools"), scenarioMenu)
    addGMFunction(_("buttonGM", "Confirm: clear non-players"), function()
        clearNonPlayerObjects()
        scenarioMenu()
    end)
end

playersVictoryConfirm = function()
    cancelPlacement()
    clearGMFunctions()
    addGMFunction(_("buttonGM", "< Scenario tools"), scenarioMenu)
    local faction = getPlayersFaction()
    addGMFunction(string.format(_("buttonGM", "Confirm: %s wins"), faction), function()
        victory(faction)
        addGMMessage(string.format(_("msgGM", "%s victory declared."), faction))
        mainGMButtons()
    end)
end

factionVictoryMenu = function()
    cancelPlacement()
    clearGMFunctions()
    addGMFunction(_("buttonGM", "< Scenario tools"), scenarioMenu)
    local faction = factions[state.victory_faction_index]
    addGMFunction(string.format(_("buttonGM", "Faction: %s"), faction), function()
        state.victory_faction_index = state.victory_faction_index % #factions + 1
        factionVictoryMenu()
    end)
    addGMFunction(string.format(_("buttonGM", "Confirm: %s wins"), faction), function()
        victory(faction)
        addGMMessage(string.format(_("msgGM", "%s victory declared."), faction))
        mainGMButtons()
    end)
end

function helpWhatIsThis()
    addGMMessage(_("msgGM", [[<h3>What is this?</>

The Scenario Toolkit is a sandbox scenario for building and testing EmptyEpsilon scenarios live from the GM screen.

Use the GM buttons on the left to spawn stations, fleets, terrain, and other entities, adjust player ships, modify selected objects, and declare victory or clear the map.

Anything you create here can be exported as Lua code for a scenario script. See <color=#C0C0FFFF>"Creating scenarios"</> and <color=#C0C0FFFF>"Copying Lua code"</> in the Help menu.

This scenario has no default victory or defeat conditions or timers, and the GM screen doesn't save changes.
]]))
    addGMMessage(_("msgGM", [[<h3>What is this?</>

You're looking at the <color=#C0C0FFFF>Game Master (GM) Screen</>. This shows the live state of the running game, and is available only from the server instance of EmptyEpsilon.

From this screen, you can see, edit, and control every entity that exists in the game world, pause the game, communicate with players, and copy parts of the game world to <color=#C0C0FFFF>Lua</>, the programming language used in scenario scripts.
]]))
    addGMMessage(_("msgGM", [[<h3>What is this?</>

It doesn't look like very much right now, however, because the game world is empty!

The empty grid in the background shows sectors as they appear on players' radar screens. It begins centered at the default origin point of the map, ner sector F5. If you create a new player ship from the ship selection screen, for example, it appears at these origin coordinates.
]]))
end

function helpCreatingEntities()
    addGMMessage(_("msgGM", [[<h3>Creating entities</>

An <color=#C0C0FFFF>Entity</> in EmptyEpsilon is anything that exists in a scenario. This includes things that don't show up on the map, like fighter ships docked inside of a carrier, or even science database entries and faction information.

The GM screen includes a <color=#C0C0FFFF>"Create..."</> button at the lower left. Click that to view a searchable menu of entity templates that you can use to spawn something in the game world.

Let's start by creating a player ship. Click the create button, and in the panel that appears, click the <color=#C0C0FFFF>"Player ship"</> button on the left side, and then click <color=#C0C0FFFF>"Atlantis"</> in the middle column. That displays the template's 3D model and a description in the right column.
]]))
    addGMMessage(_("msgGM", [[<h3>Creating entities</>

Click <color=#C0C0FFFF>"Atlantis"</> again. The panel goes away, replaced by a crosshair cursor, and the create button is now a cancel button.

When you click on the map, you'll place a new ship created from that template. Drag the cursor after clicking to set the ship's heading.

You can click again and again to continue placing ships of that template, or click the cancel button to stop.
]]))
    addGMMessage(_("msgGM", [[<h3>Creating entities</>

You've placed at least one player-controlled ship, but you can use the Create menu to place entities of many other types, including:

- <color=#C0C0FFFF>"CPU ships"</>, which are controlled by the game
- <color=#C0C0FFFF>"Stations"</>, stationary places to dock and resupply
- <color=#C0C0FFFF>"Various"</>, which includes terrain objects like asteroids, nebulae, wormholes, black holes, mines, and more
]]))
    addGMMessage(_("msgGM", [[<h3>Creating entities</>

The selector above those types sets the faction of any entities you place. A faction defines who's friendly or hostile to each other in the game.

In most scenarios, the player ship is in the Human Navy faction, and enemy ships are in factions hostile to the Human Navy, such as the <color=#FF0000FF>Kraylor</> or <color=#00FF00FF>Ghosts</>.

The GM screen communicates an entity's faction through its color. When you select an entity, the faction selector at the top left of the GM screen also changes to the selected entity's faction, and that entity's radar icon changes color accordingly.
]]))
    addGMMessage(_("msgGM", [[<h3>Creating entities</>

The create button is available on the GM screen regardless of the running scenario. But the GM screen can also have scenario-specific <color=#C0C0FFFF>GM functions</>, which appear as buttons along the left side of the screen.

The Scenario Toolbox provides several GM functions to help you quickly build a scenario.
]]))
    addGMMessage(_("msgGM", [[<h3>Creating entities</>

Use the <color=#C0C0FFFF>"Spawn entities"</> menu in the GM functions to quickly place groups of related entities:

- <color=#C0C0FFFF>"Spawn stations"</>: Place up to 12 space stations a defined distance from each other around a single point.
- <color=#C0C0FFFF>"Spawn fleet"</>: Place up to 12 ships of various related templates in a single-faction fleet, configured to fly in a formation with a leader and orders (or not, if you choose).
- <color=#C0C0FFFF>"Spawn terrain"</>: Place fields of many asteroids, nebulae, or mines of varying sizes with one or two clicks.

After clicking a spawn button, click the GM map to place the entities. The left buttons show "< Cancel placement" while placement is active.
]]))
end

function helpEditingEntities()
    addGMMessage(_("msgGM", [[<h3>Editing entities</>

An entity's properties are defined by its <color=#C0C0FFFF>components</>. For example, a ship has components for each of its systems, like its impulse engine component for propulsion, beam and missile components for its weapons, and hull component for its ability to take damage and be destroyed. For a ship to be controlled by a player ship, it must have the Player control component.

Almost every component has at least one member that defines some aspect of how it works. For example, the hull component defines its current and maximum hull points, whether the entity is destroyed when it runs out of hull points, and a timer for effects related to how recently it took damage.
]]))
    addGMMessage(_("msgGM", [[<h3>Editing entities</>

To view some of these details, you can select an entity by clicking it. (For large entities like nebulae, black holes, wormholes, and planets, click near its center point.) This displays a targeting reticule around the selected entity, and adds a list of notable properties to the top-right of the GM screen.

If you click one of the player ships you added to select it, you can see details like its position, callsign, faction, template type, shield strength, and hull points. You'll also see at least one new button at the bottom left, labeled <color=#C0C0FFFF>"Tweak"</>.

Click the tweak button to open that entity's tweaks panel, which has pages for many of its editable components.
]]))
-- TODO: Expand this when the tweaks panel covers all components, and especially when it has any form of inline help
    addGMMessage(_("msgGM", [[<h3>Editing entities</>

The tweaks panel has many, many features. To better understand many of these features, read the scripting reference document (script_reference.html) that comes with EmptyEpsilon. It covers how most of those features work in detail.
]]))
    addGMMessage(_("msgGM", [[<h3>Editing entities</>

You can also select multiple entities at once. If you do so, the selection's details show values for only the properties those entities have in common, and hide or show "*mixed*" for the rest. (The Tweak panel will edit only one entity in the selection, prioritizing player ships first, then other ships.)

- To clear your current selection, click on any empty part of the map.
- To select several objects at once, click and drag. You'll see a box on the screen, and you'll select every entity inside that box.
- Hold <color=#C0C0FFFF>Shift</> while clicking to add entities to the selection.
- Hold <color=#C0C0FFFF>Ctrl</> while clicking to select only ships and stations.
- Hold <color=#C0C0FFFF>Alt</> to select only entities of the faction shown in the faction selector.
]]))
    addGMMessage(_("msgGM", [[<h3>Editing entities</>

If you click and drag on a selected entity, you can move its position on the map. If you've selected multiple entities, you'll move all of them at once.

To delete the selected entities, press the <color=#C0C0FFFF>Delete</> key on your keyboard. Be careful, because this deletes all selected entities immediately and can't be undone!

You can also issue orders to selected CPU ships. Some general orders appear in an <color=#C0C0FFFF>"Orders"</> list at the bottom right of the screen. You can also order ships to move to, attack, defend, or dock with a target by right-clicking on the map.
]]))
    addGMMessage(_("msgGM", [[<h3>Editing entities</>

The Scenario Toolbox uniquely provides a "Modify selection" GM function menu, which includes tools that work on only the selected entities:

- <color=#C0C0FFFF>"Inspect selection"</>: List the position, faction, hull, and shields of all selected entities.
- <color=#C0C0FFFF>"Repair/supply selection"</>: Restore the hull, shields, systems, energy, and missile stocks of ships in the selection.
- <color=#C0C0FFFF>"Move selection"</>: Click a destination to instantly move all selected entities at once.
- <color=#C0C0FFFF>"Destroy selection/unselected"</>: Remove entities with an extra confirmation step.
]]))
    addGMMessage(_("msgGM", [[<h3>Editing entities</>

The Scenario Toolbox also provides a "Player ships" menu that lists all active player ships, repairs and resupplies them, adjusts reputation for selected objects' factions, and manages player ship control codes.

Control codes require players to enter a password before they can join a player ship. New player ships start without control codes by default.
]]))
end

function helpCreatingScenarios()
    addGMMessage(_("msgGM", [[<h3>Creating scenarios</>

As a game master, you can play simple games of EmptyEpsilon entirely from the GM screen by adding player ships, hostile ships, stations, and terrain. You can communicate your own rules and objectives to players by sending messages to players through:

- the <color=#C0C0FFFF>"Global message"</> button, which displays a banner on all player ships' main screen
- the <color=#C0C0FFFF>"Hail ship"</> button when a player ship is selected, which attempts to open comms with that ship's Relay officer
- the <color=#C0C0FFFF>"Intercept all comms"</> button, which converts any player attempt to open comms with a station or CPU ship into a live chat with the GM
]]))
    addGMMessage(_("msgGM", [[<h3>Creating scenarios</>

The Scenario Toolkit also provides GM functions in the "Scenario tools" menu:

- <color=#C0C0FFFF>"Players win"</> and <color=#C0C0FFFF>"Other faction wins"</> end the scenario by declaring a victorious faction.
- <color=#C0C0FFFF>"Show scenario status"</> displays the elapsed mission time, active player ship, and a count of all remaining entities on the map.
- <color=#C0C0FFFF>"Clear non-player"</> deletes all non-player entities, to clear and reset the map without disconnecting players from their current ships
]]))
    addGMMessage(_("msgGM", [[<h3>Creating scenarios</>

However, many people prefer to play scenarios from scripts. These scenarios can be fully scripted with no GM required to play, such as the Basic battle scenario, or partially scripted with GM functions.

Scenarios are Lua scripts in the <color=#C0C0FFFF>scripts/</> directory, such as <color=#C0C0FFFF>scenario_00_basic.lua</> or <color=#C0C0FFFF>scenario_10_empty.lua</>. When you start an EmptyEpsilon server, Lua files that start with <color=#C0C0FFFF>"scenario_"</> are added to the scenario selection list.

Each scenario script has:

- Header metadata comments, which set its name and category, and defines options specific to that scenario.
- An <color=#C0C0FFFF>init()</> function, which runs when the script is started.
- An <color=#C0C0FFFF>update()</> function, which runs each "tick" (many times per second) to update the game state.
]]))
    addGMMessage(_("msgGM", [[<h3>Creating scenarios</>

There are several ways to create a new scenario, but all of them require at least basic familiarity with the Lua scripting language.

The GM screen lets you visually place and modify entities, but you'll need a text editor and the included scripting reference (script_reference.html) to add other features, such as mission progression logic, scripted communications dialog with NPC entities, and victory/defeat conditions.

The easiest way to start is by copying and editing an existing scenario. For example, <color=#C0C0FFFF>scenario_10_empty.lua</> has no defined entities or logic, but has comments with examples of basic entity creation and functions. <color=#C0C0FFFF>scenario_00_basic.lua</> demonstrates more complex scripting features, like comms messages, GM functions, scenario options, and victory conditions.
]]))
end

function helpCopyingLuaCode()
    addGMMessage(_("msgGM", [[<h3>Copying Lua code</>

You can export your GM screen map layout as Lua API calls:

- <color=#C0C0FFFF>"Copy scenario"</> (or the <color=#C0C0FFFF>F5</> key) copies every exportable object.
- <color=#C0C0FFFF>"Copy selected"</> copies only the selected objects.

These buttons don't change the running scenario.

Paste the clipboard into your new scenario's <color=#C0C0FFFF>init()</> function, and when you launch your new scenario, it recreates the exported entities with any exported properties and locations.
]]))
    addGMMessage(_("msgGM", [[<h3>Copying Lua code</>

The generated lines use the same constructors and setters as scenario scripts, such as <color=#C0C0FFFF>SpaceStation():setTemplate("Medium Station"):setPosition(...)</>. They include positions, templates, factions, callsigns, hull/shield/missile changes, and most ship and AI order settings. Use the scripting reference to learn what each of these functions do.

Not every property or entity type can be exported. For example, some AI orders and custom scenario logic aren't copied and must be added in Lua.
]]))
    addGMMessage(_("msgGM", [[<h3>Copying Lua code</>

You can also run Lua code during the running game. Press the <color=#C0C0FFFF>tilde key (`)</> to open a Lua console over the top of the screen.

Click the bottom outlined row of the console to enter Lua code, the press <color=#C0C0FFFF>Enter</> or <color=#C0C0FFFF>Return</> on your keyboard to run it. The results appear in the log above that line.

You can select text in the log by clicking and dragging over the text, and you can copy text from it by pressing <color=#C0C0FFFF>Ctrl+C</>. You can also paste text into the editing row by pressing <color=#C0C0FFFF>Ctrl+V</>
]]))
end

helpMenu = function()
    cancelPlacement()
    clearGMFunctions()
    addGMFunction(_("buttonGM", "< Main"), mainGMButtons)
    addGMFunction(_("buttonGM", "What is this?"), helpWhatIsThis)
    addGMFunction(_("buttonGM", "Creating entities"), helpCreatingEntities)
    addGMFunction(_("buttonGM", "Editing entities"), helpEditingEntities)
    addGMFunction(_("buttonGM", "Creating scenarios"), helpCreatingScenarios)
    addGMFunction(_("buttonGM", "Copying Lua code"), helpCopyingLuaCode)
end

function init()
    populateCpuTemplates()
    mainGMButtons()
end

function update(delta)
    -- No victory condition, continue indefinitely
end
