// Power trips at 0 ms, the hull parts at 640 ms, the core at 2160 ms.
// Each breaker marks the end of combat. Each hull then has 1520 ms
// to come apart. Leave a breath before the pressure front of the core.
{"reactor-trip",-20.4,-6, {
    {"reactor-trip",11,0,265,.79,540,7110,-3},
    Layer{"armor-boss",45,0,215,.64,92,938,-2}.ring(141,198,.52),
    Layer{"vortex-intake",102,4,550,1.32,41,870,0,0,175,.36}.ring(63,432,.38),
    Layer{"slackline-snap",31,111,228,.58,530,5300,-7,.23,126,.32}.pass(.74,.94,.28),
    Layer{"extra-gear",204,199,331,.93,280,3640,-4,.05,107,.41}.pass(-.82,-.47,.47)
}, {Room::Canopy,-10}},
{"wing-trip",-20.6,-6, {
    Layer{"slackline-snap",5,0,291,.94,980,10510,-2,.07,107,.41}.pass(-.58,-.91,.27,.5),
    {"armor-plate",12,0,163,.69,199,4790,-4},
    Layer{"pressure-reversal",57,3,540,1.21,57,1280,0,0,242,.63}.ring(79,414,.32),
    Layer{"wire-tension",12,41,413,1.31,263,5400,-4,.3,173,.67}.pass(.93,.35,.38),
    Layer{"flyby-draft",3291,57,480,1.77,138,4500,-3,.92,186,.59}.pass(-.15,-.88,.48,.62)
}, {Room::Span,-12}},
{"mast-trip",-21,-6, {
    {"relay-cutoff",2,0,241,.93,870,8960,-3},
    Layer{"armor-boss",38,0,272,.62,79,1030,0}.ring(103,233,.3),
    Layer{"reverb-transmit",11,7,241,1.25,682,7170,-5,-.32,89,.54}.pass(-.91,-.36,.41),
    Layer{"reverb-transmit",56,137,276,.92,589,5690,-5,.41,108,.43}.pass(.88,.21,.46),
    Layer{"reactor-trip",12,243,314,.5,481,4260,-6,.1,139,.3}.pass(-.17,-.46,.32),
    Layer{"spring-head",83,90,487,1.31,88,1700,-2,0,198,.41}.ring(181,376,.38)
}, {Room::Tower,-12.5}},
{"sluice-trip",-20.7,-6, {
    Layer{"valve-strike",1,0,218,.59,471,7130,-3,.14}.ring(701,195,.44),
    {"gate-knocks",8,0,291,.54,107,2190,-1},
    Layer{"vortex-intake",34,5,574,1.07,38,770,0,0,225,.5}.ring(52,431,.39),
    Layer{"valve-intake",123,49,417,1.32,273,4550,-3,.41,180,.75}.pass(.84,.19,.38),
    Layer{"canopy-wake",2257,82,487,1.41,457,4780,-4,-.04,164,.45}.pass(-.76,-.3,.59,.5)
}, {Room::Sluice,-11}},
{"crown-trip",-20.9,-6, {
    {"register-seal",15,0,432,.74,293,5490,-3},
    Layer{"armor-boss",39,0,324,.57,57,961,-1}.ring(70.33,285,.52),
    Layer{"hull-rupture",22,0,471,.69,142,2980,-1,0,194,.31}.ring(140.67,369,.46),
    Layer{"rose-glass",72,89,505,.86,273,5000,-4,.13,241,.74}.ring(422,483,.49).pass(.57,.19,.55),
    Layer{"slackline-snap",9,171,298,.62,334,6270,-6,-.14,112,.37}.pass(-.75,-.46,.29,.35)
}, {Room::Nave,-10.5}},
{"mirror-trip",-21,-6, {
    {"extra-focus",16,0,365,.92,650,9720,-4,.15,153,.46},
    Layer{"shatter",13,0,298,1.11,119,4900,-2}.ring(201,217,.32),
    Layer{"disengage",12,3,503,1.16,56,1750,0,0,231,.6}.ring(86,326,.33),
    Layer{"shield-deflect",3,7,311,.48,855,10560,-5,-.18,135,.26}.ring(1844,261,.32).pass(-.87,-.55,.29,.71),
    Layer{"shield-deflect",16,118,372,.39,757,8680,-5,.07,143,.21}.ring(1383,340,.37).pass(.88,.29,.41,.46),
    Layer{"canopy-wake",1351,128,410,1.12,272,5220,-4,.77,132,1.38}.swell(192,true).pass(.17,-.58,.61,.64)
}, {Room::Dome,-11.7}},
{"disengage",-20.8,-6, {
    {"valve-strike",2,0,164,.65,390,6130,-4},
    Layer{"disengage",14,0,928,1.12,54,4490,-1,-.11,405,.55}.pass(.28,.91,.26,.5),
    Layer{"pressure-reversal",64,8,841,.82,42,745,0,0,421,.46}.ring(68,508,.43),
    Layer{"spring-head",123,54,621,.76,360,5310,-3,.25,271,1.13}.pass(-.15,-.92,.43,.56),
    Layer{"relay-cutoff",104,296,398,.44,610,5870,-7,-.28,166,.26}.pass(-.93,-.52,.6)
}, {Room::Open,-10}},

