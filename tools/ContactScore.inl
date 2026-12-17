// A hit belongs to the target, not the player's gun. Three different
// contact points per guardian, with room and tone tied to the architecture.
// The gate catches, rings in its bearings, then sheds a brake shoe.
{"armor-boss", -23.9,-8, {
    Layer{"armor-boss", 35,0,152,1.03,102,2920,0,0,81,.82}.ring(216,219,.50),
    {"carriage-contactor", 8,0,118,.75,620,5050,-3,0,69},
    {"gate-knocks", 8,25,129,.74,96,1030,-4}
}, {Room::Alley,-10}},
{"rail-axle", -23.8,-9, {
    Layer{"armor-plate",13,0,184,.67,273,6700,-3,0,99}.ring(949,212,.57),
    Layer{"bomb-fan-center",20,0,161,1.5,123,723,0,0,90,.89}.ring(158,197,.37),
    {"carriage-contactor",10,58,80,1.06,930,4550,-7,.29}
}, {Room::Alley,-11}},
{"rail-brake", -24.4,-9, {
    {"gate-knocks",5,0,149,1.12,137,1260,0},
    Layer{"extra-gear",269,2,145,.83,543,4590,-3,.06,70,.58}.ring(1660,161,.40),
    {"valve-intake",56,6,132,1.17,570,3200,-6,-.28,71}
}, {Room::Alley,-12}},

// Cable, aluminium skin, tensioned spar.
{"wing-spar", -25.4,-9, {
    Layer{"slackline-snap",17,1,189,.67,512,7280,-2,-.12,93,.86}.pass(.41,.67,.41,.45),
    Layer{"armor-plate",10,0,139,.51,189,3300,0}.ring(528,208,.62),
    {"armor-boss",41,0,131,1.09,108,665,-4}
}, {Room::Span,-13}},
{"wing-tip", -25,-9, {
    Layer{"raven-wingbanks",46,0,158,.78,475,5860,-3,.09,82,.56}.pass(-.41,-.64,.45),
    Layer{"armor-seam",15,0,158,.59,251,2860,0}.ring(717,187,.54),
    {"boss-salvo",25,2,130,1.06,99,861,-3}
}, {Room::Span,-11}},
{"wing-shear", -24.5,-8, {
    Layer{"extra-gear",275,0,123,.75,280,2710,-2,.05,60}.ring(649,135,.55),
    {"slackline-snap",26,9,162,.57,963,5680,-4,-.24,83,.43},
    {"pressure-reversal",50,0,160,1.13,128,1360,0}
}, {Room::Span,-12}},

// A resonant transformer cage, answered by short, bright contacts.
{"mast-coil", -25,-9, {
    Layer{"return-scan",261,0,149,.66,593,5610,-3}.ring(1280,175,.39),
    Layer{"valve-strike",6,0,154,.64,210,2360,0}.ring(395,218,.54),
    {"carrier-beat",158,61,76,.94,788,4060,-7,.45}
}, {Room::Tower,-14}},
{"mast-fork", -24.8,-8, {
    Layer{"wire-tension",4,1,172,.47,376,3230,-4}.ring(866,242,.62),
    Layer{"boss-salvo",20,0,148,1.16,173,1370,0}.ring(264,147,.39),
    {"reverb-transmit",107,35,92,.79,1180,5300,-4,-.34}
}, {Room::Tower,-12}},
{"mast-lens", -25.6,-9, {
    Layer{"extra-ring-fall",16,0,174,1.37,586,6980,-3}.ring(1765,226,.56),
    {"armor-boss",35,0,143,.99,134,1830,0},
    Layer{"relay-cutoff",117,35,106,.76,244,2900,-6,.16,61,.39}.pass(-.25,-.52,.28)
}, {Room::Tower,-12}},

