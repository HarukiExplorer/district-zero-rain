// Included inside Presentation::Impl. A gallery and a live flight can
// ask for the same painting without importing the other five districts.
static constexpr auto artFiles=[] {
    std::array<const char*,ArtCount> name{};
    name[Key]="keyart";
    name[RainQuarter]="rain-quarter";
    name[City]="district";
    name[Bridge]="viaduct";
    name[Spire]="spire";
    name[Ship]="interceptor";
    name[Sentinel]="sentinel";
    name[Dawn]="finale";
    name[ScoutArt]="scout";
    name[LancerArt]="lancer";
    name[RelayArt]="district-relays";
    name[Tideworks]="tideworks";
    name[RelayFaces]="RelayFaces";
    name[NagiStanding]="nagi-standing";
    name[RitsuStanding]="ritsu-standing";
    name[IoriStanding]="iori-standing";
    name[DistantSkyline]="distant-skyline";
    name[FacadeSheet]="flyby-facade";
    name[RoofSheet]="district-roofs";
    name[KohakuPortrait]="pilot-kohaku";
    name[ShionPortrait]="pilot-shion";
    name[KohakuStanding]="kohaku-standing";
    name[ShionStanding]="shion-standing";
    name[HoundPilot]="hound-pilot-standing";
    name[RavenPilot]="raven-pilot-standing";
    name[ReverbPilot]="reverb-pilot-standing";
    name[UndertowPilot]="undertow-pilot-standing";
    name[SentinelPilot]="sentinel-pilot-standing";
    name[DistrictWardens]="district-wardens";
    name[MidPilot1]="midboss-01-standing";
    name[MidPilot2]="midboss-02-standing";
    name[MidPilot3]="midboss-03-standing";
    name[MidPilot4]="midboss-04-standing";
    name[MidPilot5]="midboss-05-standing";
    name[MidbossAirframes]="midboss-airframes";
    name[BossDroneAirframes]="boss-drone-airframes";
    name[LeveeStation]="levee-station";
    name[SeventhCar]="seventh-car";
    name[EscortTrack]="escort-track";
    name[BlockadeWarden]="blockade-warden";
    name[RikkaStanding]="rikka-standing";
    name[SaeStanding]="sae-standing";
    name[ObservatoryAirframes]="observatory-airframes";
    name[ObservatoryRoad]="observatory-approach";
    name[ObservatoryHorizon]="horizon-observatory";
    name[KiteHull]="interceptor-kite";
    name[EchoHull]="interceptor-echo";
    name[TapeSleeve]="listening-room";
    name[FlightHangar]="flight-hangar";
    name[SidingClear]="clear-siding";
    name[ViaductClear]="clear-viaduct";
    name[ReceiverClear]="clear-receiver";
    name[BootsClear]="clear-bootsteps";
    name[GateClear]="clear-gate";
    name[ChartClear]="clear-chart";
    name[ConsolePlates]="console-plates";
    name[ConsoleInstruments]="console-instruments";
    name[ConsoleColumns]="console-columns";
    name[ConsoleControls]="console-controls";
    name[ConsoleWireless]="console-wireless";
    name[StationBadges]="station-badges";
    name[NavigationBezel]="navigation-bezel";
    name[FlightLogbook]="flight-logbook";
    name[StationSignals]="station-signals";
    name[ConsoleHousing]="console-housing";
    name[YardPavement]="yard-pavement";
    name[CrossingFloor]="arena-crossing";
    name[ViaductFloor]="arena-viaduct";
    name[RelayFloor]="arena-relay";
    name[SluiceFloor]="arena-sluice";
    name[NaveFloor]="arena-nave";
    name[QuarterHorizon]="horizon-old-quarter";
    name[ViaductHorizon]="horizon-viaduct";
    name[RelayHorizon]="horizon-spire-network";
    name[SluiceHorizon]="horizon-tideworks";
    name[CathedralHorizon]="horizon-cathedral";
    name[ObservatoryFloor]="arena-observatory";
    name[ReceiverCheck]="receiver-check";
    name[ServiceCaps]="service-caps";
    name[SupplyCaps]="supply-caps";
    return name;
}();
static_assert(std::all_of(artFiles.begin(),artFiles.end(),[](const char* name){return name!=nullptr;}));