// Old Quarter. The ratchet runs down to a halt. The two pieces of the
// coupler strike opposite walls after the boiler goes.
{"wreck-rail-rupture",-21,-6, {
    Layer{"wreck-rail-rupture",0,0,650,.94,45,5900,-2,0,202,.68}.ring(72,484,.32),
    Layer{"crossing-bell",2,0,758,.66,336,6800,-4,.07,363,.58}.ring(376,658,.5),
    {"gate-knocks",0,22,492,.78,104,1760,-1},
    {"carriage-contactor",15,242,241,.8,372,6500,-3,-.47},
    {"carriage-contactor",37,394,274,.69,217,4950,-4,.18},
    {"gate-knocks",2,636,322,.51,87,3330,-4,.41},
    Layer{"wire-tension",3,530,649,.64,430,3950,-5,-.74,267,.45}.pass(.16,.51,.48,.25),
    Layer{"disengage",23,1008,386,1.11,50,1300,-2,0,53,.57}.swell(187,true)
}, {Room::Alley,-11}},
{"wreck-rail-core",-18.8,-4.8, {
    {"hull-rupture",17,0,323,.77,193,8710,-2},
    Layer{"wreck-rail-core",6,1,1551,.94,39,3220,0,0,525,.59}.ring(79,630,.23),
    Layer{"bomb-fan-center",19,0,544,.69,42,458,-1}.ring(54,525,.58),
    Layer{"extra-gear",241,92,599,.76,281,6530,-3,-.28,218,.4}.pass(-.86,-.33,.36,.38),
    Layer{"extra-ring-fall",43,245,721,.66,409,8520,-4,.09,347,.39}.pass(.81,.54,.43),
    {"gate-knocks",4,570,590,.69,104,2880,-7,-.34,257,.48},
    Layer{"crossing-bell",61,691,933,.43,197,2790,-9,.29,410}.ring(251,891,.46)
}, {Room::Alley,-7}},

// Viaduct. A cable tears from left to right. Two banks of the collapsing
// bridge answer in reverse order.
{"wreck-wing-rupture",-21.1,-5.9, {
    Layer{"wreck-wing-rupture",0,0,428,.83,69,6820,0,-.22,201,.58}.pass(-.68,-.89,.24),
    Layer{"slackline-snap",1,38,474,.54,450,11100,-2,-.89,186,.29}.pass(-.4,.81,.39,.52),
    Layer{"wire-tension",18,133,657,.53,247,4940,-3,.38,258,.86}.ring(814,556,.21).pass(.92,.34,.33),
    Layer{"hull-rupture",95,453,788,.97,46,1990,-2,.49,364,.43}.pass(.21,-.79,.44,.35),
    Layer{"flyby-draft",2243,383,893,1.44,97,5360,-1,-.9,389,.68}.pass(.17,.98,.45,.81),
    Layer{"valve-intake",24,916,444,.74,130,3220,-4,.8,92,1.23}.swell(196,true).pass(.28,0,.81,.54)
}, {Room::Span,-9}},
{"wreck-wing-core",-18.9,-4.9, {
    {"shatter",2,0,431,.72,552,10520,-2,.1,174,.44},
    Layer{"wreck-wing-core",3,0,1339,1.07,44,4760,0,.24,546,.46}.pass(.06,-.43,.33),
    Layer{"pressure-reversal",34,7,911,.76,49,1370,-1}.ring(58,712,.46),
    Layer{"slackline-snap",9,11,544,.48,240,8000,-2,.42,171,.22}.pass(.95,.23,.27,.47),
    Layer{"bomb-fan-wings",24,143,613,.82,185,7150,-2,-.2,247,.47}.pass(-.97,-.35,.39,.41),
    Layer{"spring-head",132,329,806,.84,111,3040,-4,-.61,359,.39}.pass(.07,.94,.34,.7),
    Layer{"extra-gear",118,640,755,.75,510,6930,-7,.71,371,.38}.pass(.16,-.87,.62,.41)
}, {Room::Span,-7.6}},

