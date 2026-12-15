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
    return name;
}();
static_assert(std::all_of(artFiles.begin(),artFiles.end(),[](const char* name){return name!=nullptr;}));

void loadArtwork(Art id,const char* name,const Tsukino::Core::Path& assetRoot) {
    const std::string stem=std::string("Assets/Art/")+name;
    const std::string cooked=stem+".ktx";
    Tsukino::Asset::AssetHandle handle;
    if(Tsukino::IO::FileSystem::Exists(assetRoot/cooked)) {
        auto asset=Tsukino::Asset::TextureLoader{}.Load(assetRoot/cooked);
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
    if(texture && texture->width && texture->height) {
        // Direct PNG launches can have an older one-level local cache.
        // The packaged atlases already contain the filtered levels.
        if(id==RoofSheet || id==FacadeSheet || (id>=ConsolePlates && id<=ConsoleHousing))
            texture->generateMips=true;
        artImages[id]={resources->GetTexture(*texture),{0,0,static_cast<int>(texture->width),static_cast<int>(texture->height)}};
        if(artImages[id].texture.IsValid()) return;
    }
    artworkFailed=true;
    Tsukino::Core::Log::Error("Unable to load game artwork: "+stem);
}

Image artwork(Art id) {
    if(!artRequested[id]) {
        artRequested[id]=true;
        loadArtwork(id,artFiles[id],Tsukino::IO::FileSystem::GetAssetRootPath());
    }
    return artImages[id];
}
