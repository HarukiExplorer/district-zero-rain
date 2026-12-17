// Each voice has an ignition, four running strokes and a separate wing.
// Strokes share a physical idea, not a common hit sample or a pitch LFO.

// Nagi. Short rail crack, descending pressure and a chilled metal after-ring.
{"pulse", -23.6, -8.5, {
    Layer{"bomb-rail", 91, 0, 117, 1.4, 320, 7600, -3, -.16, 56, .75}.pass(.5,.12,.34),
    Layer{"bomb-fan-center", 28, 1, 152, 1.32, 76, 830, 0, 0, 89,.96}.ring(145,156,.46),
    Layer{"armor-rivet", 13, 9, 118, .87, 630, 8200, -7, .24}.ring(2440,146,.45)
}, {Room::Alley,-13}},
{"pulse-jack", -26.4, -11, {
    Layer{"pulse", 3, 0, 80, .93, 1150, 7400, -4,-.24,48,.72}.pass(.16,.37,.54),
    Layer{"boss-salvo", 7, 0, 114, 1.23, 115, 1450, 0,0,74,.72}.ring(196,107,.35)
}, {Room::Canopy,-15}},
{"pulse-recoil", -26, -10, {
    Layer{"armor-plate", 4, 0, 87, 1.04, 720, 7300,-4,.34,49,.67}.ring(1650,84,.33),
    Layer{"fan-discharge", 7, 0, 92,.68, 315,1950,-5,-.19,56,.48},
    {"tide-pressure", 12,0,137,1.42,105,690,0,0,82,.79}
}, {Room::Canopy,-14}},
{"pulse-bolt", -25.4, -9.5, {
    Layer{"bomb-rail", 109, 0, 89, 1.18, 720, 6550,-3,.18,48,.92}.pass(-.36,-.28,.46),
    Layer{"armor-boss", 19,0,110,1.31,127,1700,0,0,62,.82}.ring(236,103,.32),
    {"enemy-needle", 8, 23, 58, 1.18, 2500, 7900,-8}
}, {Room::Canopy,-14}},
{"pulse-vent", -26.2, -10, {
    Layer{"pressure-reversal", 51,0,116,1.47,234,3180,-2,0,82,.65}.pass(.24,-.34,.46),
    {"slackline-snap", 21,0,79,1.12,1140,9200,-6,.09,40,.73},
    Layer{"boss-salvo", 20,0,122,.91,89,740,0,0,64}.ring(135,92,.40)
}, {Room::Canopy,-16}},

// Focus narrows the bore. A lighter, higher arc snaps inwards.
{"pulse-focused", -24.3, -9, {
    Layer{"pulse-focused", 5, 0, 107, .81,630,7300,-1,-.32,62,.44}.pass(0,0,.31),
    Layer{"armor-rivet", 16,0,139,1.16,400,3500,-4,.19,75}.ring(1175,179,.70),
    Layer{"bomb-fan-center", 51,0,124,1.68,115,1280,0,0,73,.92}.ring(220,127,.42)
}, {Room::Canopy,-10}},
{"pulse-focused-tap", -26.8, -11, {
    {"pulse", 11,0,64,1.26,1170,8300,-4,.12,33,.75},
    Layer{"boss-salvo", 28,0,92,1.36,210,1800,0,0,43}.ring(340,133,.55)
}, {Room::Canopy,-16}},
{"pulse-focused-guide", -26.5, -10, {
    Layer{"armor-seam", 15,0,85,.91,800,7300,-3,-.18,46}.ring(1920,111,.34),
    {"valve-strike", 7,0,95,.63,370,2970,-5,.09,52,.45},
    {"tide-pressure", 16,1,88,1.78,148,1340,0,0,53}
}, {Room::Canopy,-15}},
{"pulse-focused-arc", -25.9, -10, {
    Layer{"pulse-focused", 6,0,93,1.03,620,5300,-2,.22,44,.44}.ring(1140,130,.39),
    {"armor-boss", 37,1,87,1.37,155,1140,0,0,48,.96},
    {"enemy-needle", 0,14,55,1.16,2470,8300,-7,-.14}
}, {Room::Canopy,-14}},
{"pulse-focused-drive", -26.7, -10, {
    Layer{"bomb-rail", 139,0,96,1.24,550,4400,-2,-.18,48,.76}.ring(926,107,.34),
    Layer{"boss-salvo", 17,0,94,1.24,147,1580,0,0,42,.65}.ring(181,128,.43)
}, {Room::Canopy,-16}},
{"arc-wing", -24.4, -8, {
    Layer{"slackline-snap",12,0,221,.72,719,7600,-3,-.44,101,.51}.pass(-.95,.13,.35,.45),
    Layer{"bomb-rail",84,5,187,.76,710,5800,-3,.25,92,.49}.pass(.91,.07,.46,.35),
    Layer{"disengage",211,1,210,1.28,98,1650,0,0,110,.7}.ring(185,295,.42)
}, {Room::Alley,-11}},

