// Short controls. A single physical object per panel. Avoid a long
// reflection on the keys that can repeat while a direction is held.
{"menu-step",-25.8,-10, {
    {"menu-step",8,0,56,.77,1050,6800,-2},
    {"extra-gear",274,1,67,.80,380,2800,0},
    {"gate-knocks",13,3,64,1.13,170,630,-4}
}},
{"pilot-step",-25.5,-10, {
    Layer{"carriage-contactor",26,0,105,.65,338,4770,-2}.ring(642,95,.24),
    {"armor-boss",38,2,99,1.04,112,970,0},
    {"slackline-snap",56,22,93,.63,910,6970,-6,.12,43,.36}
}, {Room::Canopy,-16}},
{"gauge-step",-26.3,-10, {
    {"valve-strike",3,0,62,1.08,847,7120,-3},
    Layer{"gate-knocks",2,0,67,1.46,286,1320,0}.ring(513,59,.44),
    {"extra-gear",275,9,53,.92,439,3920,-4,.08}
}},
{"board-step",-25.6,-10, {
    Layer{"armor-seam",18,0,88,.82,525,5910,-3}.ring(827,71,.29),
    {"gate-knocks",16,0,80,.94,175,1030,-1},
    {"type-register",62,27,71,.91,590,4410,-4,.11}
}},
{"tape-step",-26.2,-10, {
    {"menu-back",44,0,78,.84,420,3990,-3},
    {"gate-knocks",7,0,97,.75,105,1100,-1},
    {"carriage-contactor",7,35,93,.87,753,6620,-4,.15}
}, {Room::Canopy,-16}},
{"radio-key",-26,-10, {
    {"carriage-receiver",27,0,103,.85,703,5490,-3},
    {"gate-knocks",22,1,74,1.29,317,1590,-1},
    {"canopy-wake",1887,12,122,1.36,1190,6810,-5,.11,59,.72}
}},
{"menu-confirm",-23,-8, {
    {"menu-confirm",0,1,193,.83,530,5890,-5,-.12},
    Layer{"gate-knocks",7,0,232,.75,88,981,-1}.ring(184,193,.36),
    {"carriage-contactor",18,32,202,.74,570,4150,-4,.19},
    Layer{"register-seal",32,7,255,.96,235,3440,-3,.07,121}.ring(422,237,.37)
}, {Room::Canopy,-11}},
{"menu-back",-23.8,-9, {
    {"menu-back",0,0,174,.75,570,3600,-3},
    Layer{"extra-gear",288,8,154,.88,260,2580,-3,.3,72,.48}.pass(.08,-.41,.35),
    {"gate-knocks",29,1,151,.78,119,615,-1},
    Layer{"valve-intake",149,0,198,.87,430,3390,-5,0,73,.49}.swell(78,true)
}, {Room::Canopy,-14}},

// The lever closes in two stops. The same catch releases on resume,
// followed by three ascending, dry pulses when re-entry is enabled.
{"hold",-23.6,-8, {
    {"hold",17,0,221,.73,520,4100,-4,.11,110,.53},
    Layer{"gate-knocks",0,0,335,.76,153,2070,-2}.ring(169,325,.31),
    {"valve-unlock",10,91,237,.53,452,6910,-4,-.12},
    Layer{"disengage",92,13,345,.87,78,950,-1,.19,141,.52}.pass(.11,0,.41,.41)
}, {Room::Canopy,-13}},
{"resume",-23.6,-8, {
    {"resume",23,0,171,.69,824,5810,-7},
    {"valve-unlock",10,0,212,.73,567,6140,-4},
    Layer{"gate-knocks",5,0,188,.95,173,1700,-2}.ring(253,166,.38),
    Layer{"flyby-draft",2315,14,332,.82,111,2100,-2,0,118,1.45}.pass(-.14,-.36,.29,.51),
    Layer{"canopy-wake",2234,47,308,.88,411,4400,-5,0,97,1.6}.pass(.16,.4,.26,.48)
}, {Room::Canopy,-13}},
{"clock-low",-23.9,-9, {
    {"menu-step",6,0,75,.73,834,5400,-4},
    Layer{"gate-knocks",5,0,178,.79,172,1240,-2}.ring(282,163,.69),
    Layer{"register-seal",8,0,151,.71,380,4350,-3}.ring(564,149,.51)
}},
{"clock-mid",-23.9,-9, {
    {"valve-strike",4,0,73,.81,670,5890,-4},
    Layer{"gate-knocks",13,0,171,1.08,245,1580,-2}.ring(376,163,.69),
    Layer{"register-seal",12,0,148,.86,411,4670,-3}.ring(752,146,.51)
}},
{"clock-high",-23.9,-9, {
    {"carriage-contactor",9,0,81,1.17,790,6160,-4},
    Layer{"gate-knocks",16,0,187,1.33,292,1870,-2}.ring(423,178,.69),
    Layer{"register-seal",22,0,171,.98,483,4850,-3}.ring(846,168,.51)
}},

