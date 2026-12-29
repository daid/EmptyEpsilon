--Exuari ships

--[[

Description
-----------
This file describes a set of ships of a similar style that was designed with the background of the Exuari culture.

Appearance
----------
Small ships with wings and many thin parts are the primary design features for the Exuari fleet.
The models that were chosen for the ships provide those common features.
Custom radar traces were designed for most of the Exuari ships. The radar traces show wings on all Exuari ships, so it should be easy for players to distinguish between Exuari ships and ships of other factions. As wings are considered to be the primary feature of Exuari ships, so make sure they are shown on radar traces if you add new ones.
If you want to extend this list of ships, consider using variations of the "small_frigate" Models/Meshes or other models that show mentioned features, like "dark_fighter_6", "small_fighter_1", "space_cruiser_4".

Strategic use in scenarios
--------------------------
Considering the faction description and existing scenarios the following strategies have been developed for the Exuari fleet.
  * Assassins ("death teams"): One or few ships attack a chosen target. Warp Jammers or other technology may be used. When used in a scenario, the players goal can be to defend the target or themself. Ambushes are a common element.
  * Siege: A carrier ship with defending frigates is hidden somewhere near the sector. The carrier launches waves of all kinds of fighters and artillery. Upon first resistance, Warp-enabled strikers are started as reinforcements. The players goals can be to simply defend and survive or to find and destroy the hidden carrier ship.

Ship Properties
---------------
The following features were chosen for Exuari ships, to make them distinguishable from other factions:
  * Exuari focus on small specialised ships and fighters, rather than massive corvettes
  * Hull is stronger than shields, front shields are stronger than rear shields
  * Shields are weaker than the shields of most other factions
  * Beams are weaker than the beams of most other factions
  * Heavy use of missiles: mostly small HVLIs, few small homing. Some missiles of mass destruction.

Naming Convention
-----------------
The Exuari ship template names mostly are "bad boys" names (like "Buster"). Some are named after a weapon (like "Dagger") or by their function (like "Warden"). Each class of ships has it's own small naming convention, so the names of similar ships provide similar association. Further names could be "Butch", "Ace", "Wilder" or "Rebel", "Ransom", "Rowdy".

Ship Classes
------------
As Exuari ships are specialised, there are several classes of ships that provide specific purposes:
  * Fighters are quick agile ships that do not do a lot of damage, but usually come in larger groups. They are easy to take out, but should not be underestimated.
  * Striker are warp-drive equipped fighters build for quick strikes. Fast, agile, but do not do an extreme amount of damage. Low rear shields.
  * Frigates are non-warp capable ships, mostly used to defend bases or to build the rear line in an assault.
  * Artillery are non-warp capable ships, mostly used to delivers Nukes to their enemies.
  * Carriers are huge ships with many defensive features. It can be docked by smaller ships.

Overview
--------
Strikers:
  * Racer
  * Hunter
  * Strike
  * Dash

Fighters:
  * Dagger
  * Blade
  * Gunner
  * Shooter
  * Jagger

Defenders/Frigates:
  * Warden
  * Sentinel
  * Guard

Sniper/Artillery:
  * Flash
  * Ranger
  * Buster

Carriers:
  * Ryder
  * Fortress

--]]

--[[ Fighters --]]
-- Fighters are quick agile ships that do not do a lot of damage, but usually come in larger groups. They are easy to take out, but should not be underestimated.
local template = ShipTemplate()
    :setName("Dagger")
    :setLocaleName(_("ship", "Dagger"))
    :setModel("small_fighter_1")
    :setRadarTrace("exuari_fighter.png")
    :setClass(_("class", "Exuari"), _("subclass", "Starfighter - Fighter"))
    :setDescription(_("The Exuari fighter 'Dagger' is a single-seated spacecraft, very quick and agile, that does not do a lot of damage, but usually comes in larger groups. They are able to dodge most missiles and attack undefended areas of their enemies ships. However most of the Exuari fighter pilots expect their own death and do not care much about the enemies weapons ranges. Fighters are easy to take out, but should not be underestimated."))
    :setDefaultAI('fighter')
    :setHull(30)
    :setShields(30)
