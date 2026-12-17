// The second and third reports of each cannon. Keep the leading
// material audible while changing the recoil and the direction of venting.
// Signatures retain their fixed calls, regardless of which barrel fired.
{"rail-piston",-23.6,-8, {
    {"gate-knocks",1,0,294,.61,119,2230,-2},
    Layer{"boss-salvo",6,0,288,.84,60,1210,0}.ring(116,236,.43),
    Layer{"extra-gear",195,63,235,.81,638,5770,-3,.12,125,.51}.pass(.54,.21,.46,.31)
}, {Room::Alley,-10}},
{"rail-flange",-23.6,-8, {
    Layer{"carriage-contactor",8,0,228,.65,338,5730,-2}.ring(744,219,.48),
    Layer{"breach",16,1,317,.96,55,1330,0,0,144,.63}.ring(92,331,.37),
    {"boss-salvo",7,21,193,.86,160,3480,-3},
    {"armor-plate",21,87,177,.54,550,5690,-5,-.44}
}, {Room::Alley,-11}},
{"wing-tipshot",-24.1,-8, {
    Layer{"raven-wingbanks",5,0,222,1.03,331,7400,-2,.19,92,.64}.pass(.71,-.13,.28),
    Layer{"flyby-draft",3403,2,366,1.47,82,2040,0,-.17,159,.56}.pass(-.73,-.16,.29,.52),
    {"slackline-snap",21,36,207,.77,723,6380,-4,.23}
}, {Room::Span,-11}},
{"wing-downstroke",-24,-8, {
    Layer{"slackline-snap",17,0,298,1.17,736,7290,-3,-.17,131,.33}.pass(.45,-.3,.26,.35),
    {"raven-wingbanks",33,9,183,.76,332,3980,-3},
    Layer{"spring-head",163,0,362,.83,81,1470,0,-.22,142,.47}.ring(137,266,.43).pass(-.63,-.09,.47,.34)
}, {Room::Span,-10}},
{"mast-pulse",-24,-8, {
    Layer{"reverb-transmit",48,0,234,.85,850,6630,-3}.ring(1792,226,.52),
    {"carrier-beat",10,69,177,.53,583,5250,-5,.27},
    Layer{"spring-head",140,1,295,1.42,111,2450,0,0,137,.64}.ring(199,269,.48),
    Layer{"canopy-wake",3070,23,272,1.66,227,9380,-4,-.41,117,.52}.pass(-.18,.53,.35)
}, {Room::Tower,-11}},
{"mast-tripole",-24.1,-8, {
    Layer{"relay-triplet",5,0,333,1.73,595,6970,-4,-.14}.pass(.32,.18,.43),
    Layer{"extra-ring-fall",22,0,236,.94,442,4170,-3,.18,119,.47}.ring(1335,209,.61),
    Layer{"armor-boss",22,0,271,.82,76,1530,0}.ring(152,257,.53),
    {"reverb-transmit",52,124,159,.91,662,4100,-5,-.36}
}, {Room::Tower,-11}},
{"sluice-pump",-23.1,-8, {
    Layer{"tide-pressure",12,1,342,.93,58,622,0,0,182,.42}.ring(84,303,.55),
    Layer{"valve-intake",56,0,319,1.12,273,5120,-2,.07,129,.63}.pass(-.72,-.18,.31,.47),
    {"valve-strike",12,57,183,.58,390,5290,-4,.18}
}, {Room::Sluice,-10}},
{"sluice-ram",-23.4,-8, {
    Layer{"valve-strike",7,0,226,.53,346,6230,-3}.ring(714,212,.51),
    {"tide-pressure",2,4,295,1.27,58,715,-2,0,117,.53},
    Layer{"pressure-reversal",49,5,385,.94,72,1660,0,.03,176,.51}.ring(129,354,.42),
    Layer{"canopy-wake",2382,51,307,1.23,546,4330,-5,.01,167,.41}.pass(.74,.27,.42)
}, {Room::Sluice,-12}},
{"crown-reed",-23.7,-8, {
    Layer{"register-seal",9,2,332,.71,351,4550,-3,.22}.ring(422,319,.48),
    Layer{"armor-boss",28,0,301,.61,73,1310,0}.ring(113,305,.61),
    Layer{"extra-gear",140,51,285,.93,672,5340,-3,-.06,123,.61}.pass(-.57,.11,.26,.47)
}, {Room::Nave,-11}},
{"crown-arch",-23.6,-8, {
    {"type-register",13,0,246,.58,718,6300,-3},
    Layer{"breach",54,0,322,.98,56,1360,0,0,153,.54}.ring(95,311,.52),
    Layer{"rose-glass",23,36,316,.69,307,3910,-4,-.18}.ring(281,305,.42).pass(-.39,.31,.41,.22),
    {"gate-knocks",7,106,187,.64,239,1840,-4,.27}
}, {Room::Nave,-10}},
{"mirror-crescent",-23.9,-8, {
    Layer{"extra-ring-fall",44,0,283,.82,529,8410,-3,.03,116,1.2}.pass(-.7,.31,.43,.24),
    Layer{"shield-deflect",23,34,234,.51,311,3420,-3,.17}.ring(1046,227,.66),
    Layer{"pressure-reversal",34,0,351,.87,64,2030,0,0,163,.48}.ring(127,330,.38)
}, {Room::Dome,-11}},
{"mirror-plane",-24.1,-8, {
    Layer{"extra-focus",221,0,273,.84,394,4920,-3,.09,129,.57}.ring(704,284,.51),
    Layer{"extra-ring-fall",2,26,284,1.37,782,6930,-4,-.08,125,.7}.pass(.42,-.5,.28,.41),
    Layer{"disengage",5,0,261,1.21,98,1080,0}.ring(161,273,.48),
    Layer{"slackline-snap",41,81,211,.59,510,5640,-5,-.31}.pass(-.66,.25,.42)
}, {Room::Dome,-10}},