// Small, frequent pickups. Brass teeth for score, droplets on glass for
// collected rain. Each set follows its own pitch contour, even in a chain.
{"score-drop",-26,-10, {
    {"type-register",17,0,80,.94,870,5600,-4},
    Layer{"extra-gear",281,0,124,.98,461,5020,-1}.ring(1055,117,.53),
    {"armor-rivet",28,4,103,.78,234,1950,-4}
}},
{"score-notch",-26,-10, {
    {"type-register",39,0,68,1.16,933,6610,-4},
    Layer{"carriage-contactor",23,1,139,.86,550,5320,-1}.ring(1266,121,.57),
    {"gate-knocks",19,0,82,1.13,318,1940,-4}
}},
{"score-tick",-26,-10, {
    {"type-register",124,0,79,.89,710,6600,-4},
    Layer{"extra-gear",231,1,145,1.16,640,5840,-1}.ring(1407,137,.54),
    {"armor-seam",34,3,80,.79,301,2040,-4}
}},
{"rain-drop",-25.7,-9, {
    Layer{"shield-deflect",19,0,214,.62,347,6110,-3}.ring(1046,169,.76),
    Layer{"canopy-wake",3111,0,233,1.26,561,7600,-2,-.09,104,.58}.ring(1961,219,.57).pass(-.39,-.03,.18),
    Layer{"flyby-draft",4412,4,226,.81,188,930,-1,.1,98,.53}.ring(523,203,.74)
}, {Room::Canopy,-11}},
{"rain-bead",-25.7,-9, {
    Layer{"valve-strike",7,0,247,.66,421,6610,-3}.ring(1318,183,.79),
    Layer{"canopy-wake",2731,0,218,1.47,721,7510,-2,.16,93,.64}.ring(2352,206,.56).pass(.44,.08,.21),
    Layer{"flyby-draft",2534,7,187,.93,241,991,-1,-.09,80,.67}.ring(659,171,.81)
}, {Room::Canopy,-11}},
{"rain-ripple",-25.7,-9, {
    Layer{"shield-deflect",25,0,266,.58,362,5810,-3}.ring(1568,208,.76),
    Layer{"canopy-wake",2362,0,223,1.59,742,7240,-2,.1,96,.64}.ring(2637,201,.56).pass(-.11,.34,.22),
    Layer{"flyby-draft",3692,7,275,.94,325,1150,-1,-.03,122,.61}.ring(784,221,.78)
}, {Room::Canopy,-11}},