// Heavy pipe, flooded plate and the puff of a pressure relief valve.
{"sluice-pipe", -23.4,-8, {
    Layer{"tide-pressure",18,0,184,.83,57,911,0}.ring(101,249,.56),
    Layer{"valve-strike",5,0,174,.62,365,4420,-3}.ring(516,289,.48),
    {"spring-head",220,22,131,1.33,250,2720,-4,.15}
}, {Room::Sluice,-12}},
{"sluice-gate", -23.8,-8, {
    Layer{"gate-knocks",12,0,172,.63,98,960,0}.ring(167,274,.48),
    {"extra-ring-fall",17,0,157,.61,382,4180,-4},
    {"valve-unlock",29,48,89,.64,821,2850,-5,-.26}
}, {Room::Sluice,-10}},
{"sluice-vent", -24.1,-9, {
    Layer{"spring-head",178,2,172,1.65,214,3560,-1,-.06,92,.7}.pass(.36,.42,.29),
    Layer{"breach",14,0,159,1.11,66,1190,0,0,88}.ring(134,185,.42),
    {"valve-strike",0,0,86,.78,664,3560,-4}
}, {Room::Sluice,-11}},

// The cathedral. Bells in the distance, stone against metal up close.
{"crown-bell", -24.4,-9, {
    Layer{"register-seal",6,0,238,.81,357,5870,-2,0,116}.ring(704,296,.58),
    Layer{"hull-rupture",29,0,157,.87,99,1220,0}.ring(177,170,.38),
    {"armor-rivet",18,0,75,.89,1050,6440,-5}
}, {Room::Nave,-11}},
{"crown-rib", -24.3,-9, {
    Layer{"armor-plate",6,0,192,.49,226,3900,-2}.ring(432,317,.48),
    {"bomb-fan-center",31,2,145,1.30,120,1480,0},
    {"rose-glass",16,23,136,.53,570,3190,-7,.2,73}
}, {Room::Nave,-12}},
{"crown-seal", -24.8,-9, {
    Layer{"armor-boss",23,2,188,1.06,131,3590,0}.ring(261,249,.36),
    {"extra-gear",248,0,163,.97,443,5830,-3},
    Layer{"crossing-bell",94,12,233,.76,428,4950,-6,-.16}.ring(844,324,.62)
}, {Room::Nave,-10}},

// Observatory. A faceted high end, with a very short, dark break under it.
{"mirror-lip", -25.1,-9, {
    Layer{"extra-ring-fall",23,0,152,1.42,1080,9180,-3,.08,89,.91}.ring(2330,180,.47),
    Layer{"bomb-fan-center",30,0,127,1.76,139,919,0}.ring(218,161,.41),
    {"extra-focus",282,41,111,.79,557,4250,-5,-.18}
}, {Room::Dome,-11}},
{"mirror-facet", -25.3,-10, {
    Layer{"extra-focus",309,0,149,1.01,482,3370,-3}.ring(1021,182,.50),
    Layer{"extra-ring-fall",12,16,150,1.22,1430,7290,-5,.12,83,1.39}.pass(-.44,.04,.46),
    {"armor-boss",27,0,151,.92,133,1040,0}
}, {Room::Dome,-12}},
{"mirror-frost", -25.3,-10, {
    Layer{"rose-glass",14,1,163,1.42,907,4890,-3}.ring(1874,187,.50),
    {"shield-deflect",11,7,105,.67,1330,6470,-8,.21},
    {"boss-salvo",8,0,153,1.27,179,1420,0,0,79,.86}
}, {Room::Dome,-11}},

// Light hulls have a short, dry response. A shield has no bass impact.
{"rivet-strip", -24,-9, {
    Layer{"carriage-contactor",12,0,109,.73,638,5180,-1}.ring(1242,157,.37),
    {"boss-salvo",13,0,109,1.11,178,1970,0}
}, {Room::Canopy,-14}},
{"plate-spall", -23.9,-9, {
    {"valve-strike", 14,0,132,.79,419,6140,-2},
    Layer{"armor-boss",49,0,141,1.05,124,1235,0}.ring(278,157,.4),
    {"extra-gear",304,35,91,.82,610,3910,-6,-.32}
}, {Room::Alley,-13}},
{"plate-duct", -23.5,-8, {
    Layer{"armor-plate",5,0,138,.61,330,4490,-1}.ring(680,163,.52),
    {"disengage",220,0,152,1.23,143,953,0,0,82,.71}
}, {Room::Span,-13}},
{"shield-deflect", -25.3,-9, {
    Layer{"shield-deflect",11,0,168,.57,1180,6000,-5,-.31,97,.91}.pass(.37,.71,.38,.32),
    Layer{"rose-glass",7,0,205,1.24,570,3270,-2}.ring(1553,269,.55),
    {"extra-focus",263,2,131,.7,270,1780,0}
}, {Room::Tower,-12}},
{"shield-skip", -24.9,-9, {
    Layer{"relay-cutoff",96,4,142,.86,850,5400,-2,.37,77,.49}.pass(-.14,-.69,.36,.46),
    Layer{"valve-strike",6,0,162,.79,427,3810,0}.ring(910,215,.62)
}, {Room::Tower,-13}},
{"shield-flare", -25.1,-9, {
    Layer{"return-scan",226,2,154,1.27,627,6100,-3,.21,88,.63}.pass(-.42,-.14,.43),
    Layer{"extra-ring-fall",14,0,149,.81,448,2980,0}.ring(1230,271,.61)
}, {Room::Dome,-14}},