// Rotating muzzles. The returning arm passes behind the direct strike.
// The second sweep travels in the opposite direction to the first.
{"gate-cam",-23.8,-9, {
    Layer{"carriage-contactor",27,0,356,.94,326,5820,-3,.48,156,.4}.pass(-.66,.44,.38),
    Layer{"gate-knocks",44,1,319,1.11,124,1940,0}.ring(169,327,.54),
    Layer{"extra-gear",113,63,211,1.56,743,5760,-4,.18}.pass(.81,.16,.44)
}, {Room::Alley,-10}},
{"gate-return",-23.8,-9, {
    Layer{"extra-gear",134,0,342,.91,477,4970,-3,-.27,162,1.36}.pass(.49,-.66,.52,.47),
    {"armor-seam",11,54,144,.58,311,4880,-4,.22},
    Layer{"boss-salvo",16,1,279,.63,71,1230,0}.ring(142,313,.31)
}, {Room::Alley,-11}},
{"wing-bank",-23.9,-9, {
    Layer{"slackline-snap",7,0,286,1.08,776,8180,-3,-.69,126,.31}.pass(.55,-.25,.56,.49),
    Layer{"spring-head",153,0,327,.76,125,2320,0,-.27,140,1.21}.pass(.66,-.23,.49,.44),
    {"raven-wingbanks",8,78,166,1.21,361,4100,-4,.19}
}, {Room::Span,-10}},
{"wing-loop",-24,-9, {
    Layer{"canopy-wake",2161,0,385,1.38,441,6830,-4,.68,167,.6}.pass(-.66,.33,.51,.53),
    Layer{"valve-intake",34,4,316,1.41,162,3320,-2,-.49,138,.79}.pass(.56,-.49,.37),
    Layer{"slipstream-3",36,3,257,1.13,117,995,0}.ring(148,243,.4)
}, {Room::Span,-10.5}},
{"mast-channel",-24,-9, {
    Layer{"relay-triplet",123,0,327,1.31,723,6230,-3,.63,162,1.02}.pass(-.12,-.69,.42),
    Layer{"reverb-transmit",68,51,247,.73,491,3520,-3,-.39,129,.49}.ring(978,216,.4),
    Layer{"disengage",114,0,284,1.61,107,1520,0,0,109,.66}.ring(172,251,.56)
}, {Room::Tower,-11}},
{"mast-arc",-24.4,-9, {
    Layer{"return-scan",132,0,359,1.16,651,7020,-4,-.47,181,.68}.pass(.67,-.32,.41,.4),
    Layer{"extra-focus",197,72,259,.86,435,4600,-3,.37,117,1.28}.ring(1251,238,.48).pass(-.35,.59,.49),
    Layer{"armor-boss",23,1,254,.78,130,1440,0}.ring(217,245,.63)
}, {Room::Tower,-12}},
{"sluice-whorl",-23.6,-8, {
    Layer{"wreck-sluice-rupture",635,0,406,1.38,123,3180,-3,.74,173,.82}.pass(-.66,.37,.52,.36),
    Layer{"valve-strike",18,23,287,.41,541,5270,-4,-.47}.ring(858,246,.37).pass(.61,-.11,.3),
    Layer{"tide-pressure",7,0,342,.84,46,1120,0}.ring(92,316,.55)
}, {Room::Sluice,-10}},
{"sluice-siphon",-23.4,-8, {
    Layer{"valve-intake",67,1,337,1.06,382,5240,-3,.57,106,1.5}.swell(83,true).pass(-.57,.61,.43),
    Layer{"spring-head",202,13,365,.71,182,2700,-2,-.27,157,1.23}.pass(.69,.17,.37,.22),
    Layer{"overload",123,0,381,1.37,53,834,0,0,191,.63}.ring(106,287,.47)
}, {Room::Sluice,-10}},
{"crown-turn",-23.9,-9, {
    Layer{"extra-gear",43,0,418,1.03,548,5750,-3,-.64,175,1.35}.pass(.79,-.27,.46,.42),
    Layer{"rose-glass",13,3,319,.7,347,3760,-3,.54}.ring(563,285,.52).pass(-.64,.15,.43),
    Layer{"gate-knocks",11,1,283,.71,82,1530,0}.ring(141,306,.57)
}, {Room::Nave,-10}},
{"crown-orbit",-23.8,-9, {
    Layer{"type-register",71,0,296,.78,577,5170,-4,.67,132,1.26}.pass(-.28,-.75,.53),
    Layer{"register-seal",33,4,368,.92,293,3820,-3,-.51,151,.58}.ring(422,320,.34).pass(.53,-.23,.34),
    Layer{"boss-spiral",3,0,323,.79,73,1410,0}.ring(112,279,.51)
}, {Room::Nave,-10.5}},
{"mirror-phase",-24.1,-8, {
    Layer{"extra-focus",155,0,369,.76,680,7110,-3,.73,182,1.12}.pass(-.68,.56,.49),
    Layer{"extra-ring-fall",63,25,330,.81,365,4130,-4,-.34,172,.52}.ring(874,322,.44).pass(.61,-.21,.39,.45),
    Layer{"vortex-intake",133,0,301,1.44,76,1160,0}.ring(166,327,.52)
}, {Room::Dome,-11}},
{"mirror-eclipse",-24.1,-8, {
    Layer{"return-scan",183,0,377,1.14,671,6710,-4,-.43,161,.74}.pass(.44,-.86,.48,.37),
    Layer{"crossing-bell",67,24,313,.75,443,4690,-4,.37,137,1.13}.ring(843,315,.49).pass(-.48,.47,.45),
    Layer{"bomb-fan-center",39,1,321,.93,73,1490,0,0,146,.62}.ring(181,227,.31)
}, {Room::Dome,-11}},

