// Rail. The trigger and the pressure front arrive first. The rail noise
// shoots away from the pilot. Distant returns carry different fragments.
{"pilot-rail",-19.7,-5, {
    {"armor-plate",1,0,149,.7,620,9410,-4},
    Layer{"bomb-rail",31,0,556,1.14,164,8630,-2,.03,265,.54}.pass(-.49,-.78,.12,.44),
    Layer{"breach",14,2,432,.85,50,1890,-2,0,206,.52}.ring(102,299,.42),
    Layer{"vortex-intake",106,15,773,.98,34,360,0,0,345,.39}.ring(56,566,.49),
    Layer{"slackline-snap",23,86,381,.56,370,7890,-5,.16,191,.31}.pass(.92,.44,.24,.41),
    Layer{"disengage",60,176,732,1.16,71,2370,-6,-.28,299,.53}.pass(.12,.25,.26)
}, {Room::Open,-8}},
{"rail-vapour",-19.9,-5, {
    Layer{"spring-head",203,0,628,.78,181,5020,-3,-.58,304,1.09}.pass(.08,.88,.26,.46),
    {"shatter",7,0,337,.81,391,8200,-4},
    Layer{"bomb-rail",51,10,418,1.37,270,7300,-3,.06,189,.81}.pass(.42,-.2,.13,.35),
    Layer{"hull-rupture",35,2,593,.77,44,1420,-1,0,243,.48}.ring(89,403,.42),
    Layer{"overload",132,29,934,1.02,35,575,0,0,392,.48}.ring(51,704,.43),
    Layer{"extra-gear",218,256,421,.84,292,5770,-8,-.75,208,.37}.pass(-.27,.38,.51,.53)
}, {Room::Alley,-8}},
{"rail-split",-19.8,-5, {
    Layer{"bomb-rail",87,0,609,1.11,261,7170,-1,-.05,278,.49}.pass(.57,.76,.11,.51),
    Layer{"extra-ring-fall",16,25,462,.63,596,8200,-5,.11,232,.84}.pass(-.75,-.97,.27),
    {"carriage-contactor",3,0,240,.51,393,4490,-5},
    Layer{"bomb-fan-center",21,6,502,.69,40,970,0,0,243,.47}.ring(70,418,.44),
    Layer{"tide-pressure",46,103,551,.49,34,610,-2,.03,248,.28}.ring(49,529,.46),
    {"hull-rupture",206,167,655,.88,102,3470,-6,-.17,340,.58}
}, {Room::Open,-8}},

// Rack. Mechanical unlock and three real strike events, centre to outer
// corners. Nothing here predicts a wave the simulation has not released.
{"pilot-rack",-22.1,-7, {
    {"extra-gear",279,0,223,.72,233,4970,-2,-.37,112,.46},
    Layer{"valve-unlock",18,32,237,.69,243,4800,-3,.12,119,.47}.pass(.73,.39,.36),
    Layer{"gate-knocks",7,1,215,.85,94,762,0}.ring(138,214,.54),
    {"armor-rivet",14,63,120,.51,492,6720,-4,-.48}
}, {Room::Canopy,-9}},
{"pilot-center",-20.4,-6, {
    Layer{"bomb-fan-center",22,0,361,.94,55,1800,0,0,167,.57}.ring(95,310,.37),
    {"hull-rupture",27,0,353,.94,251,5220,-3},
    Layer{"valve-intake",48,23,359,1.22,126,2640,-5,-.13,166,.81}.pass(.33,-.19,.43)
}, {Room::Alley,-10}},
{"pilot-pair",-21.7,-7, {
    Layer{"pressure-reversal",45,0,357,1.27,80,2970,-1,-.11,155,.77}.pass(-.75,-.46,.28),
    Layer{"disengage",241,14,325,1.14,94,2410,0,.11,145,.66}.pass(.75,.46,.29),
    {"valve-strike",5,1,160,.76,496,6310,-3,-.64},
    {"armor-plate",8,14,181,.59,382,5580,-4,.64}
}, {Room::Span,-10}},
{"pilot-wings",-20,-5.5, {
    Layer{"hull-rupture",31,0,622,.93,101,6180,-2,-.32,296,.56}.pass(-.93,.03,.26),
    Layer{"extra-ring-fall",26,18,584,.81,353,8030,-4,.28,282,.58}.pass(.91,-.21,.21),
    Layer{"overload",124,3,955,1.01,34,1120,0,0,417,.45}.ring(65,755,.43),
    Layer{"spring-head",153,109,516,1.13,89,3470,-3,.08,230,.51}.pass(.56,-.75,.61),
    {"slackline-snap",11,258,314,.51,290,6150,-8,.67}
}, {Room::Open,-7}},
{"wings-chase",-20.3,-5, {
    Layer{"breach",11,0,526,1.03,92,3940,-1,-.72,239,.62}.pass(-.14,.61,.61),
    Layer{"valve-intake",63,27,596,.9,269,5680,-4,.73,229,.56}.pass(.19,-.89,.61),
    Layer{"vortex-intake",97,4,961,.82,36,780,0,0,454,.42}.ring(49,669,.46),
    {"shatter",3,0,351,.71,566,7500,-4,.38},
    Layer{"extra-gear",222,189,409,.77,254,4580,-7,-.41,203,.44}.pass(-.92,.15,.51)
}, {Room::Span,-7}},
{"wings-flank",-20.1,-5.3, {
    Layer{"disengage",186,1,608,.91,90,2550,-1,-.11,289,.63}.pass(-.84,-.67,.32),
    Layer{"hull-rupture",26,8,666,.88,79,4580,-2,.22,318,.48}.pass(.91,.68,.41),
    {"extra-ring-fall",7,0,441,.74,719,9460,-5,-.31},
    Layer{"bomb-fan-center",32,35,604,.66,36,874,0,0,274,.31}.ring(60,545,.51),
    Layer{"flyby-draft",3238,39,975,1.36,85,2600,-4,.42,496,.47}.pass(.08,-.51,.39,.55)
}, {Room::Alley,-7}},