// Wrecks. Keep the attack at the target. Only debris travels outwards.
{"shatter-split", -22.9,-7, {
    {"hull-rupture",41,0,323,1.33,80,3020,0,0,156,.98},
    Layer{"armor-plate",4,11,150,.65,358,5930,-4,.05,72}.pass(.83,.66,.69),
    Layer{"valve-strike",4,34,181,.54,418,6680,-6,.03,88}.pass(-.78,-.3,.52)
}, {Room::Alley,-10}},
{"shatter-fall", -22.6,-7, {
    {"breach",11,1,307,1.14,60,3110,0,0,144,.73},
    Layer{"extra-gear",269,37,232,.81,505,7070,-4,.06,110,.38}.pass(-.67,-.49,.61),
    {"shatter",8,0,175,1.17,880,5640,-3}
}, {Room::Span,-10}},
{"heavy-vent", -22.3,-7, {
    Layer{"spring-head",162,1,418,1.28,106,3240,-2,.08,207,.76}.pass(-.75,-.42,.49),
    Layer{"bomb-fan-center",11,0,354,.86,53,1000,0,0,175,.61}.ring(80,395,.37),
    {"valve-strike",0,0,198,.52,390,5610,-2},
    {"valve-intake",61,74,397,1.,188,3950,-5,.55,190,.57}
}, {Room::Sluice,-10}},
{"heavy-fold", -22.5,-7, {
    {"hull-rupture",24,0,351,.78,85,6280,-1},
    Layer{"slackline-snap",15,97,281,.54,441,7290,-4,.21,149,.28}.pass(.83,.57,.45),
    Layer{"disengage",211,37,491,1.21,48,1680,0,-.09,232,.65}.ring(91,453,.38)
}, {Room::Open,-9}},
{"drone-shell", -23,-8, {
    Layer{"armor-seam",15,1,117,.72,418,5660,-3,.12}.ring(846,187,.34),
    Layer{"reverb-transmit",70,13,203,.95,833,5920,-3,0,107,.41}.pass(-.91,-.53,.54),
    {"disengage",211,0,219,1.47,145,1850,0,0,141,.97}
}, {Room::Alley,-14}},
{"drone-split", -23.4,-8, {
    Layer{"extra-focus",278,1,231,1.09,389,3790,-3,-.11,117,.58}.pass(.85,.29,.51),
    {"armor-plate",2,0,143,.68,690,6400,-2},
    {"shatter",0,3,249,1.13,97,1170,0,0,118,.79}
}, {Room::Span,-12}},

