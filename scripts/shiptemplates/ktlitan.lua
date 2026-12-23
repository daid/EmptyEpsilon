----------------------Ktlitan ships
local template = ShipTemplate()
    :setName("Ktlitan Fighter")
    :setLocaleName(_("ship", "Ktlitan Fighter"))
    :setModel("sci_fi_alien_ship_1")
    :setRadarTrace("ktlitan_fighter.png")
    :setDefaultAI('fighter') -- set fighter AI, which dives at the enemy, and then flies off, doing attack runs instead of "hanging in your face".
    :setHull(70)
    :setSpeed(140, 30, 25)
--             Index, Arc, Dir,  Range, Cooldown, Damage
    :setBeamWeapon(0,  60,   0, 1200.0,      4.0, 6)

template = ShipTemplate()
    :setName("Ktlitan Breaker")
    :setLocaleName(_("ship", "Ktlitan Breaker"))
    :setModel("sci_fi_alien_ship_2")
    :setRadarTrace("ktlitan_breaker.png")
    :setHull(120)
    :setSpeed(100, 5, 25)
--             Index, Arc, Dir,  Range, Cooldown, Damage
    :setBeamWeapon(0,  40,   0,  800.0,      4.0, 6)
    :setBeamWeapon(1,  35, -15,  800.0,      4.0, 6)
    :setBeamWeapon(2,  35,  15,  800.0,      4.0, 6)
    :setTubes(1, 13.0) -- Amount of torpedo tubes, loading time
    :setWeaponStorage("HVLI", 5) --Only give this ship HVLI's

template = ShipTemplate()
    :setName("Ktlitan Worker")
    :setLocaleName(_("ship", "Ktlitan Worker"))
    :setModel("sci_fi_alien_ship_3")
    :setRadarTrace("ktlitan_worker.png")
    :setHull(50)
    :setSpeed(100, 35, 25)
--             Index, Arc, Dir,  Range, Cooldown, Damage
    :setBeamWeapon(0,  40, -90,  600.0,      4.0, 6)
    :setBeamWeapon(1,  40,  90,  600.0,      4.0, 6)

template = ShipTemplate()
    :setName("Ktlitan Drone")
    :setLocaleName(_("ship", "Ktlitan Drone"))
    :setModel("sci_fi_alien_ship_4")
    :setRadarTrace("ktlitan_drone.png")
    :setHull(30)
    :setSpeed(120, 10, 25)
--             Index, Arc, Dir,  Range, Cooldown, Damage
    :setBeamWeapon(0,  40,   0,  600.0,      4.0, 6)

template = ShipTemplate()
    :setName("Ktlitan Feeder")
    :setLocaleName(_("ship", "Ktlitan Feeder"))
    :setModel("sci_fi_alien_ship_5")
    :setRadarTrace("ktlitan_feeder.png")
    :setHull(150)
    :setSpeed(120, 8, 25)
--             Index, Arc, Dir,  Range, Cooldown, Damage
    :setBeamWeapon(0,  20,   0,  800.0,      4.0, 6)
    :setBeamWeapon(1,  35, -15,  600.0,      4.0, 6)
    :setBeamWeapon(2,  35,  15,  600.0,      4.0, 6)
    :setBeamWeapon(3,  20, -25,  600.0,      4.0, 6)
    :setBeamWeapon(4,  20,  25,  600.0,      4.0, 6)

template = ShipTemplate()
    :setName("Ktlitan Scout")
    :setLocaleName(_("ship", "Ktlitan Scout"))
    :setModel("sci_fi_alien_ship_6")
    :setRadarTrace("ktlitan_scout.png")
    :setHull(100)
    :setSpeed(150, 30, 25)
--             Index, Arc, Dir,  Range, Cooldown, Damage
    :setBeamWeapon(0,  40,   0,  600.0,      4.0, 6)

template = ShipTemplate()
    :setName("Ktlitan Destroyer")
    :setLocaleName(_("ship", "Ktlitan Destroyer"))
    :setModel("sci_fi_alien_ship_7")
    :setRadarTrace("ktlitan_destroyer.png")
    :setDefaultAI('missilevolley')
    :setHull(300)
    :setShields(50, 50, 50)
    :setSpeed(70, 5, 10)
--             Index, Arc, Dir,  Range, Cooldown, Damage
    :setBeamWeapon(0,  90, -15, 1000.0,      6.0, 10)
    :setBeamWeapon(1,  90,  15, 1000.0,      6.0, 10)
    :setTubes(3, 15.0) -- Amount of torpedo tubes
    :setWeaponStorage("Homing", 25)

template = ShipTemplate()
    :setName("Ktlitan Queen")
    :setLocaleName(_("ship", "Ktlitan Queen"))
    :setModel("sci_fi_alien_ship_8")
    :setRadarTrace("ktlitan_queen.png")
    :setHull(350)
    :setShields(100, 100, 100)
    :setTubes(2, 15.0) -- Amount of torpedo tubes
    :setWeaponStorage("Nuke", 5)
    :setWeaponStorage("EMP", 5)
    :setWeaponStorage("Homing", 5)