--Reputation Score: 6
    :setSpeed(120, 30, 25)
--             Index, Arc, Dir,  Range, Cooldown, Damage
    :setBeamWeapon(0,  60,   0, 1000.0,      4.0, 4)

local variation = template
    :copy("Blade")
    :setLocaleName(_("ship", "Blade"))
    :setModel("dark_fighter_6")
    :setClass(_("class", "Exuari"), _("subclass", "Starfighter - Interceptor"))
    :setDescription(_("The Exuari interceptor 'Blade' is a improved fighter, originaly designed to hunt down rougue fighters. Nowadays Blades are often seen as the first attack wave of a larger assault, closely followed by Daggers. Blade pilots are often considered as fearless, but most of them are just consumed by their instinct for hunting."))
    :setSpeed(130, 35, 30)
--             Index, Arc, Dir,  Range, Cooldown, Damage
    :setBeamWeapon(0,  60,   0, 1000.0,      4.0, 4)
    :setBeamWeapon(1,  60,   0, 1000.0,      4.0, 4)

template = ShipTemplate()
    :setName("Gunner")
    :setLocaleName(_("ship", "Gunner"))
    :setModel("small_fighter_1")
    :setRadarTrace("exuari_fighter.png")
    :setClass(_("class", "Exuari"), _("subclass", "Starfighter - Light Bomber"))
    :setDescription(_("The Exuari light bomber 'Gunner' is a single-seated spacecraft, designed to circumvent their enemies defense lines and bring its deadly load to slow moving targets. Gunners are not as agile as other fighters, but still faster than most capitol ships. A group of Gunners can do a lot of damage to a single stationary target if not destroyed before their target is inside their weapons range. Piloting a Gunner is considered to be a recreational (and often lethal) activity within the Exuari society, so don't expect experienced pilots."))
    :setDefaultAI('fighter')
    :setHull(40)
    :setShields(30)
--Reputation Score: 7
    :setSpeed(70, 20, 15)
--             Index, Arc, Dir,  Range, Cooldown, Damage
    :setBeamWeapon(0,  60,   0, 1000.0,      4.0, 4)
    :setTubes(1, 60.0)
    :setWeaponStorage("HVLI", 1)
    :setTubeSize(0, "small")

variation = template
    :copy("Shooter")
    :setLocaleName(_("ship", "Shooter"))
    :setClass(_("class", "Exuari"), _("subclass", "Starfighter - Bomber"))
    :setDescription(_("The Exuari bomber 'Shooter' carries two rounds of HVLIs. To keep the vessel at low costs, it has no automatic missile recharge system, so the single pilot has to load the second round manually. Shooter pilots tend to stay on the battlefield, even without ammunition and enjoy death spreading. Due to it's long reload cycle a Shooter may easily be destroyed between its attack runs."))
    :setWeaponStorage("HVLI", 2)
    :setTubeSize(0, "medium")

variation = template
    :copy("Jagger")
    :setLocaleName(_("ship", "Jagger"))
    :setClass(_("class", "Exuari"), _("subclass", "Starfighter - Heavy Bomber"))
    :setDescription(_("The Exuari heavy bomber 'Jagger' carries just a single round of improved HVLIs. Those are considered to be hull-penetrating and cause multiple times the damage of Gunner HVLIs."))
    :setTubeSize(0, "large")