// Keep exactly one KTX decode in flight. Tsukino's loader only reads
// the cooked file here. Registration, texture creation and PNG fallback
// must stay on the render thread. The task owns its path, never the scene.
using Painting=Tsukino::Core::Ref<Tsukino::Asset::IAsset>;
std::future<Painting> reading;
Art readingId{ArtCount};
bool prefetchEnabled{};
std::array<bool,ArtCount> previewed{};

static std::string paintingPath(Art id) {
    return std::string("Assets/Art/")+artFiles[id];
}

// The three interceptor skins, Sentinel and the enamel inserts stay
// below half size even in the 2160p hangar and battle. Start those KTX
// textures at the first filtered level. Leave the raw PNG path alone.
static Painting readPainting(const Tsukino::Core::Path& path) {
    static const auto rules=[] {
        auto result=Tsukino::Core::CreateRef<Tsukino::Asset::TextureImportRules>();
        Tsukino::Asset::TextureImportRule small;
        small.allowMipSkip=true;
        for(const auto id:{Ship,KiteHull,EchoHull,Sentinel,ServiceCaps,SupplyCaps})
            result->Add(paintingPath(id)+".ktx",small);
        result->SetMipSkip(1);
        return result;
    }();
    return Tsukino::Asset::TextureLoader{rules}.Load(path);
}

bool requestArtwork(Art id) {
    if(!prefetchEnabled || artRequested[id] || previewed[id] || reading.valid()) return false;
    previewed[id]=true;
    const auto path=Tsukino::IO::FileSystem::GetAssetRootPath()/(paintingPath(id)+".ktx");
    if(!Tsukino::IO::FileSystem::Exists(path)) return false;
    try {
        reading=std::async(std::launch::async,[path] { return readPainting(path); });
        readingId=id;
        return true;
    } catch(const std::system_error&) {
        prefetchEnabled=false; // Keep the direct request path on constrained hosts.
        return false;
    }
}

Painting preparedArtwork(Art id) {
    if(!reading.valid() || id!=readingId) return {};
    readingId=ArtCount;
    try { return reading.get(); }
    catch(const std::exception&) {
        prefetchEnabled=false;
        return {};
    }
}

void loadArtwork(Art id,Painting asset) {
    const auto& assetRoot=Tsukino::IO::FileSystem::GetAssetRootPath();
    const auto stem=paintingPath(id);
    const std::string cooked=stem+".ktx";
    Tsukino::Asset::AssetHandle handle;
    if(asset || Tsukino::IO::FileSystem::Exists(assetRoot/cooked)) {
        if(!asset) asset=readPainting(assetRoot/cooked);
        if(asset) {
            handle=Tsukino::Asset::AssetHandleGenerator::GenerateFromKey(cooked);
            asset->SetHandle(handle);
            context->assetManager->RegisterAsset(handle,asset);
        }
    } else {
        // Absolute game keys would put the importer's KTX beside the PNG,
        // where the next launch would mistake it for a packaged asset.
        handle=context->assetManager->Load(Tsukino::Core::Path(stem+".png"));
    }
    auto texture=std::static_pointer_cast<Tsukino::Asset::TextureAsset>(context->assetManager->Get(handle));
    artRequested[id]=true;
    if(texture && texture->width && texture->height) {
        // Direct PNG launches can have an older one-level local cache.
        // The packaged atlases already contain the filtered levels.
        if(id==RoofSheet || id==FacadeSheet || id==ServiceCaps || id==SupplyCaps || (id>=ConsolePlates && id<=ConsoleHousing))
            texture->generateMips=true;
        artImages[id]={resources->GetTexture(*texture),{0,0,static_cast<int>(texture->width),static_cast<int>(texture->height)}};
        if(artImages[id].texture.IsValid()) return;
    }
    artworkFailed=true;
    Tsukino::Core::Log::Error("Unable to load game artwork: "+stem);
}

