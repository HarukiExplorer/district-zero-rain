// Formation fire. Keep the near whistler, split air jets and pitched ring
// identifiable as three classes even when the same wave fires repeatedly.
{"enemy-needle",-26.6,-11, {
    Layer{"extra-ring-fall",143,0,177,1.14,1660,8840,-3,-.05,81,.67}.ring(2311,176,.59).pass(-.22,.08,.32),
    Layer{"slackline-snap",17,2,136,1.27,559,4210,0}.ring(922,160,.46)
}, {Room::Span,-13}},
{"needle-glint",-26.3,-11, {
    Layer{"valve-strike",8,2,141,.87,717,6230,-1}.ring(2195,185,.43),
    Layer{"canopy-wake",2631,0,166,1.17,925,7160,-4,.11,73,.57}.ring(1690,163,.52),
    {"flyby-draft",3890,11,140,1.43,310,1840,0,0,72,.53}
}, {Room::Alley,-14}},
{"needle-sting",-26.7,-10, {
    Layer{"slipstream-2",58,0,149,1.47,644,5920,-2,0,95,.72}.pass(.36,.18,.31),
    Layer{"slackline-snap",2,0,182,.76,1010,6890,0}.ring(1532,153,.52)
}, {Room::Span,-13}},
{"enemy-fan",-25.4,-10, {
    Layer{"spring-head",209,0,179,1.55,197,3720,-2,-.03,89,.83}.pass(-.64,-.44,.4),
    Layer{"slackline-snap",18,28,173,.72,540,6320,-4,.13,86,.55}.pass(.66,.45,.51),
    Layer{"disengage",222,0,181,1.13,148,1120,0}.ring(221,159,.43)
}, {Room::Open,-12}},
{"fan-clamp",-25.2,-11, {
    Layer{"armor-seam",21,0,137,.61,314,3730,-3,-.08}.pass(-.63,-.21,.38),
    Layer{"extra-gear",288,29,155,.72,420,4520,-3,.19}.pass(.57,.15,.46),
    {"bomb-fan-center",40,0,171,1.37,134,1830,0,0,93,.93}
}, {Room::Alley,-12}},
{"fan-hiss",-25.5,-11, {
    Layer{"valve-intake",61,0,187,1.61,371,4040,-1,.29,83,.89}.pass(-.6,.02,.46),
    Layer{"canopy-wake",3955,34,163,1.16,580,6730,-5,.09}.pass(.64,-.13,.53),
    {"armor-boss",45,0,157,1.03,144,1740,0}
}, {Room::Open,-12}},
{"enemy-ring",-26.4,-10, {
    Layer{"enemy-ring",58,2,194,.42,651,3950,-5,.11,125,.54}.pass(-.63,.42,.48),
    Layer{"rose-glass",18,0,229,.91,548,2910,-3,-.12,127,.65}.ring(868,254,.55),
    Layer{"curtain-release",30,0,198,.86,145,942,0}.ring(313,218,.33)
}, {Room::Tower,-14}},
{"ring-wash",-26.1,-10, {
    Layer{"reverb-transmit",91,6,240,.71,529,4970,-4,.01,118,.47}.pass(.68,-.43,.38),
    Layer{"vortex-intake",149,0,233,1.12,186,1820,0}.ring(414,285,.74),
    {"extra-focus",274,0,154,.87,523,3510,-4}
}, {Room::Tower,-14}},
{"ring-glow",-26.2,-10, {
    Layer{"return-scan",243,0,199,.82,491,4210,-3,0,112,.47}.pass(-.72,.52,.38),
    Layer{"rose-glass",107,17,207,.74,450,1900,-4}.ring(728,320,.62),
    {"gate-knocks",5,0,211,1.31,152,1331,0,0,108,.89}
}, {Room::Tower,-13}},
{"warden-turret",-24.4,-9, {
    {"carriage-contactor",7,0,165,.59,470,5600,-4,-.24},
    Layer{"valve-unlock",12,39,185,.77,329,3680,-3,.27}.ring(635,228,.47),
    Layer{"hull-rupture",24,6,255,.93,78,1200,0,0,129,.59}.ring(128,216,.38)
}, {Room::Alley,-10}},

// Special chambers for the primary salvo. The defaults for sectors 1-4
// remain the gate cannon, wing bank, relay and pressure line.
{"crown-salvo",-23.5,-8, {
    {"extra-gear",277,0,163,.64,332,4050,-3},
    Layer{"register-seal",4,8,314,.67,314,2680,-5,-.09,187,.42}.ring(520,347,.47),
    Layer{"hull-rupture",33,0,281,.81,47,1130,0,0,145,.58}.ring(78,294,.46),
    Layer{"valve-intake",50,73,274,.89,361,3990,-5,.04,171}.pass(.72,-.29,.42)
}, {Room::Nave,-9}},
{"mirror-salvo",-24.2,-8, {
    Layer{"extra-ring-fall",6,0,271,1.07,683,7840,-2,0,177,.78}.pass(.68,-.36,.38),
    Layer{"extra-focus",252,25,218,1.28,423,3420,-4,-.11,110,.68}.ring(957,238,.48),
    {"vortex-intake",153,0,279,1.07,73,1150,0,0,146,.47}
}, {Room::Dome,-10}},