--[[ Strikers --]]
-- The Strikeship is a warp-drive equipped figher build for quick strikes, it's fast, it's agile, but does not do an extreme amount of damage, and lacks in rear shields.
template = ShipTemplate()
    :setName("Racer")
    :setLocaleName(_("ship", "Racer"))
    :setModel("small_frigate_1")
    :setRadarTrace("exuari_1.png")
    :setClass(_("class", "Exuari"), _("subclass", "Striker"))
    :setDescription(_("The Exuari alpha striker 'Racer' is a warp-drive equipped Figter build for quick strikes. This spacecraft runs on a small crew and is often used as scout, interceptor or to perform preemptive attacks. It's fast, it's agile, but the striker beams do not cause an extreme amount of damage. Like all strikers, it lacks in rear shields."))
    :setHull(50)
    :setShields(50, 30)
--Reputation Score: 13
    :setSpeed(70, 12, 12)
    :setWarpSpeed(600)
--             Index, Arc, Dir,  Range, Cooldown, Damage
    :setBeamWeapon(0,  40,  -5, 1000.0,      6.0, 6)
    :setBeamWeapon(1,  40,   5, 1000.0,      6.0, 6)

variation = template
    :copy("Hunter")
    :setLocaleName(_("ship", "Hunter"))
    :setModel("small_frigate_4")
    :setRadarTrace("exuari_4.png")
    :setDescription(_("The Exuari beta striker 'Hunter' is a warp-drive equipped reinforement fighter. This spacecraft runs on a small crew and is often sent into battle to aid other Exuari ships when they engage in combat. It has an extra pair of striker beams and improved front shields. It's fast, it's agile, and can clean up what is left of the enemies fleet after an initial strike."))
    :setShields(80, 30)
--Reputation Score: 16
    :setWarpSpeed(400)
--             Index, Arc, Dir,  Range, Cooldown, Damage
    :setBeamWeapon(2,  50, -15, 1000.0,      6.0, 6)
    :setBeamWeapon(3,  50,  15, 1000.0,      6.0, 6)

variation = template
    :copy("Strike")
    :setLocaleName(_("ship", "Strike"))
    :setModel("small_frigate_3")
    :setRadarTrace("exuari_3.png")
    :setDescription(_("The Exuari gamma striker 'Strike' is a warp-drive equipped tactical bomber build for quick strikes against strong shielded targets. This spacecraft runs on a small crew and is equipped with HVLIs and an EMP. It's fast, it's agile, and can do a great amount of damage in short time."))
    :setWarpSpeed(300)
    :setTubes(1, 10.0)
    :setWeaponStorage("EMP", 1)
    :setWeaponStorage("HVLI", 2)

variation = template
    :copy("Dash")
    :setLocaleName(_("ship", "Dash"))
    :setModel("small_frigate_5")
    :setRadarTrace("exuari_5.png")
    :setDescription(_("The Exuari delta striker 'Dash' is a warp-drive equipped endurance bomber build for prolonged strikes. This spacecraft runs on a small crew and combines reinforced front shields with a good amount of HVLIs. It's fast, it's agile, and can take some damage."))
    :setHull(70)
    :setShields(80, 30)
--Reputation Score: 18
    :setWarpSpeed(200)
    :setTubes(1, 10.0)
    :setWeaponStorage("HVLI", 4)

--[[ Frigates--]]
--Frigates are non-warp capable ships, mostly used to defend bases or to build the rear line in an assault.
--TODO: replace models (transorts should not be used here)
template = ShipTemplate()
    :setName("Guard")
    :setLocaleName(_("ship", "Guard"))
    :setModel("transport_1_1")
    :setRadarTrace("exuari_frigate_1.png")
    :setClass(_("class", "Exuari"), _("subclass", "Frigate"))
    :setDescription(_([[The Exuari Guard is not impressive, trying to be a alround escort or defense vessel. It has powering problems, causing the reload cycle of beams and missiles to take longer than expected. The Guard is equipped with turret beams and a large stock of different missiles, including homing missiles and mines.]]))
    :setHull(70)
    :setShields(50, 40)
--Reputation Score: 16
    :setSpeed(55, 10, 10)
