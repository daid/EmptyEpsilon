for type=1,5 do
    for cnt=1,5 do
        local template = ShipTemplate()
            :setName("Transport" .. type .. "x" .. cnt)
            :setLocaleName(string.format(_("ship", "Transport %dx%d"), type, cnt))
            :setModel("transport_" .. type .. "_" .. cnt)
            :setRadarTrace("transport.png")
            :setDefaultAI("evasion")
            :setHull(100)
            :setShields(50, 50)
            :setSpeed(60 - 5 * cnt, 6, 10)
    end
end