// Kohaku. A firing rack locks, throws the load to both sides and ejects
// brass just after the pressure front. The running strokes answer in pairs.
{"fan-discharge", -23.4, -8.5, {
    Layer{"extra-gear",271,0,173,.77,301,5870,-3,-.61,94,.54}.pass(-.83,-.25,.22),
    Layer{"slackline-snap",13,21,158,.65,699,7400,-3,.31,86,.57}.pass(.81,.13,.28),
    Layer{"breach",21,0,189,.97,60,940,0,0,94,.51}.ring(114,182,.40),
    {"valve-strike",3,76,118,.7,550,5160,-8,.46}
}, {Room::Span,-12}},
{"fan-discharge-port", -25.1, -10, {
    Layer{"armor-seam",10,0,109,.67,471,4500,-3,-.34,56}.pass(-.73,-.35,.43),
    {"carriage-contactor",8,31,103,.66,466,5880,-6,.35},
    Layer{"armor-boss",23,0,135,.94,91,1360,0,0,70,.55}.ring(168,194,.42)
}, {Room::Canopy,-11}},
{"fan-discharge-starboard", -25.4, -10, {
    Layer{"extra-gear",290,0,113,.92,355,5480,-3,.24,64,.61}.pass(.78,.33,.26),
    {"valve-intake",58,23,110,.89,290,3900,-4,-.42,61},
    {"bomb-fan-center",23,0,130,1.09,90,860,0,0,78,.60}
}, {Room::Canopy,-12}},
{"fan-discharge-breech", -24.7,-9, {
    Layer{"bomb-fan-rack",0,0,130,.62,540,5630,-3,-.41,65,.51}.ring(812,167,.42),
    Layer{"armor-plate",8,27,136,.68,380,6900,-3,.58,71}.ring(1585,127,.36),
    {"pressure-reversal",47,1,133,1.24,90,1220,0,0,66,.71}
}, {Room::Alley,-16}},
{"fan-discharge-shell", -25.5,-10, {
    {"valve-strike",6,0,116,.76,440,4500,-3,.52},
    Layer{"extra-gear",267,32,143,.68,593,5210,-6,-.22,75,.47}.pass(-.78,-.46,.46),
    Layer{"hull-rupture",29,0,152,.94,107,1310,0,0,80,.7}.ring(201,198,.27)
}, {Room::Canopy,-14}},