--             Index, Arc, Dir,  Range, Cooldown, Damage
    :setBeamWeapon(0,  10, -15,   1200,        9, 6)
    :setBeamWeapon(1,  10,  15,   1200,        9, 6)
--                   Index, Arc, Dir, Rotate speed
    :setBeamWeaponTurret(0, 180, -15, 5)
    :setBeamWeaponTurret(1, 180,  15, 5)
    :setTubes(3, 60.0)
    :setWeaponStorage("Mine", 6)
    :setWeaponStorage("HVLI", 20)
    :setWeaponStorage("Homing", 6)
--                Index, Angle
    :setTubeDirection(0,  -1)
    :weaponTubeDisallowMissle(0, "Mine")
    :setTubeDirection(1,   1)
    :weaponTubeDisallowMissle(1, "Mine")
    :setTubeDirection(2, 180)
    :setWeaponTubeExclusiveFor(2, "Mine")

template = ShipTemplate()
    :setName("Sentinel")
    :setLocaleName(_("ship", "Sentinel"))
    :setModel("transport_3_1")
    :setRadarTrace("exuari_frigate_2.png")
    :setClass(_("class", "Exuari"), _("subclass", "Frigate"))
    :setDescription(_([[The Exuari Sentinel is an anti-fighter frigate. It has several rapid-firing, low-damage point-defense turret beams to quickly take out starfighters.]]))
    :setHull(70)
    :setShields(50, 40)
--Reputation Score: 16
    :setSpeed(70, 15, 10)
--             Index, Arc, Dir,  Range, Cooldown, Damage
    :setBeamWeapon(0,  20,  -9,   1200,        3, 2)
    :setBeamWeapon(1,  20,   9,   1200,        3, 2)
    :setBeamWeapon(2,  20,  50,   1200,        3, 2)
    :setBeamWeapon(3,  20, -50,   1200,        3, 2)
--                   Index, Arc, Dir, Rotate speed
    :setBeamWeaponTurret(0, 180,  -9, 5)
    :setBeamWeaponTurret(1, 180,   9, 5)
    :setBeamWeaponTurret(2, 180,  50, 5)
    :setBeamWeaponTurret(3, 180, -50, 5)

template = ShipTemplate()
    :setName("Warden")
    :setLocaleName(_("ship", "Warden"))
    :setModel("transport_4_1")
    :setRadarTrace("exuari_frigate_3.png")
    :setClass(_("class", "Exuari"), _("subclass", "Frigate"))
    :setDescription(_([[The Exuari Warden is a heavy artillery frigate, it fires bunches of missiles from forward facing tubes. Only a single point defense turret is present.]]))
    :setHull(50)
    :setShields(30, 30)
--Reputation Score: 11
    :setSpeed(40, 6, 8)
--             Index, Arc, Dir,  Range, Cooldown, Damage
    :setBeamWeapon(0,  20,   0,   1200,        3, 2)
--                   Index, Arc, Dir, Rotate speed
    :setBeamWeaponTurret(0, 270,   0, 5)
    :setTubes(5, 15.0)
    :setWeaponStorage("HVLI", 15)
    :setWeaponStorage("Homing", 15)
--                Index, Angle
    :setTubeDirection(0,   0)
    :setTubeDirection(1,  -1)
    :setTubeDirection(2,   1)
    :setTubeDirection(3,  -2)
    :setTubeDirection(4,   2)