// Echo. A short intake and a pitched return per *actual* link. A one-hit
// lock goes directly to the terminal inversion without phantom echoes.
{"pilot-echo",-22.8,-8, {
    Layer{"return-scan",229,0,213,.84,546,5810,-3,-.62,113,1.43}.pass(0.,.27,.39),
    Layer{"rose-glass",35,0,273,.57,442,3640,-4,.67,131,1.19}.pass(0.,-.29,.39),
    Layer{"flyby-draft",3310,0,228,.77,116,1260,0,0,103,1.38}.ring(182,190,.67)
}, {Room::Tower,-10}},
{"pilot-link-1",-22,-7, {
    Layer{"extra-focus",289,0,214,.85,560,4140,-3,.12,126,1.09}.ring(871,287,.55).pass(-.84,.06,.29),
    Layer{"rose-glass",34,5,256,.67,453,2980,-3,-.15,113,.98}.pass(.59,.11,.48),
    Layer{"tide-pressure",12,2,212,1.18,88,1380,0}.ring(163,213,.49)
}, {Room::Tower,-10}},
{"pilot-link-2",-22,-7, {
    Layer{"bomb-echo-link-2",13,0,205,.68,903,6490,-3,-.22,101,1.19}.ring(1307,270,.61).pass(.87,-.11,.36),
    Layer{"rose-glass",58,11,238,.92,390,4070,-4,.08,111,1.22}.pass(-.62,.15,.51),
    Layer{"disengage",216,0,211,1.04,90,1390,0}.ring(236,238,.47)
}, {Room::Tower,-10}},
{"pilot-link-3",-20.7,-5.8, {
    Layer{"rose-glass",11,0,633,.89,360,5070,-3,-.57,274,.51}.pass(.68,.01,.32),
    Layer{"extra-ring-fall",21,5,484,1.08,612,8600,-4,.19,215,.68}.pass(-.86,-.29,.22),
    Layer{"vortex-intake",98,0,786,.99,45,1040,0,0,380,.49}.ring(62,668,.41),
    {"hull-rupture",21,23,523,.73,62,2150,-3},
    Layer{"dawn-siren",1341,57,787,1.09,221,2620,-9,.12,419,.49}.pass(.92,-.53,.57,.51).swell(87)
}, {Room::Dome,-6.5}},
{"echo-cascade",-20.5,-5.6, {
    Layer{"extra-ring-fall",14,0,501,.81,330,7480,-3,-.21,262,.42}.pass(.92,-.09,.29),
    Layer{"slackline-snap",14,71,373,.66,710,6810,-5,.28,181,.32}.pass(-.86,.37,.44),
    Layer{"bomb-fan-center",8,0,418,.91,48,1510,0}.ring(94,397,.39),
    Layer{"overload",143,37,943,.92,35,891,-1,0,454,.41}.ring(47,835,.43),
    Layer{"rose-glass",29,127,702,1.18,293,4360,-6,.39,419,.48}.pass(-.93,.19,.69,.52)
}, {Room::Dome,-7.5}},
{"echo-fold",-20.9,-6, {
    Layer{"return-scan",162,0,540,1.18,626,6710,-5,-.14,243,.41}.pass(.86,.04,.39),
    Layer{"register-seal",2,2,618,.79,317,4280,-4,.43,347,.41}.pass(-.89,.54,.33),
    Layer{"pressure-reversal",60,0,613,.79,51,1640,-2,0,245,.47}.ring(102,450,.43),
    Layer{"tide-pressure",29,3,583,.61,37,697,0,0,302,.28}.ring(58,648,.54),
    Layer{"vortex-intake",60,64,911,.95,65,1620,-4,.12,481,.37}.pass(.58,-.54,.37,.4),
    {"extra-focus",273,210,368,.65,371,4210,-9,-.51,163,.41}
}, {Room::Nave,-7}},