// Spire. The capacitor bank loses its three feeds clockwise. The mast
// sends the last part of the arc back at twice the spacing.
{"wreck-relay-rupture",-21.3,-6, {
    {"wreck-relay-rupture",8,0,620,.91,57,5990,-2,0,261,.61},
    Layer{"bomb-echo-query",21,2,351,.91,320,8320,-3,-.64,104,.47}.pass(-.17,.34,.35,.26),
    Layer{"relay-triplet",8,187,503,1.11,660,7540,-6,.32,207,.66}.pass(.8,.23,.27),
    Layer{"relay-cutoff",13,364,472,.75,336,7400,-3,.14,201,.43}.pass(.21,-.83,.31),
    Layer{"armor-boss",42,356,553,.62,61,1540,-2}.ring(85,469,.62),
    Layer{"type-register",57,731,461,.69,460,4880,-5,-.64,161,.34}.pass(.13,.69,.37),
    Layer{"vortex-intake",5,748,699,1.01,57,849,-2,0,53,.69}.swell(313,true),
    Layer{"return-scan",97,1058,343,.58,637,8170,-7,.79,71,1.08}.swell(161,true).pass(.35,0,.78)
}, {Room::Tower,-11}},
{"wreck-relay-core",-19,-4.8, {
    Layer{"armor-plate",7,0,264,.54,276,7360,-3}.ring(449,211,.44),
    Layer{"wreck-relay-core",0,0,1424,.9,42,5660,0,0,561,.58}.ring(71,443,.32),
    Layer{"breach",17,10,846,.91,41,2100,-1,0,357,.37}.ring(49,791,.39),
    Layer{"relay-cutoff",9,25,446,.53,480,9030,-4,.03,183,.29}.pass(.55,.85,.32),
    Layer{"extra-ring-fall",20,178,771,.64,360,10030,-3,.39,372,.3}.pass(-.3,-.79,.49),
    Layer{"reverb-transmit",31,272,424,.7,491,6720,-6,-.68,182,.39}.pass(-.47,.33,.45),
    Layer{"reverb-transmit",31,541,504,.56,432,4860,-8,.71,210,.33}.pass(.45,-.14,.47),
    Layer{"reverb-transmit",31,811,630,.44,380,3210,-11,-.39,307,.29}.pass(-.12,.31,.47)
}, {Room::Tower,-8.6}},

// Tideworks. The valves close inwards. The floodgate buckles and a
// much slower pressure wave rolls past underneath the metal.
{"wreck-sluice-rupture",-21,-6, {
    Layer{"wreck-sluice-rupture",6,0,1040,.97,36,2150,0,0,374,.59}.ring(53,509,.25),
    {"valve-strike",3,0,229,.53,540,6780,-3,-.63},
    {"valve-strike",11,116,285,.39,320,5330,-3,.63},
    Layer{"valve-intake",32,198,968,.75,130,3320,-3,-.72,313,.33}.pass(-.41,-.04,.6,.39),
    Layer{"wreck-sluice-rupture",464,352,852,.97,134,2680,-2,.79,349,.57}.pass(.43,.02,.47,.31),
    Layer{"pressure-reversal",17,701,741,.66,41,493,-2,0,85,.89}.ring(48,411,.28).swell(355,true)
}, {Room::Sluice,-10.5}},
{"wreck-sluice-core",-18.7,-4.7, {
    {"valve-unlock",12,0,346,.58,490,6430,-3},
    Layer{"wreck-sluice-core",0,0,1740,.96,39,3650,0,0,711,.52}.ring(85,810,.32),
    Layer{"breach",5,2,659,.74,96,5760,-2,0,251,.37}.ring(130,374,.18),
    Layer{"vortex-intake",103,91,1398,.55,35,360,-1,0,633,.27}.ring(46,1135,.65),
    Layer{"pressure-reversal",12,158,953,.81,148,3610,-4,.13,460,.4}.pass(.51,.93,.52,.51),
    Layer{"wreck-sluice-rupture",443,267,1071,.87,111,2790,-4,.04,491,.49}.pass(-.47,-.94,.48,.66),
    Layer{"canopy-wake",2855,395,1291,.83,65,920,-6,-.51,618,.45}.pass(.12,.38,.25),
    Layer{"gate-knocks",27,653,984,.48,72,1650,-8,.39,431,.36}.ring(142,626,.56)
}, {Room::Sluice,-8.1}},