--[[ Artillery--]]
--Artillery are non-warp capable ships, mostly used to delivers Nukes to their enemies. They may be disguised as Transport ships (or are refurbished freighters).
template = ShipTemplate()
    :setName("Flash")
    :setLocaleName(_("ship", "Flash"))
    :setModel("small_frigate_2")
    :setRadarTrace("exuari_2.png")
    :setClass(_("class", "Exuari"), _("subclass", "Artillery"))
    :setDescription(_([[The Exuari Flash is a special artillery sniper, built to deal a large amounts of damage quickly and from a distance before escaping. It's a basic freighter that carries nuclear weapons. Some say, this is what happens to freighters, when they fall into the hands of the Exuari.]]))
    :setHull(30)
    :setShields(30, 5, 5)
--Reputation Score: 7
    :setSpeed(50, 6, 20)
    :setTubes(3, 25.0)
    :setWeaponStorage("Homing", 6)
    :setWeaponStorage("Nuke", 2)
    :weaponTubeDisallowMissle(1, "Nuke")
    :weaponTubeDisallowMissle(2, "Nuke")

variation = template
    :copy("Ranger")
    :setLocaleName(_("ship", "Ranger"))
    :setDescription(_([[The Exuari Ranger is a special sniper, built to deal large amounts of damage over a large area and from a distance before escaping. It's a basic frigate that carries nuclear weapons, even though it's also one of the smallest of all frigate-class ships.]]))
    :setSpeed(55, 6, 20)
    :setTubes(1, 15.0)
    :setWeaponStorage("Homing", 0)
    :setWeaponStorage("Nuke", 4)
    :setTubeSize(0, "small")

variation = template
    :copy("Buster")
    :setLocaleName(_("ship", "Buster"))
    :setDescription(_([[The Exuari Buster is a special sniper, built to deal a large amount of damage quickly and from a distance before escaping. It's a basic frigate that carries nuclear weapons, even though it's also one of the smallest of all frigate-class ships.]]))
    :setSpeed(50, 6, 20)
    :setTubes(1, 15.0)
    :setWeaponStorage("Nuke", 1)
    :setTubeSize(0, "large")

--[[ Station/Transport--]]
-- The battle station is a huge ship with many defensive features. It can be docked by smaller ships.
template = ShipTemplate()
    :setName("Ryder")
    :setLocaleName(_("ship", "Ryder"))
    :setModel("Ender Battlecruiser")
    :setRadarTrace("battleship.png")
    :setClass(_("class", "Exuari"), _("subclass", "Carrier"))
    :setDescription(_("The Exuari 'Ryder' is a large carrier spacecraft with many defensive features. It can be docked by smaller ships to refuel or carry them. Unlike a station it is equipped with a slow impulse drive and capable of interstellar travel. It is used as a habitation for Exuari crews and has a hangar bay. A commom Exuari assault strategy is to keep a Ryder off the sensor range of the desired target, while fighters and artillery start from the carrier."))
    :setHull(100)
    :setShields(250)
--Reputation Score: 35
    :setSpeed(20, 1.5, 3)
--              Index, Arc, Dir,  Range, Cooldown, Damage
    :setBeamWeapon( 0,  20, -90, 1200.0,      6.1, 4)
    :setBeamWeapon( 1,  20, -90, 1200.0,      6.0, 4)
    :setBeamWeapon( 2,  20,  90, 1200.0,      6.1, 4)
    :setBeamWeapon( 3,  20,  90, 1200.0,      6.0, 4)
    :setBeamWeapon( 4,  20, -90, 1200.0,      5.9, 4)
    :setBeamWeapon( 5,  20, -90, 1200.0,      6.2, 4)
    :setBeamWeapon( 6,  20,  90, 1200.0,      5.9, 4)
    :setBeamWeapon( 7,  20,  90, 1200.0,      6.2, 4)
    :setBeamWeapon( 8,  20, -90, 1200.0,      6.1, 4)
    :setBeamWeapon( 9,  20, -90, 1200.0,      6.0, 4)
    :setBeamWeapon(10,  20,  90, 1200.0,      6.1, 4)
    :setBeamWeapon(11,  20,  90, 1200.0,      6.0, 4)
--                    Index, Arc, Dir, Rotate speed
    :setBeamWeaponTurret( 0, 160, -90, 5)
    :setBeamWeaponTurret( 1, 160, -90, 5)
    :setBeamWeaponTurret( 2, 160,  90, 5)
    :setBeamWeaponTurret( 3, 160,  90, 5)
    :setBeamWeaponTurret( 4, 160, -90, 5)
    :setBeamWeaponTurret( 5, 160, -90, 5)
    :setBeamWeaponTurret( 6, 160,  90, 5)
    :setBeamWeaponTurret( 7, 160,  90, 5)
    :setBeamWeaponTurret( 8, 160, -90, 5)
    :setBeamWeaponTurret( 9, 160, -90, 5)
    :setBeamWeaponTurret(10, 160,  90, 5)
    :setBeamWeaponTurret(11, 160,  90, 5)
    :setExternalDockClasses(_("class", "Exuari"))
    :setSharesEnergyWithDocked(true)
    :setRepairDocked(true)
    :setRestocksScanProbes(true)
    :setRestocksMissilesDocked(true)

variation = template
    :copy("Fortress")
    :setLocaleName(_("ship", "Fortress"))
    :setDescription(_("The Exuari Fortress is a huge carrier with many defensive features. It can be docked by smaller ships to refuel or carry them. Unlike a station it is equipped with a slow impulse drive. The shields of this base carrier are saied to be undestroyable."))
    :setShields(2500)
--              Index, Arc, Dir,  Range, Cooldown, Damage
    :setBeamWeapon( 0,  20, -90, 2400.0,      6.1, 4)
    :setBeamWeapon( 1,  20, -90, 2400.0,      6.0, 4)
    :setBeamWeapon( 2,  20,  90, 2400.0,      6.1, 4)
    :setBeamWeapon( 3,  20,  90, 2400.0,      6.0, 4)
    :setBeamWeapon( 4,  20, -90, 2400.0,      5.9, 4)
    :setBeamWeapon( 5,  20, -90, 2400.0,      6.2, 4)
    :setBeamWeapon( 6,  20,  90, 2400.0,      5.9, 4)
    :setBeamWeapon( 7,  20,  90, 2400.0,      6.2, 4)
    :setBeamWeapon( 8,  20, -90, 2400.0,      6.1, 4)
    :setBeamWeapon( 9,  20, -90, 2400.0,      6.0, 4)
    :setBeamWeapon(10,  20,  90, 2400.0,      6.1, 4)
    :setBeamWeapon(11,  20,  90, 2400.0,      6.0, 4)
--                    Index, Arc, Dir, Rotate speed
    :setBeamWeaponTurret( 0, 160, -90, 5)
    :setBeamWeaponTurret( 1, 160, -90, 5)
    :setBeamWeaponTurret( 2, 160,  90, 5)
    :setBeamWeaponTurret( 3, 160,  90, 5)
    :setBeamWeaponTurret( 4, 160, -90, 5)
    :setBeamWeaponTurret( 5, 160, -90, 5)
    :setBeamWeaponTurret( 6, 160,  90, 5)
    :setBeamWeaponTurret( 7, 160,  90, 5)
    :setBeamWeaponTurret( 8, 160, -90, 5)
    :setBeamWeaponTurret( 9, 160, -90, 5)
    :setBeamWeaponTurret(10, 160,  90, 5)
    :setBeamWeaponTurret(11, 160,  90, 5)

--Reputation Score: 260

--[[
Component details used for designing the ships above:
 Beams
  Exuari Fighter beam: rng 1000, cycle 4, dmg 4, dps 1
  Exuari Striker beam: rng 1000, cycle 6, dmg 6, dps 1
  Exuari Turret  beam: rng 1200, cycle 3/6/9, dmg 2/4/6, dps 0.66
 Hull/shields
  Fighter 30, 30
  Bomber  40, 30
  Striker 50, 50/30 or 80/30/30/30
  Frigate 70, 50/40 (more variation)
 Engines
  Fighter 120-130, 30-35, 25-30
  Bomber  70, 20, 15
  Striker 70, 12, 12 +warp
  Frigate 40-70, 6-15, 8-20
  Station 20, 1.5, 3
--]]