// Spinning patterns trace one audible curve. The motion rotates around
// the muzzle position. No centre-to-edge sweep on an unrelated cue.
{"gate-crank",-23.7,-9, {
    Layer{"extra-gear",217,0,307,1.34,261,4690,-2,-.4,136,.61}.pass(.72,-.36,.55),
    Layer{"gate-knocks",5,0,241,.77,120,1710,0}.ring(196,232,.4),
    {"carriage-contactor",18,98,125,.76,457,3340,-5,-.22}
}, {Room::Alley,-10}},
{"wing-sweep",-23.9,-9, {
    Layer{"slackline-snap",12,0,274,.62,509,7390,-3,.51,128,1.13}.pass(-.74,.48,.35),
    Layer{"canopy-wake",3704,0,330,1.31,415,4010,-3,-.5,148,.61}.pass(.78,-.38,.53,.27),
    {"disengage",215,0,283,1.28,92,1370,0,0,149,.48}
}, {Room::Span,-11}},
{"mast-wave",-24.3,-9, {
    Layer{"relay-triplet",11,0,330,1.63,819,6080,-3,-.65,89,1.17}.pass(.08,.71,.47),
    Layer{"return-scan",247,11,221,.67,477,2900,-2,.23,101,.81}.ring(727,291,.45),
    Layer{"boss-salvo",17,0,274,.74,114,920,0}.ring(229,285,.54)
}, {Room::Tower,-11}},
{"sluice-eddy",-23.3,-8, {
    Layer{"spring-head",162,0,367,1.36,135,3400,-2,-.47,156,.67}.pass(.71,-.35,.41,.19),
    Layer{"valve-intake",59,2,330,.79,347,5440,-4,.32,177,1.31}.pass(-.48,.48,.54),
    Layer{"tide-pressure",31,1,305,.83,55,872,0}.ring(113,318,.49)
}, {Room::Sluice,-10}},
{"mirror-orbit",-24.1,-8, {
    Layer{"extra-ring-fall",168,0,335,.78,694,6870,-3,-.61,137,1.26}.ring(989,324,.61).pass(.88,-.51,.56),
    Layer{"extra-focus",255,1,287,1.04,354,4730,-3,.31,138,.72}.pass(-.8,.73,.32),
    Layer{"armor-boss",41,0,238,.75,119,1360,0}.ring(287,214,.41)
}, {Room::Dome,-11}},

// Replies are close to the player and short enough for a second port.
{"rail-ratchet",-24.8,-9, {
    Layer{"carriage-contactor",6,0,159,.79,329,4860,-1}.ring(928,131,.31),
    {"extra-gear",295,40,101,.96,690,3650,-4,-.26},
    {"gate-knocks",6,0,169,1.04,125,1080,0,0,89,.69}
}, {Room::Alley,-13}},
{"wing-flap",-25,-10, {
    Layer{"slackline-snap",13,0,167,.91,592,7280,-2,.16,79,.59}.pass(-.43,-.27,.39),
    {"valve-strike",11,31,113,.73,537,4220,-4,.33},
    {"flyby-draft",4492,0,178,1.32,123,938,0,0,84,.57}
}, {Room::Span,-13}},
{"mast-flash",-25.1,-10, {
    Layer{"reverb-transmit",94,0,154,1.05,750,6740,-2,-.12}.ring(1544,152,.5),
    Layer{"reverb-transmit",91,64,139,.71,703,4400,-5,.43}.ring(1063,121,.51),
    {"boss-salvo",40,0,145,1.07,181,929,0}
}, {Room::Tower,-12}},
{"sluice-tap",-24.5,-9, {
    Layer{"valve-strike",6,0,145,.83,326,4490,-3}.ring(615,173,.55),
    {"valve-intake",58,12,183,1.27,336,4130,-4},
    {"tide-pressure",26,0,193,1.14,93,1010,0,0,90,.69}
}, {Room::Sluice,-12}},
{"crown-clasp",-24.6,-9, {
    Layer{"type-register",3,0,171,.62,576,5910,-3,.13}.ring(1385,240,.48),
    Layer{"armor-boss",47,0,169,.93,102,1470,0}.ring(221,229,.35),
    {"carriage-contactor",21,51,121,.69,346,4200,-4,-.08}
}, {Room::Nave,-12}},