// Central Core. The call of the bell falls a fifth, with the lower
// vibration continuing in the nave once the stone has fallen.
{"wreck-crown-rupture",-21.1,-6, {
    Layer{"wreck-crown-rupture",0,0,1171,.94,50,5600,-1,0,505,.61}.ring(67,713,.18),
    Layer{"crossing-bell",3,0,1037,.75,240,7240,-3,.16,506}.ring(422,990,.59),
    Layer{"register-seal",14,41,866,.73,172,5540,-3,.23,370,.5}.pass(.68,.44,.43),
    Layer{"rose-glass",54,283,877,.58,181,3910,-5,-.04,414}.ring(281.33,876,.44).pass(-.68,-.42,.45),
    Layer{"gate-knocks",12,482,679,.6,97,2180,-3,-.23,294,.32}.ring(140.67,551,.63),
    Layer{"overload",51,874,539,.87,45,540,-3,0,55,.59}.swell(267,true),
    Layer{"extra-ring-fall",63,950,404,.55,322,5440,-6,.76,69,.76}.swell(194,true).pass(.28,0,.76)
}, {Room::Nave,-11.2}},
{"wreck-crown-core",-18.9,-4.8, {
    Layer{"wreck-crown-core",0,0,1783,.98,41,5880,0,0,779,.66}.ring(70.33,873,.35),
    Layer{"hull-rupture",19,1,873,.73,130,7130,-1,0,330,.41}.ring(136,472,.16),
    Layer{"overload",12,23,1573,.76,36,655,-1,0,663,.37}.ring(46.89,1175,.64),
    Layer{"extra-ring-fall",36,64,1082,.58,474,8220,-3,.03,472,.38}.pass(.63,.93,.36,.52),
    Layer{"gate-knocks",10,167,1143,.52,83,1730,-4,.04,421,.33}.ring(140.67,1092,.61).pass(-.54,-.91,.34),
    Layer{"rose-glass",8,290,1468,.58,213,4230,-5,-.31,691,.46}.ring(281.33,1370,.36).pass(-.55,.06,.48),
    Layer{"crossing-bell",27,586,1281,.5,207,3280,-8,.19,627}.ring(281.33,1270,.52),
    Layer{"extra-gear",46,752,1087,.55,309,4470,-10,.83,531,.32}.pass(.26,-.55,.4)
}, {Room::Nave,-6.5}},

// Observatory. Two arcs of broken glass collapse to a point, then burst
// outwards. The last glints bounce past each other under the dome.
{"extra-ring-fall",-21.1,-5.9, {
    {"extra-ring-fall",5,0,814,.98,440,9750,-1,0,370,.64},
    Layer{"shatter",7,0,470,.66,84,2340,-2}.ring(118,329,.43),
    Layer{"rose-glass",31,69,875,.71,347,6210,-4,-.87,383,.45}.pass(-.46,-.1,.46,.42),
    Layer{"extra-focus",14,121,831,.63,371,6400,-5,.86,350,.36}.pass(.48,.1,.53,.47),
    Layer{"disengage",47,280,956,.89,52,951,-2,.13,378,.42}.ring(73,649,.41),
    Layer{"extra-ring-fall",29,552,894,.63,343,8390,-4,-.96,70,.88}.swell(377,true).pass(-.69,0,.6,.33),
    Layer{"return-scan",87,751,674,.56,659,7860,-5,.97,69,.96}.swell(316,true).pass(.38,.01,.71,.49),
    Layer{"spring-head",34,794,623,.71,43,696,-2,0,74,1.08}.swell(295,true)
}, {Room::Dome,-11.5}},
{"wreck-mirror-core",-19,-4.8, {
    Layer{"shatter",5,0,461,.72,483,11000,-2}.ring(1284,342,.24),
    Layer{"overload",18,0,1657,.91,38,2930,0,0,701,.37}.ring(67,915,.42),
    Layer{"breach",61,0,824,.76,43,1300,-1,0,336,.44}.ring(51,788,.53),
    Layer{"extra-ring-fall",17,27,953,.91,520,10900,-3,0,438,.54}.pass(-.65,-.98,.37,.42),
    Layer{"rose-glass",22,48,978,.93,352,8380,-3,0,473,.41}.pass(.63,.99,.38,.46),
    Layer{"return-scan",71,311,1076,.63,372,5630,-7,.71,482,.32}.pass(-.18,-.96,.46,.66),
    Layer{"extra-gear",129,473,872,.74,273,7450,-6,-.87,406,.32}.pass(.12,.84,.55,.58),
    Layer{"reverb-transmit",42,922,713,.49,386,4230,-10,-.28,335,.34}.ring(642,695,.41)
}, {Room::Dome,-7.3}},
