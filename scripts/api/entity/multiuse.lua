local Entity = getLuaEntityFunctionTable()

-- Functions that have multiple implementations as a result of the old object code are here and interact with multiple components.

--- Sets this faction's internal string name, used to reference this faction regardless of EmptyEpsilon's language setting.
--- If no locale name is defined, this sets the locale name to the same value.
--- Example: faction:setName("USN")
--- Sets this ScienceDatabase entry's displayed name.
--- Example: entry:setName("Species")
function Entity:setName(name)
    if self.components.faction_info then
        self.components.faction_info.name = name
        __faction_info[name] = self
    end
    if self.components.science_database then
        self.components.science_database.name = name
    end
    return self
end

--- For factions, sets this faction's longform description as shown in its ScienceDatabase child entry.
--- Wrap the string in the _() function to make it available for translation.
--- For other entities, this works as setDescriptions, but sets the same description for both unscanned and scanned states.
--- For ship templates, see ShipTemplate:setDescription().
--- Examples:
--- faction:setDescription(_("The United Stellar Navy, or USN...")) -- sets a translatable description for this faction
--- Example: obj:setDescription("A refitted Atlantis X23 for more ...")
function Entity:setDescription(description)
    if self.components.faction_info then
        self.components.faction_info.description = description
    else
        self.components.science_description = {not_scanned=description, friend_or_foe_identified=description, simple_scan=description, full_scan=description}
    end
    return self
end

--- Sets this entity's radius across multiple components.
--- Default sizes vary by entity type. Asteroids default to random values between 110 and 130. Explosions default to 1.0.
--- This also sets radius values on other components:
--- - physics.size: Sets a circular collider to the given radius.
--- - avoid_object.range: Sets the avoidance range to 1.2x the given radius.
--- - mesh_render.scale: Attempts to convert the given radius to a mesh scale value that results in that world-space radius.
--- - billboard_render.size, gravity.range, radar_trace.radius, explosion_effect.size, explode_on_touch.blast_range: Sets to the given radius.
--- - planet_renderer: Equivalent to Entity:setPlanetRadius(radius)
--- To change the radius of only a specific component, instead modify its component member directly.
--- Examples: obj:setSize(150) -- sets the entity's size to 150
---           explosion:setSize(1000) -- sets the explosion radius to 1U
function Entity:setSize(radius)
    local comp = self.components

    -- Use Planet scale function
    if comp.planet_render then
        self:setPlanetRadius(radius)
        return self
    end

    -- Scale MeshRender radius by the same factor as the collision radius.
    local current_radius
    if comp.physics then
        if type(comp.physics.size) == "table" then
            current_radius = math.max(comp.physics.size[1], comp.physics.size[2]) * 0.5
        else
            current_radius = comp.physics.size
        end
    end

    if comp.mesh_render then
        if current_radius and current_radius > 0 then
            comp.mesh_render.scale = comp.mesh_render.scale * radius / current_radius
        else
            comp.mesh_render.scale = radius
        end
    end

    if comp.billboard_render then comp.billboard_render.size = radius end
    if comp.gravity then comp.gravity.range = radius end
    if comp.radar_trace then comp.radar_trace.radius = radius end
    if comp.physics then comp.physics.size = radius end
    if comp.avoid_object then comp.avoid_object.range = radius * 1.2 end
    if comp.explosion_effect then comp.explosion_effect.size = radius end
    if comp.explode_on_touch then comp.explode_on_touch.blast_range = radius end

    return self
end

--- Sets this entity's avoidance radius from its center. AI ships use this
--- radius for pathfinding around entities.
--- Avoidance distance is a radius regardless of the entity's physics shape.
--- Other functions, such as setSize() or type-specific sizing functions, might
--- also set this radius.
--- Example: obj:setAvoidanceRadius(500) -- AI ships will keep at least 0.5U distance
function Entity:setAvoidanceRadius(radius)
    if self.components.avoid_object then
        self.components.avoid_object.range=radius
    end
    return self
end

--- Returns this entity's avoidance radius from its center.
--- Example: obj:getAvoidanceRadius() -- returns 500 if the radius is 0.5U
function Entity:getAvoidanceRadius()
    if self.components.avoid_object then
        return self.components.avoid_object.range
    end
    return 0
end

--- Returns this entity's radius.
--- If the entity has a Physics component, this returns that value.
--- If not, this returns its MeshRender scale, which is a radius for meshes modeled at unit scale, or 100 by default.
--- Example: obj:getSize()
function Entity:getSize()
    local comp = self.components
    if comp.physics then return comp.physics.size end
    if comp.mesh_render then return comp.mesh_render.scale end
    return 100.0
end

--- Sets this ship's energy level.
--- Valid values are any greater than 0 and less than the energy capacity (getMaxEnergy()).
--- Invalid values are ignored.
--- CPU ships don't consume energy. Setting this value has no effect on their behavior or functionality.
--- For player ships, see setEnergyLevel().
--- Example: ship:setEnergy(1000) -- sets the ship's energy to 1000 if its capacity is 1000 or more
--- Sets the amount of energy recharged upon pickup when a player ship collides with this SupplyDrop.
--- Example: supply_drop:setEnergy(500)
function Entity:setEnergy(amount)
    if self.components.reactor then self.components.reactor.energy = amount end
    if self.components.pickup then self.components.pickup.give_energy = amount end
    return self
end

--- Returns this ship's weapons target.
--- For a CPU ship, this can differ from its orders target.
--- Example: target = ship:getTarget()
--- Returns this ScanProbe's target coordinates.
--- Example: targetX,targetY = probe:getTarget()
function Entity:getTarget()
    if self.components.weapons_target then
        return self.components.weapons_target.entity
    end
    if self.components.move_to then
        local target = self.components.move_to.target
        return target[1], target[2]
    end
    return nil
end

--- Returns this ScanProbe's owner entity.
--- Example: probe:getOwner()
function Entity:getOwner()
    if self.components.delayed_explode_on_touch then
        return self.components.delayed_explode_on_touch.owner
    end
    if self.components.allow_radar_link then
        return self.components.allow_radar_link.owner
    end
    return self
end

--- Sets this ScanProbe's target coordinates.
--- If the probe has reached its target, setTarget() moves it again toward the new target coordinates.
--- Example: probe:setTarget(1000,5000)
--- Sets the BeamEffect's target entity.
--- Requires a 3D x/y/z vector positional offset relative to the object's origin point.
--- Example: beamfx:setTarget(target,0,0,0)
function Entity:setTarget(a, b, c, d)
    if self.components.allow_radar_link then -- Scan probe, order it to move the the target.
        self.components.move_to = {target={a, b}}
    end
    if self.components.beam_effect then
        self.components.beam_effect.target = a
        self.components.beam_effect.target_offset = {b, c, d}
    end
    return self
end