// A seated latch, a rising pair for maximum power and an unmistakable
// reload. Keep the pitch of the life award above all three.
{"power-coupler",-23.5,-8, {
    Layer{"power-coupler",33,0,306,.74,730,4690,-9,-.08,126,.82}.ring(1266,273,.4).pass(.15,.35,.42),
    {"extra-gear",289,1,159,.76,510,3300,-4},
    Layer{"wire-tension",47,31,361,.57,233,4850,-3}.ring(704,300,.58),
    Layer{"boss-salvo",13,112,236,.82,111,880,-2,0,94,1.02}.ring(176,218,.43)
}, {Room::Canopy,-10}},
{"power-overflow",-24,-9, {
    Layer{"power-overflow",58,0,116,.69,921,5170,-8,.07}.ring(1688,107,.51),
    Layer{"register-seal",69,0,221,1.15,271,3600,-2,-.09}.ring(844,206,.66),
    Layer{"rose-glass",61,93,297,1.07,421,5120,-3,.13}.ring(1266,281,.65),
    {"gate-knocks",5,2,178,1.25,165,1250,-4}
}, {Room::Canopy,-12}},
{"bomb-reload",-23.1,-8, {
    {"bomb-reload",21,0,377,.86,670,5500,-3},
    {"gate-knocks",5,0,146,1.1,156,1250,-2},
    Layer{"armor-boss",50,196,218,.79,96,950,0}.ring(119,219,.48),
    {"carriage-contactor",21,194,248,.63,373,5420,-4,.17}
}, {Room::Canopy,-11}},
{"extend",-23,-7.5, {
    {"extend",16,0,827,.8,428,6420,-4},
    Layer{"armor-boss",52,0,218,.8,97,1460,-2}.ring(141,205,.45),
    Layer{"rose-glass",32,8,426,.86,299,5620,-3,-.24}.ring(844,423,.61),
    Layer{"extra-focus",14,142,522,.77,471,6130,-4,.03}.ring(1055,515,.63),
    Layer{"crossing-bell",13,312,774,.94,541,6290,-3,.24}.ring(1266,671,.63),
    Layer{"flyby-draft",1171,46,664,.74,130,2110,-5,0,166,1.16}.swell(269,true).pass(.21,.47,.63,.44)
}, {Room::Tower,-12}},

// Departure opens out towards the runway. A return rings out into the
// hangar. Loss closes the radio and leaves the cabin under pressure.
{"signal",-22.7,-7, {
    {"signal",0,0,818,.77,580,5300,-6,.09},
    Layer{"gate-knocks",3,0,245,.82,112,1300,-2}.ring(138,218,.29),
    Layer{"valve-intake",65,41,635,.72,260,3110,-3,-.16,282,1.06}.pass(-.68,-.33,.38),
    Layer{"disengage",0,114,843,.53,66,1250,0,0,364,1.08}.ring(82,463,.34),
    Layer{"canopy-wake",1744,127,943,.73,363,6800,-4,.14,342,1.84}.swell(312).pass(.67,.88,.62,.68),
    Layer{"flyby-draft",3178,113,1290,.59,74,2150,-2,-.18,512,1.74}.swell(404).pass(.25,-.77,.49,.76)
}, {Room::Open,-9}},
{"transmission",-22.2,-7, {
    Layer{"transmission",117,0,913,.78,922,5530,-12,.07,392,.89}.pass(.56,.31,.35,.55),
    {"carriage-contactor",22,3,218,.77,510,7100,-4},
    Layer{"disengage",16,0,974,.76,61,1920,-2,0,416,.43}.ring(106,514,.44),
    Layer{"register-seal",23,35,789,.81,181,3300,-2,-.13}.ring(422,766,.39),
    Layer{"rose-glass",49,272,1091,.79,330,4920,-3,.12}.ring(633,905,.52).pass(-.39,.13,.49),
    Layer{"crossing-bell",79,441,921,1.09,510,6700,-4,.32}.ring(844,867,.55)
}, {Room::Tower,-9.3}},
{"blackout",-22.3,-7, {
    {"blackout",1,0,1241,.86,51,3610,-1,0,632,.53},
    {"carriage-receiver",117,0,431,.62,723,5890,-6,-.19},
    Layer{"gate-knocks",7,0,562,.56,77,1660,-2}.ring(135,484,.38),
    Layer{"vortex-intake",52,63,947,.87,43,628,-2,0,441,.35}.ring(52,879,.48),
    Layer{"canopy-wake",2297,28,829,1.13,377,3130,-5,.17,387,.45}.pass(.62,.01,.29,.69),
    Layer{"relay-cutoff",57,647,419,.56,281,4860,-4,.1,191,.26}.pass(.28,0,.33)
}, {Room::Canopy,-9}},