// A split-second warning on the canopy must be distinct from hull loss.
// Rescue carries the pilot's own pressure vent, separate from enemy locks.
{"canopy-strike",-22.5,-7, {
    {"canopy-strike",0,0,127,.78,541,8600,-2},
    Layer{"armor-boss",42,1,119,.81,169,1430,0}.ring(309,129,.43),
    Layer{"slackline-snap",24,16,131,.94,2090,8950,-5,0,79}.pass(-.75,-.89,.41)
}, {Room::Canopy,-10}},
{"canopy-split",-22.5,-7, {
    {"extra-ring-fall",29,0,153,1.21,727,8200,-2},
    Layer{"armor-plate",5,0,113,.73,220,3160,0}.ring(593,131,.42),
    Layer{"carriage-contactor",34,23,121,.86,740,4320,-5,-.13,72}.pass(.74,.91,.33)
}, {Room::Canopy,-10}},
{"canopy-ping",-22.8,-7, {
    Layer{"canopy-strike",4,1,152,.92,836,8920,-3}.ring(2581,184,.39),
    Layer{"armor-seam",12,2,134,.59,415,3660,-2,.21}.pass(-.51,-.96,.67),
    {"gate-knocks",9,0,116,1.11,152,940,0}
}, {Room::Canopy,-9}},
{"rescue-rail",-22,-7, {
    Layer{"pressure-reversal",67,0,370,1.23,127,3620,-1,.24,211,.63}.pass(-.78,.13,.34),
    Layer{"flyby-draft",3358,0,524,.81,87,1390,0,-.23,276,1.31}.pass(.85,.34,.51,.48)
}, {Room::Canopy,-10}},
{"rescue-rack",-22,-7, {
    Layer{"spring-head",56,0,472,1.10,111,2870,0,-.74,223,.58}.pass(.84,.38,.42),
    Layer{"valve-unlock",12,0,183,.73,380,4160,-1,.49}.pass(-.52,-.66,.41),
    {"carriage-contactor",4,57,134,.86,661,4820,-4}
}, {Room::Canopy,-9}},
{"rescue-echo",-22.9,-8, {
    Layer{"vortex-intake",170,0,511,.91,76,2110,0,0,271,.47}.ring(143,343,.36),
    Layer{"rose-glass",73,0,420,.79,433,3970,-3,-.7,194,1.33}.pass(.05,.76,.67,.39).swell(52,true),
    Layer{"canopy-wake",4144,18,391,1.06,478,5630,-4,.88,181,.58}.pass(-.23,-.79,.46)
}, {Room::Canopy,-8}},
{"breach",-20.6,-5.6, {
    {"breach",0,0,599,.91,51,7450,0},
    Layer{"extra-ring-fall",33,9,683,.91,424,8900,-4,.06,312,.45}.pass(.88,-.63,.29),
    Layer{"armor-plate",9,73,267,.54,246,5240,-6,-.53}.pass(-.94,.31,.41),
    Layer{"bomb-fan-center",23,20,473,.81,39,960,-1}.ring(59,512,.52),
    Layer{"flyby-draft",3794,117,1032,1.35,93,2520,-4,.34,433,.33}.pass(-.37,-.59,.31,.57)
}, {Room::Open,-8}},