// Focus. Both hammers close into a single, deep pneumatic piston.
{"fan-focused", -23.4,-9, {
    Layer{"gate-knocks",2,0,190,.72,89,1360,0,0,115,.41}.ring(119,234,.57),
    Layer{"spring-head",218,0,161,1.6,216,4200,-3,0,85,.65}.pass(-.21,.18,.32),
    {"bomb-fan-rack",14,0,119,.92,930,6600,-3,.19},
    {"carriage-contactor",2,61,75,.97,700,4200,-7,-.28}
}, {Room::Canopy,-10}},
{"fan-focused-feed", -25.9,-10, {
    {"extra-gear",285,0,123,.70,343,4550,-3,.14,57},
    Layer{"gate-knocks",22,0,129,.86,170,2100,-3,-.16,76,.68}.ring(369,137,.51),
    {"tide-pressure",22,0,117,1.21,67,448,0,0,69,.76}
}, {Room::Canopy,-15}},
{"fan-focused-piston", -25,-10, {
    Layer{"armor-plate",6,0,116,.53,332,3200,-3,-.23,76}.ring(494,121,.53),
    {"valve-intake",53,9,122,1.71,320,4880,-4,.22,74,.94},
    Layer{"armor-boss",42,0,128,1.08,84,928,0,0,73,.57}.ring(140,124,.37)
}, {Room::Canopy,-13}},
{"fan-focused-ram", -24.8,-9, {
    Layer{"gate-knocks",7,0,145,.81,90,821,0,0,85,.52}.ring(125,168,.39),
    {"slackline-snap",24,11,108,.55,788,5610,-3,-.16,54},
    {"valve-strike",4,0,100,.63,570,2800,-3,.20}
}, {Room::Canopy,-14}},
{"fan-focused-latch", -25.8,-10, {
    {"carriage-contactor",18,0,79,.82,774,4820,-3,.19,44},
    {"extra-gear",312,27,87,.86,220,3120,-5,-.22,49},
    Layer{"pressure-reversal",62,0,124,1.49,103,1930,0,0,60,.72}.ring(166,186,.34)
}, {Room::Canopy,-13}},
{"flank-wing", -24.9,-8.5, {
    Layer{"extra-ring-fall",10,1,261,1.16,686,8400,-4,0,113,.65}.pass(-.99,-.78,.32,.28),
    Layer{"spring-head",160,30,252,1.38,212,4900,-2,.1,119,.82}.pass(.94,.71,.37,.19),
    {"hull-rupture",35,0,274,1.11,64,1023,0,0,146,.76}
}, {Room::Span,-12}},

// Shion. The two glass calls orbit the cockpit. Keep the tonal
// component on the tails so it never obscures the start of a warning.
{"seeker-carrier",-25,-10, {
    Layer{"extra-gear",124,0,219,1.17,656,5010,-4,-.38,104,.67}.ring(1174,219,.45).pass(-.64,.08,.32),
    Layer{"extra-ring-fall",109,31,205,.83,890,6150,-4,.17,86,1.1}.ring(1761,218,.42).pass(.76,.18,.42),
    Layer{"flyby-draft",4384,1,206,1.2,84,938,0,0,96,.61}.ring(196,188,.47)
}, {Room::Tower,-14}},
{"seeker-carrier-call",-26.8,-11, {
    Layer{"extra-ring-fall",26,0,204,.93,807,7570,-3,-.23,95,.67}.ring(1174,185,.47).pass(-.68,-.12,.31),
    Layer{"flyby-draft",3844,0,166,1.28,123,1210,0,0,72,.59}.ring(196,147,.54),
    {"slackline-snap",27,4,121,.94,1211,6050,-6,.15}
}, {Room::Canopy,-11}},
{"seeker-carrier-answer",-26.6,-11, {
    Layer{"reverb-transmit",88,1,183,.83,816,6360,-4,.24,79,.52}.ring(1468,197,.48).pass(.66,.15,.31),
    Layer{"flyby-draft",4632,0,183,1.36,113,882,0,0,85,.54}.ring(245,172,.49),
    Layer{"canopy-wake",3474,25,167,1.29,726,6900,-5,-.12,71,.6}.pass(-.46,-.09,.37)
}, {Room::Canopy,-14}},
{"seeker-carrier-bend",-26.8,-11, {
    Layer{"relay-cutoff",97,0,186,1.12,883,5820,-4,-.27,86,.68}.ring(1321,207,.47).pass(-.53,.35,.29),
    Layer{"vortex-intake",39,3,157,1.7,96,1560,0,.12,72,.69}.ring(220,166,.5),
    Layer{"canopy-wake",2820,0,172,1.2,540,6120,-4,0,74,.76}.ring(1981,159,.40)
}, {Room::Canopy,-13}},
{"seeker-carrier-orbit",-27,-11, {
    Layer{"slipstream-4",126,0,168,.95,972,7050,-4,.24,72,.58}.ring(1761,180,.44).pass(.6,-.11,.31),
    Layer{"spring-head",167,0,177,1.2,115,1290,-1,-.12,86,.67}.ring(294,185,.51),
    Layer{"flyby-draft",4291,16,194,1.29,311,3660,-3,.16,84,.82}.pass(.43,-.24,.33)
}, {Room::Canopy,-14}},