// Remote barrels: a short escapement, a feather, a flash, a water
// hammer and a seal. Leave the next beat and its warning unmasked.
{"rail-lever",-24.8,-9, {
    {"carriage-contactor",20,0,163,1.19,672,5840,-3},
    Layer{"armor-seam",5,17,143,.64,273,4570,-4}.ring(715,130,.51),
    Layer{"gate-knocks",36,0,183,.95,122,1270,0}.ring(263,164,.4)
}, {Room::Alley,-13}},
{"rail-tooth",-25,-9, {
    Layer{"extra-gear",238,0,166,.82,417,4810,-3}.ring(1146,182,.36),
    {"carriage-contactor",3,29,109,.67,498,4730,-5,.11},
    Layer{"boss-salvo",34,0,154,1.26,164,1110,0}.ring(181,145,.43)
}, {Room::Alley,-12}},
{"wing-quill",-25.2,-10, {
    Layer{"slackline-snap",21,3,148,1.22,673,6370,-3,-.24,71,.69}.pass(.44,.17,.28),
    {"raven-wingbanks",23,39,133,.89,731,4420,-5},
    Layer{"flyby-draft",2829,0,187,1.46,121,1360,0,0,93,.62}.ring(231,175,.34)
}, {Room::Span,-13}},
{"wing-shearshot",-25.1,-10, {
    Layer{"canopy-wake",3429,0,225,1.74,710,7590,-3,.27,126,.71}.pass(-.38,.29,.43,.44),
    {"slackline-snap",69,15,157,.65,430,4320,-3},
    {"spring-head",184,0,171,1.36,137,1230,0,0,96,.67}
}, {Room::Span,-12}},
{"mast-cathode",-25.1,-10, {
    Layer{"relay-cutoff",21,0,164,1.19,696,6510,-3}.ring(1322,139,.57),
    {"type-register",19,49,132,1.02,643,4940,-4,-.29},
    Layer{"slipstream-2",49,0,154,1.21,128,1160,0}.ring(267,159,.47)
}, {Room::Tower,-13}},
{"mast-anode",-25.2,-10, {
    Layer{"reverb-transmit",27,0,148,1.28,724,6950,-3}.ring(1708,134,.46),
    Layer{"return-scan",212,43,133,1.16,482,5470,-5,-.13}.ring(1271,121,.41),
    {"disengage",92,0,153,1.35,147,1270,0,0,89,.87}
}, {Room::Tower,-13}},
{"sluice-recoil",-24.7,-9, {
    {"valve-unlock",14,0,166,.94,557,4590,-2},
    Layer{"tide-pressure",5,0,189,1.23,86,1440,0}.ring(138,164,.49),
    Layer{"valve-intake",114,11,194,1.18,423,6380,-4,.17,94,.57}.pass(-.22,.13,.37)
}, {Room::Sluice,-12}},
{"sluice-knuckle",-24.8,-9, {
    Layer{"valve-strike",15,0,173,.72,380,5700,-3}.ring(824,146,.37),
    {"spring-head",231,30,181,1.32,221,3420,-4,.06,71,.69},
    Layer{"pressure-reversal",78,0,192,1.21,93,1540,0}.ring(178,175,.53)
}, {Room::Sluice,-12}},
{"crown-catch",-24.8,-9, {
    Layer{"register-seal",13,0,176,.84,625,5730,-3,-.13}.ring(1266,168,.52),
    {"extra-gear",118,38,109,.94,396,5930,-4,.14},
    Layer{"gate-knocks",3,0,159,1.17,163,1490,0}.ring(211,146,.44)
}, {Room::Nave,-13}},
{"crown-claw",-24.7,-9, {
    Layer{"type-register",26,0,164,.84,609,6310,-3}.ring(1182,146,.59),
    {"armor-rivet",18,13,109,.68,451,3540,-4,-.16},
    Layer{"armor-boss",34,0,174,1.07,117,1550,0}.ring(188,154,.42)
}, {Room::Nave,-12}},
