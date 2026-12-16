// All cuts use the licensed, game-ready recordings, never the cooked outputs.
// Source ms, placement ms, duration ms, speed, low/high cut, relative dB,
// optional pan (-1 left .. 1 right), release ms and final speed.
const Cue Score[] = {
    // Nagi: a breech, two narrow arcs and the short recoil of a metal rail.
    {"pulse", -23.7, -10, {
        {"pulse", 3, 0, 87, .86, 700, 5600, -3, -.22},
        {"armor-plate", 12, 4, 66, .82, 370, 2300, -6, .21},
        {"gate-knocks", 8, 0, 94, 1.05, 120, 560, 0, 0, 49, .73}}},
    {"pulse-focused", -24.3, -10, {
        {"pulse-focused", 1, 0, 72, .93, 670, 6100, -2},
        {"slackline-snap", 32, 5, 65, .75, 680, 3550, -6},
        {"boss-salvo", 29, 0, 83, 1.09, 134, 640, 0, 0, 41, .94}}},
    // Kohaku: the two chambers cycle in sequence and close up under focus.
    {"fan-discharge", -22.7, -9, {
        {"fan-discharge", 18, 0, 109, .77, 310, 4300, -3, -.45},
        {"extra-gear", 282, 25, 67, .86, 390, 3500, -5, .56},
        {"armor-boss", 50, 2, 115, .92, 86, 490, 0, 0, 55, .70}}},
    {"fan-focused", -23.5, -10, {
        {"fan-focused", 5, 0, 85, .85, 530, 5100, -2, -.25},
        {"extra-gear", 277, 10, 69, .72, 600, 3800, -6, .27},
        {"gate-knocks", 5, 2, 96, .96, 93, 620, 0, 0, 43}}},
    // Shion: a pitched return sweeps through the metal attack, with a short
    // lower answer. Leave headroom for the three-step bomb and the graze.
    {"seeker-carrier", -24, -10, {
        {"seeker-carrier", 0, 0, 91, .91, 350, 2900, -5, .19, 37, .57},
        {"wire-tension", 27, 2, 78, .57, 470, 4100, -3, -.28},
        {"curtain-release", 17, 1, 102, .66, 105, 630, 0, 0, 48, .52}}},
    {"seeker-focused", -24, -10, {
        {"seeker-focused", 1, 0, 75, .82, 330, 3400, -4},
        {"carrier-beat", 146, 4, 74, .71, 860, 4600, -5},
        {"curtain-release", 22, 0, 82, .77, 135, 760, 0, 0, 40, .69}}},
    // Different contact materials. Reinforce rather than mask the shot.
    {"armor-rivet", -23, -8, {
        {"armor-rivet", 17, 0, 78, .82, 790, 6200, -1},
        {"gate-knocks", 10, 0, 87, 1.13, 210, 910, 0, 0, 42}}},
    {"armor-seam", -23.2, -8, {
        {"armor-seam", 14, 0, 92, .74, 690, 5700, 0},
        {"armor-boss", 56, 4, 92, 1.04, 140, 920, -1, 0, 41}}},
    {"armor-plate", -22, -7, {
        {"armor-plate", 4, 0, 149, .83, 260, 5600, -1},
        {"armor-boss", 50, 0, 135, .91, 112, 640, 0},
        {"shatter", 5, 37, 81, .70, 890, 4750, -6, .25}}},
    {"armor-boss", -21.8, -7, {
        {"armor-boss", 2, 0, 193, .90, 75, 3800, 0},
        {"valve-strike", 9, 0, 107, .67, 400, 4150, -4},
        {"gate-knocks", 12, 12, 125, .70, 106, 1050, -3, 0, 56}}},
    {"shield-deflect", -22, -8, {
        {"shield-deflect", 0, 0, 141, .82, 1300, 7800, -3},
        {"rose-glass", 2, 0, 141, 1.08, 490, 3500, -1, 0, 62},
        {"armor-plate", 12, 1, 91, .93, 260, 1220, 0}}},
    {"shatter", -23, -7, {
        {"shatter", 0, 0, 285, .86, 110, 8600, -1},
        {"pressure-reversal", 62, 2, 241, .94, 58, 690, 0, 0, 114},
        {"armor-plate", 10, 39, 137, .69, 470, 6400, -6, -.55},
        {"relay-cutoff", 132, 79, 155, .78, 440, 4000, -8, .63}}},
    {"heavy-break", -21.6, -6, {
        {"shatter", 1, 0, 340, .74, 100, 5200, -4, -.2},
        {"hull-rupture", 44, 1, 410, .94, 48, 2900, 0, 0, 182, .72},
        {"disengage", 212, 88, 331, .79, 78, 940, -3, .23, 150},
        {"extra-ring-fall", 17, 164, 295, .8, 490, 5700, -9, .52}}},
    {"drone-break", -22.6, -7, {
        {"relay-cutoff", 89, 0, 241, .78, 630, 5200, -3, -.21, 70, .51},
        {"armor-seam", 16, 0, 105, .72, 390, 4400, -3, .24},
        {"bomb-fan-center", 35, 7, 246, 1.11, 90, 880, 0, 0, 115},
        {"slackline-snap", 25, 63, 163, .72, 780, 7300, -5, .44}}},
    // Short road volleys leave space for enemy warnings.
    {"enemy-needle", -26, -12, {
        {"enemy-needle", 0, 0, 134, .83, 1100, 6400, -4},
        {"pressure-reversal", 46, 2, 130, 1.16, 180, 1670, 0, 0, 61, .79}}},
    {"enemy-fan", -25.5, -11, {
        {"enemy-fan", 7, 0, 160, .80, 510, 4500, -3},
        {"shatter", 8, 5, 152, .78, 150, 1800, 0, 0, 65},
        {"valve-intake", 43, 31, 147, .93, 350, 2800, -5, .44}}},
    {"enemy-ring", -25.5, -11, {
        {"enemy-ring", 16, 0, 192, .79, 670, 4500, -5, .3},
        {"curtain-release", 25, 0, 206, .85, 110, 980, 0, 0, 90, .59},
        {"wire-tension", 15, 30, 159, .69, 410, 3400, -4, -.43}}},
    // The five guardians: crossing gate, twin wings, relay coil, sluice and
    // cathedral. Impulses start on the muzzle frame, decays follow the shot.
    {"boss-salvo", -22.8, -8, {
        {"boss-salvo", 14, 0, 205, .83, 67, 1210, 0},
        {"valve-strike", 3, 1, 124, .69, 480, 4900, -4, -.35},
        {"extra-gear", 283, 34, 145, .68, 310, 3500, -5, .42},
        {"overload", 153, 12, 265, .89, 52, 420, -3, 0, 126}}},
    {"raven-wingbanks", -23.2, -9, {
        {"raven-wingbanks", 32, 0, 180, .83, 720, 5800, -3, -.50},
        {"slackline-snap", 11, 38, 167, .76, 540, 4300, -4, .50},
        {"disengage", 227, 0, 242, .98, 70, 870, 0, 0, 114, .63},
        {"spring-head", 237, 36, 210, .77, 160, 2000, -4, .27}}},
    {"reverb-transmit", -23.4, -9, {
        {"reverb-transmit", 100, 0, 137, .94, 690, 5300, -3, -.24},
        {"reverb-transmit", 100, 74, 174, .70, 710, 4400, -7, .56},
        {"bomb-fan-center", 37, 4, 198, 1.08, 80, 970, 0, 0, 92},
        {"curtain-release", 22, 85, 200, .75, 155, 1600, -4, -.35}}},
    {"tide-pressure", -22.8, -8, {
        {"tide-pressure", 4, 0, 255, .84, 49, 920, 0},
        {"valve-strike", 4, 0, 149, .72, 330, 4800, -5},
        {"valve-intake", 58, 24, 299, .76, 140, 2700, -2, .27, 145}}},
    {"boss-spiral", -23, -8, {
        {"boss-spiral", 26, 0, 232, .77, 90, 5000, -2, -.18},
        {"overload", 159, 2, 273, .94, 65, 720, 0, 0, 130},
        {"rose-glass", 1, 43, 242, .71, 430, 3100, -5, .40, 120}}},
    {"curtain-release", -22.7, -8, {
        {"curtain-release", 4, 0, 249, .89, 140, 3700, -1},
        {"hull-rupture", 36, 0, 322, 1.07, 48, 540, 0, 0, 150},
        {"slackline-snap", 19, 2, 163, .73, 630, 4400, -4, -.45},
        {"valve-intake", 60, 48, 235, .8, 340, 4300, -5, .47}}},
    // Reserve these longer voices for the pilots. Enemy patterns use the
    // original shorter recordings so a repeated volley is never a false bomb.
    {"pilot-rail", -19.6, -5, {
        {"bomb-rail", 0, 0, 738, .90, 60, 7900, 0},
        {"armor-plate", 6, 0, 201, .57, 230, 4600, -3},
        {"hull-rupture", 42, 0, 465, .80, 42, 1100, -1, 0, 200},
        {"overload", 104, 73, 892, .84, 40, 950, -3, 0, 399, .62},
        {"wire-tension", 27, 168, 410, .79, 490, 5000, -8, -.57},
        {"valve-intake", 83, 265, 587, .71, 190, 2460, -8, .62, 252}}},
    {"pilot-rack", -21, -6, {
        {"bomb-fan-rack", 0, 0, 211, .82, 590, 6300, -3, -.33},
        {"extra-gear", 278, 31, 190, .7, 270, 3900, -4, .54},
        {"disengage", 241, 2, 252, .87, 80, 740, 0, 0, 100},
        {"spring-head", 162, 13, 337, 1.12, 145, 2800, -4}}},
    {"pilot-center", -20, -6, {
        {"bomb-fan-center", 3, 0, 384, .88, 45, 1400, 0},
        {"extra-ring-fall", 32, 0, 374, .74, 380, 6250, -5, -.19, 175},
        {"pressure-reversal", 68, 34, 478, .79, 57, 2370, -3, .28, 218}}},
    {"pilot-wings", -20.6, -5, {
        {"bomb-fan-wings", 0, 0, 390, .88, 201, 5310, -3, -.62},
        {"valve-strike", 0, 45, 177, .62, 349, 4500, -5, .74},
        {"hull-rupture", 53, 4, 545, .86, 52, 990, -2, 0, 242},
        {"overload", 172, 58, 808, 1.05, 47, 1260, -2, .16, 395, .67},
        {"raven-wingbanks", 26, 119, 260, .59, 580, 5200, -8, .61}}},
    {"pilot-echo", -21, -6, {
        {"bomb-echo-query", 19, 0, 225, .65, 490, 5900, -5, .20},
        {"vortex-intake", 104, 5, 342, 1.17, 62, 760, 0, 0, 165, .70},
        {"wire-tension", 16, 4, 258, .87, 420, 3300, -5, -.38},
        {"carrier-beat", 113, 69, 248, .72, 620, 5300, -7, .40}}},
    {"pilot-link-1", -22, -7, {
        {"bomb-echo-link-1", 11, 0, 265, .72, 940, 5700, -4, -.43},
        {"boss-salvo", 16, 0, 206, .82, 96, 900, 0},
        {"rose-glass", 0, 74, 232, .67, 430, 2700, -6, .45}}},
    {"pilot-link-2", -21.8, -7, {
        {"bomb-echo-link-2", 11, 0, 242, .79, 920, 5920, -4, .48},
        {"tide-pressure", 7, 0, 248, .85, 55, 791, 0},
        {"rose-glass", 0, 81, 223, .77, 390, 3300, -5, -.49}}},
    {"pilot-link-3", -20.6, -5, {
        {"bomb-echo-link-3", 6, 0, 246, .88, 790, 6400, -5},
        {"overload", 128, 0, 850, 1.01, 50, 1150, 0, 0, 385, .67},
        {"extra-ring-fall", 40, 41, 461, .85, 650, 5130, -7, .49, 214},
        {"rose-glass", 0, 87, 580, .82, 310, 3290, -5, -.53, 266},
        {"reverb-transmit", 92, 268, 239, .51, 310, 2670, -9, .72}}},
    // Around the canopy: keep the near-miss light enough to repeat. The
    // cracking canopy is distinct from the much later impact on the hull.
    {"near-miss", -26.2, -11, {
        {"near-miss", 18, 0, 219, 1.14, 730, 5600, -1, 0, 102, .62},
        {"canopy-wake", 4490, 1, 190, .76, 310, 2850, -4},
        {"slackline-snap", 35, 6, 142, .62, 1060, 8100, -5}}},
    {"canopy-strike", -20.6, -6, {
        {"canopy-strike", 2, 0, 182, .75, 390, 8000, -1},
        {"armor-boss", 53, 0, 166, .76, 65, 570, 0},
        {"armor-seam", 13, 58, 103, .65, 760, 5120, -6, -.52}}},
    {"breach", -21, -6, {
        {"breach", 0, 0, 627, .93, 49, 6200, 0},
        {"bomb-fan-center", 44, 0, 312, .86, 50, 970, -1},
        {"extra-ring-fall", 23, 25, 381, .71, 330, 5390, -5, .37},
        {"disengage", 129, 112, 751, .89, 62, 1350, -4, -.18, 372, .52}}},
    {"curtain-coils", -22, -8, {
        {"wire-tension", 17, 0, 432, .74, 480, 5400, -3, -.26, 172, 1.17},
        {"valve-intake", 7, 0, 515, .64, 180, 1700, -2, 0, 172, 1.14},
        {"extra-gear", 277, 3, 94, .73, 510, 4600, -3, .37},
        {"extra-gear", 277, 153, 85, .88, 630, 5100, -3, -.37},
        {"extra-gear", 277, 303, 75, 1.06, 760, 5800, -3, .17}}},
    {"redline", -21.7, -7, {
        {"reactor-trip", 2, 0, 295, .81, 270, 4700, -4, -.21},
        {"spring-head", 146, 0, 507, .72, 85, 1680, 0},
        {"relay-triplet", 12, 43, 572, .94, 600, 5210, -4, .25},
        {"gate-knocks", 12, 20, 252, .68, 110, 680, -3}}},
    // Power dies at t=0. Bridge to the boss-specific rupture at 640 ms
    // without obscuring the separate core burst at 2160 ms.
    {"reactor-trip", -20.4, -6, {
        {"reactor-trip", 15, 0, 431, .72, 380, 5800, -3},
        {"armor-boss", 52, 0, 190, .64, 95, 870, -2},
        {"vortex-intake", 115, 8, 676, 1.12, 41, 870, 0, 0, 192, .42},
        {"slackline-snap", 31, 156, 248, .58, 530, 5300, -8, .51},
        {"extra-gear", 214, 298, 351, .84, 280, 3640, -5, -.48, 136, .53}}},
    // Restore a hard edge at the instant of the final burst. Keep the
    // existing, longer district-specific decay behind it.
    {"wreck-rail-core", -18.6, -4.5, {
        {"wreck-rail-core", 0, 0, 1320, .96, 41, 8200, 0},
        {"bomb-fan-center", 24, 0, 340, .85, 53, 960, -1},
        {"extra-ring-fall", 11, 21, 570, .80, 450, 5400, -5, .3}}},
    {"wreck-wing-core", -18.6, -4.5, {
        {"wreck-wing-core", 0, 0, 1190, .87, 46, 8300, 0},
        {"hull-rupture", 45, 0, 565, .89, 50, 2160, -2},
        {"slackline-snap", 30, 165, 276, .59, 310, 6100, -6, -.63}}},
    {"wreck-relay-core", -18.6, -4.5, {
        {"wreck-relay-core", 0, 0, 1250, .93, 44, 7900, 0},
        {"armor-boss", 36, 0, 225, .60, 78, 3260, -2},
        {"pressure-reversal", 73, 76, 526, .84, 51, 1240, -3, .24}}},
    {"wreck-sluice-core", -18.5, -4.5, {
        {"wreck-sluice-core", 0, 0, 1490, .95, 41, 7200, 0},
        {"valve-strike", 9, 0, 180, .54, 470, 4300, -4},
        {"breach", 30, 1, 570, .80, 44, 1400, -1}}},
    {"wreck-crown-core", -18.5, -4.5, {
        {"wreck-crown-core", 0, 0, 1660, .96, 41, 7900, 0},
        {"hull-rupture", 42, 0, 663, .81, 52, 2580, -1},
        {"extra-ring-fall", 26, 61, 711, .59, 490, 5050, -6, .46},
        {"rose-glass", 18, 306, 926, .67, 380, 3900, -9, -.46, 429}}},
    {"wreck-mirror-core", -18.5, -4.5, {
        {"overload", 68, 0, 1520, .78, 46, 2600, 0, 0, 674, .56},
        {"extra-ring-fall", 12, 0, 769, .63, 310, 5400, -3, .12},
        {"rose-glass", 4, 124, 930, .74, 370, 5500, -6, -.40},
        {"return-scan", 155, 380, 811, .55, 420, 4150, -8, .43, 312},
        {"reverb-transmit", 96, 892, 343, .40, 480, 3600, -13, -.54}}},
    // Short mechanical controls and a pressure seal on departure. Keep
    // deterministic pitch on repeated control feedback and warning tones.
    {"menu-step", -31, -15, {
        {"menu-step", 8, 0, 56, .77, 1050, 6800, -2},
        {"extra-gear", 274, 1, 67, .80, 380, 2800, 0},
        {"gate-knocks", 13, 3, 64, 1.13, 170, 630, -4}}},
    {"menu-confirm", -23, -8, {
        {"menu-confirm", 0, 1, 218, .81, 430, 5800, -4, -.17},
        {"gate-knocks", 7, 0, 211, .88, 92, 960, 0},
        {"carriage-contactor", 18, 35, 212, .71, 570, 4300, -5, .22}}},
    {"menu-back", -25, -10, {
        {"menu-back", 0, 0, 185, .75, 570, 3600, -2},
        {"extra-gear", 288, 16, 153, .88, 260, 2580, -2, 0, 72, .48},
        {"gate-knocks", 29, 1, 151, .78, 119, 615, -1}}},
    {"signal", -23, -7, {
        {"signal", 0, 0, 796, .92, 580, 5470, -4, .23},
        {"gate-knocks", 3, 0, 245, .82, 112, 1300, -2},
        {"valve-intake", 65, 41, 635, .72, 260, 3110, -5, -.44},
        {"disengage", 0, 112, 751, .70, 66, 1250, 0, 0, 340, 1.08}}},
    {"bomb-reload", -23, -8, {
        {"bomb-reload", 21, 0, 377, .86, 670, 5500, -2},
        {"gate-knocks", 5, 0, 146, 1.1, 156, 1250, -2},
        {"armor-boss", 50, 196, 172, .79, 96, 950, 0}}},
    {"power-coupler", -23, -8, {
        {"power-coupler", 34, 0, 425, .92, 790, 4750, -1},
        {"extra-gear", 289, 1, 159, .76, 510, 3300, -5},
        {"boss-salvo", 13, 144, 192, .85, 141, 880, -2, 0, 94, 1.02}}},
};