// In focus mode a quieter, continuous beam replaces the open intervals.
// Its reflections converge at the centre. No alternating side to side aim.
{"seeker-focused",-25,-9, {
    Layer{"canopy-wake",2255,0,192,1.31,761,6360,-4,-.48,93,.77}.ring(1761,184,.36).pass(0.,0.,.55),
    Layer{"armor-seam",17,0,207,.83,620,5510,-4,.55,91,.72}.ring(880,198,.42).pass(0.,0.,.42),
    Layer{"vortex-intake",104,0,157,1.35,82,1260,0,0,76,.57}.ring(220,172,.51)
}, {Room::Tower,-15}},
{"seeker-focused-ping",-26.4,-11, {
    Layer{"extra-ring-fall",107,0,157,.92,789,5020,-3,-.08,72,1.1}.ring(1320,167,.46),
    Layer{"flyby-draft",4502,0,185,1.18,104,1480,0,.17,84,.66}.ring(220,185,.5),
    Layer{"slackline-snap",32,6,139,.83,725,6830,-5,.11,66,.64}.pass(0.,-.04,.48)
}, {Room::Canopy,-12}},
{"seeker-focused-beam",-26.6,-11, {
    Layer{"flyby-draft",3267,0,181,1.37,97,1280,0,.03,80,.72}.ring(221,175,.57),
    Layer{"canopy-wake",1461,3,209,1.22,732,6110,-4,-.12,98,.73}.ring(880,207,.47),
    Layer{"extra-gear",227,4,153,.93,861,6120,-4,.23,74,.57}.ring(1761,140,.41).pass(0.,0.,.43)
}, {Room::Canopy,-14}},
{"seeker-focused-trace",-26.8,-11, {
    Layer{"canopy-wake",2281,0,212,1.43,735,7040,-3,.16,94,.81}.ring(1321,197,.47).pass(-.04,-.08,.29),
    Layer{"spring-head",168,0,169,1.51,113,1510,0,-.04,79,.69}.ring(196,156,.49),
    {"relay-cutoff",48,14,112,.77,1177,6660,-7,.07}
}, {Room::Canopy,-12}},
{"seeker-focused-spark",-26.6,-10, {
    Layer{"reverb-transmit",78,0,174,.87,842,5590,-4,.07,77,.63}.ring(1100,172,.44),
    Layer{"slackline-snap",35,0,143,.91,831,5440,-4,-.17,63,.52}.ring(1761,144,.35),
    Layer{"flyby-draft",3872,0,177,1.38,95,1190,0,0,77,.62}.ring(219,179,.51)
}, {Room::Canopy,-12}},
{"trace-wing",-25.9,-9, {
    Layer{"extra-ring-fall",119,0,269,1.33,1130,8950,-5,-.75,114,.7}.ring(1960,233,.46).pass(.49,.91,.45,.32),
    Layer{"canopy-wake",3220,34,299,1.62,671,6570,-4,.76,143,.61}.ring(1266,233,.38).pass(-.26,-.95,.43,.45),
    Layer{"breach",15,1,206,1.07,126,2630,-2,0,89,.59}.ring(182,208,.54),
    Layer{"flyby-draft",2776,16,311,1.47,138,1880,-2,.11,152,.42}.pass(-.45,.81,.39,.55)
}, {Room::Tower,-10.5}},