// The near side carries the crack. Its whistle bends away faster than
// the lower pressure wave, followed by a softer reflection off the hood.
// The mirrored path never crosses through the pilot's head.
{"rush-left",-25.6,-9, {
    Layer{"canopy-wake",4550,0,321,1.43,821,9530,-4,-.14,149,.54}.pass(-.96,-.29,.24,.76),
    Layer{"near-miss",23,0,263,.94,581,4800,-4,-.09,137,.43}.pass(-.87,-.29,.22,.68),
    Layer{"flyby-draft",3830,0,401,1.57,127,2050,-1,-.15,187,.41}.pass(-.82,-.21,.19,.84),
    Layer{"spring-head",153,7,389,1.39,105,1160,-3,-.11,183,.37}.ring(174,322,.34).pass(-.54,-.14,.22,.61),
    Layer{"slackline-snap",48,47,311,.71,811,5370,-6,-.41,153,.33}.ring(1641,233,.42).pass(-.89,-.23,.11,.61)
}, {Room::Canopy,-11}},
{"rush-right",-25.6,-9, {
    Layer{"canopy-wake",4550,0,321,1.43,821,9530,-4,.14,149,.54}.pass(.96,.29,.24,.76),
    Layer{"near-miss",23,0,263,.94,581,4800,-4,.09,137,.43}.pass(.87,.29,.22,.68),
    Layer{"flyby-draft",3830,0,401,1.57,127,2050,-1,.15,187,.41}.pass(.82,.21,.19,.84),
    Layer{"spring-head",153,7,389,1.39,105,1160,-3,.11,183,.37}.ring(174,322,.34).pass(.54,.14,.22,.61),
    Layer{"slackline-snap",48,47,311,.71,811,5370,-6,.41,153,.33}.ring(1641,233,.42).pass(.89,.23,.11,.61)
}, {Room::Canopy,-11}},
{"crack-left",-25.4,-9, {
    Layer{"slackline-snap",12,0,187,1.65,1070,11730,-3,-.08,101,.52}.pass(-.98,-.41,.21,.66),
    Layer{"slipstream-2",57,0,229,1.55,493,5470,-2,-.18,115,.49}.pass(-.94,-.24,.18,.73),
    Layer{"flyby-draft",4170,0,313,1.81,158,1880,-3,-.09,143,.45}.pass(-.73,-.33,.16,.76),
    Layer{"vortex-intake",97,3,265,1.42,68,686,-2,-.07,121,.43}.ring(107,213,.48).pass(-.47,-.13,.18,.64),
    Layer{"canopy-wake",2231,39,253,1.31,590,7200,-6,-.76,124,.51}.ring(1370,188,.5).pass(-.87,-.14,.15,.48)
}, {Room::Canopy,-11}},
{"crack-right",-25.4,-9, {
    Layer{"slackline-snap",12,0,187,1.65,1070,11730,-3,.08,101,.52}.pass(.98,.41,.21,.66),
    Layer{"slipstream-2",57,0,229,1.55,493,5470,-2,.18,115,.49}.pass(.94,.24,.18,.73),
    Layer{"flyby-draft",4170,0,313,1.81,158,1880,-3,.09,143,.45}.pass(.73,.33,.16,.76),
    Layer{"vortex-intake",97,3,265,1.42,68,686,-2,.07,121,.43}.ring(107,213,.48).pass(.47,.13,.18,.64),
    Layer{"canopy-wake",2231,39,253,1.31,590,7200,-6,.76,124,.51}.ring(1370,188,.5).pass(.87,.14,.15,.48)
}, {Room::Canopy,-11}},
{"near-miss",-25.9,-9, {
    Layer{"near-miss",18,0,254,1.28,584,5890,-4,0,128,.41}.pass(.02,-.06,.27,.57),
    Layer{"canopy-wake",3520,0,334,1.31,450,5740,-3,.04,158,.62}.pass(-.12,.14,.23,.74),
    Layer{"flyby-draft",4494,1,394,1.68,97,2250,0,0,183,.42}.pass(.14,-.18,.24,.78),
    Layer{"spring-head",181,27,331,1.21,116,1570,-4,.07,154,.47}.ring(203,297,.44)
}, {Room::Canopy,-9}},
{"rush-close",-25.1,-9, {
    Layer{"slipstream-3",41,0,199,1.77,723,8120,-3,-.07,94,.59}.pass(.12,-.32,.21,.67),
    Layer{"slackline-snap",12,0,186,1.63,1190,11920,-5,.07,82,.51}.pass(-.12,.34,.16,.52),
    Layer{"vortex-intake",146,0,307,1.71,71,1890,-1,0,129,.46}.ring(96,200,.36).pass(.07,-.02,.21,.61),
    Layer{"canopy-wake",3061,26,281,1.41,474,7540,-5,-.16,126,.37}.pass(.24,.58,.17,.71),
    Layer{"flyby-draft",2110,26,313,1.56,246,2570,-4,.24,148,.55}.pass(-.26,-.56,.18,.68)
}, {Room::Canopy,-9}},