Image artwork(Art id) {
    if(!artRequested[id]) loadArtwork(id,preparedArtwork(id));
    return artImages[id];
}

static Art encounterSheet(int d,bool mid) {
    if(d==ExtraSector-1) return ObservatoryAirframes;
    if(mid) return MidbossAirframes;
    return d==FinalSector-1?Sentinel:DistrictWardens;
}

// Mesh creation stays on the render thread. A pilot can back out of a
// district and come back later without rebuilding the finished sections.
bool prepareStreetSection(int d) {
    auto& next=streetsReady[d];
    if(next>=YardSections || !facadeConstants.IsValid()) return false;
    auto& section=facades[d][next];
    section.mesh=resources->CreateMesh(districtArchitecture(d+1,next,section.extent));
    if(!section.mesh.gpu) artworkFailed=true;
    ++next;
    return true;
}

// Only request one painting at a time. Re-evaluate the likely destination
// each frame, so rapid taps never queue six districts or block a new route.
void prepareArtwork(const Game& g) {
    if(!prefetchEnabled) return;
    if(reading.valid()) {
        if(reading.wait_for(std::chrono::seconds(0))!=std::future_status::ready) return;
        const auto id=readingId;
        if(auto asset=preparedArtwork(id)) loadArtwork(id,std::move(asset));
    }
    const auto stage=[&](std::initializer_list<Art> candidates) {
        for(auto id:candidates) if(requestArtwork(id)) return true;
        return false;
    };
    const auto hangar=[&] {
        return stage({ConsoleWireless,KohakuPortrait,ShionPortrait,FlightHangar,standingFor(g.pilot),
                      Ship,KiteHull,EchoHull,LancerArt});
    };
    const auto structures=[&] {
        return facadeConstants.IsValid() && stage({FacadeSheet,RoofSheet,YardPavement});
    };
    const auto district=[&](int d) {
        // A regular departure uses the station sign on its very first frame.
        if(g.training.lesson==Lesson::Off && !g.express.selected() && !g.express.entered() &&
           stage({StationSignals,StationBadges})) return true;
        if(stage({ConsoleColumns,SupplyCaps,backgrounds[d],scenery[d].floor,scenery[d].horizon}) || structures()) return true;
        return g.screen!=Screen::Playing && prepareStreetSection(d);
    };
    if(g.intermission.visible() || g.options.open) return;
    const auto selected=std::clamp(g.practiceSector,1,ExtraSector)-1;
    if(g.screen==Screen::Title) {
        if(g.titleAction==TitleAction::Music && stage({TapeSleeve,ConsoleControls})) return;
        if(g.titleAction==TitleAction::Settings && stage({ReceiverCheck,ConsoleControls})) return;
        if(g.titleAction==TitleAction::Practice && requestArtwork(backgrounds[selected])) return;
        if(stage({ConsoleWireless,StationBadges,Ship,KiteHull,EchoHull}) || hangar()) return;
        // Keyboard and pad shortcuts can bypass the highlighted lever.
        stage({backgrounds[selected],ConsoleControls,TapeSleeve,ReceiverCheck});
        return;
    }
    // Prepare the same physical card the rack will display. No background
    // queue: a fresh selection replaces the old plan on the following frame.
    const auto card=[&](const TechniqueTake& t,bool portrait) {
        const int d=t.sector-1;
        return stage({scenery[d].horizon,scenery[d].floor,encounterSheet(d,t.midboss()),shipFor(t.pilot)}) ||
               (portrait && requestArtwork(t.midboss()?midbossPilots[d]:enemyPilots[d]));
    };
    if(g.screen==Screen::PracticeSelect) {
        if(!g.practicePlan.direct() &&
           stage({encounterSheet(selected,true),midbossPilots[selected]})) return;
        if(const auto* recording=g.journalCover()) {
            const auto& volume=recording->sector==ExtraSector?g.observatoryJournal:g.journal;
            if(card(*recording,!TechniqueDirectory::canTurn(volume))) return;
        }
        if(selected+1<ExtraSector && requestArtwork(backgrounds[selected+1])) return;
        hangar();
        return;
    }
    if(g.screen==Screen::TechniqueSelect) {
        const auto& volume=g.practiceJournal();
        const int index=g.techniqueAt(g.techniqueCursor);
        if(index<0) return;
        const auto& take=volume[index];
        if(card(take,true)) return;
        if(!g.studyingTechnique && g.canTurnOpponent()) {
            // Only the adjacent stops on the selector, never an entire district list.
            for(int step:{1,-1}) {
                auto next=g.directory;
                next.turn(volume,step);
                if(!next.opponent) continue; // Returning to All keeps the current card.
                const int other=next.index(volume,0);
                if(other>=0 && card(volume[other],true)) return;
            }
        }
        if(stage({BossDroneAirframes,StationSignals,ConsoleWireless}) || district(take.sector-1)) return;
        if(g.hasBothJournals() && !g.studyingTechnique &&
           (g.directory.opponent==FinalSector*2 || hover==MenuCommand::OpenTechniques)) {
            const auto& alternate=g.observatoryPage?g.journal:g.observatoryJournal;
            card(alternate.back(),!TechniqueDirectory::canTurn(alternate));
        }
        return;
    }
    if(g.screen==Screen::DifficultySelect || g.screen==Screen::PilotSelect || g.screen==Screen::Prologue) {
        const int d=g.extra?ExtraSector-1:g.practice?selected:0;
        if(hangar()) return;
        if(g.screen==Screen::PilotSelect && stage({NagiStanding,KohakuStanding,ShionStanding})) return;
        if(!g.practice && !g.express.selected() && !g.training.active() &&
           stage({g.extra?ObservatoryHorizon:LeveeStation,ConsoleWireless})) return;
        if(district(d)) return;
        if(g.practice && g.practicePlan.direct()) {
            stage({encounterSheet(d,g.practicePlan.interceptor()),BossDroneAirframes});
        }
        else stage({SeventhCar,EscortTrack,ScoutArt,RelayArt,BlockadeWarden});
        return;
    }
    if(g.screen==Screen::SectorClear && !g.extra && g.sector>=1 && g.sector<FinalSector) {
        district(g.sector);
        return;
    }
    if(g.screen==Screen::PracticeClear) {
        if(const auto stop=g.nextPractice()) {
            const int d=stop->district-1;
            if(district(d) || stop->start==PracticeStart::Road) return;
            const bool mid=stop->start==PracticeStart::Midboss;
            stage({encounterSheet(d,mid),mid?midbossPilots[d]:enemyPilots[d]});
        }
        return;
    }
    if(g.screen!=Screen::Playing && g.screen!=Screen::Dialogue) return;
    if(g.review.open() || g.drillIndex>=0) return;
    if(g.practice && stage({NavigationBezel,FlightLogbook})) return;
    if(g.training.active()) return;
    const int d=std::clamp(g.sector,1,ExtraSector)-1;
    if(g.express.entered()) {
        if(stage({ScoutArt,LancerArt,RelayArt,BlockadeWarden,SeventhCar})) return;
        if(d==0) district(1);
    } else if(!g.midbossCleared() && !g.bossPhase && !g.midbossActive()) {
        // A quick launch can outrun the hangar's district prefetch.
        // Finish prefetching the street one sheet at a time. Otherwise
        // the first yard frame decodes walls, roofs and paving together
        // while the player is already dodging a live volley.
        if(g.difficulty==Difficulty::Ultimate && requestArtwork(BlockadeWarden)) return;
        if(stage({ScoutArt,LancerArt,RelayArt}) || structures()) return;
        if(g.sectorTime>g.interceptionTime()-5.f)
            stage({encounterSheet(d,true),midbossPilots[d],ConsoleWireless,standingFor(g.pilot),ConsoleControls});
    } else {
        if(stage({BossDroneAirframes,StationSignals,ConsoleWireless})) return;
        if(g.midbossCleared() || g.bossPhase)
            stage({encounterSheet(d,false),enemyPilots[d]});
    }
}
