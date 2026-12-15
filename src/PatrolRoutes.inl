// Rehearse a formation once, before its first visible frame. Once committed,
// every ship follows its own score even if all of its neighbours are killed.
namespace traffic {
constexpr float GuardEnd=6.35f;
static float exitTime(const Enemy& e) { return e.kind==EnemyKind::Relay?6.6f:5.f; }

// Separate the vertical clock and the swing from the horizontal station.
// During entry we can try many stations against one set of curve samples.
static float wing(const Enemy& e,float x,float width) {
    if(e.kind==EnemyKind::Scout) return std::clamp((x/width-.5f)*7.f,-1.f,1.f);
    if(e.kind==EnemyKind::Warden) return x<width*.5f?1.f:-1.f;
    return 1.f;
}

static Vec2 track(const Enemy& e,float age,float start,int sector,float width) {
    if(e.kind==EnemyKind::Scout) {
        constexpr std::array amplitude{14.f,38.f,23.f,31.f,20.f,36.f};
        constexpr std::array rate{.96f,1.32f,1.58f,.92f,1.06f,1.44f};
        const float entry=std::clamp(-start/150.f,0.f,1.f);
        return {width/480.f*amplitude[sector-1]*(std::sin(age*rate[sector-1]+entry)-std::sin(entry)),
                start+age*(110.f+8.f*sector)};
    }
    if(e.kind==EnemyKind::Warden) {
        const float bank=smootherUnit(age/1.85f),leave=std::max(0.f,age-GuardEnd);
        return {std::min(84.f,width*.105f)*bank-108.f*leave,
                std::lerp(start,54.f,bank)+bank*4.f*std::sin(std::min(GuardEnd,age)*2.f)-195.f*leave};
    }
    // Three staggered decks, each one wing span below the previous one.
    const float hover=104.f+float(e.variant%3)*46.f;
    return {width*(19.f/480.f)*std::sin(age*.85f+e.variant),
            std::min(hover,start+age*123.f)+(std::max(0.f,age-exitTime(e))+e.leaving)*176.f};
}

static Vec2 flight(const Enemy& e,float age,int sector,float width) {
    auto p=track(e,age,e.origin.y,sector,width);
    p.x=e.origin.x+wing(e,e.origin.x,width)*p.x;
    if(e.opensInboard && !e.leaving) {
        // Keep the opening ring in full view for its first shot.
        const float t=age-(25.f-e.origin.y)/123.f;
        const float sweep=smootherUnit(t/.72f)*(1.f-smootherUnit((t-1.90f)/1.15f));
        p.x=std::lerp(p.x,width*(e.origin.x<width*.5f?.46f:.54f),sweep);
        p.y=std::lerp(p.y,212.f,sweep);
    }
    return p;
}

// Reserve the air over the decks through the last stationary relay's
// departure. Beyond that height the patrols are already flying apart.
constexpr int Beats=74;
constexpr float Step=.10f;
struct Occupant { Vec2 pos; float radius; };
using Schedule=std::vector<std::array<Occupant,Beats>>;
static float clearance(const Enemy& e) { return e.radius+7.f; } // include the wings

static Vec2 chooseLane(const Enemy& e,const Schedule& paths,
                       int sector,float width) {
    Vec2 best=e.origin;
    float cost=std::numeric_limits<float>::max();
    const float span=clearance(e);
    // Try the written position first. Small changes to entry time cost
    // more than a few pixels of lateral travel, especially a late arrival.
    for(int beat:{0,-1,1,-2,2,-3,3,-4,4}) {
        const float start=e.origin.y-29.f*beat;
        const float delay=beat*beat*(beat>0?190.f:80.f);
        if(start>-14.f || delay>=cost) continue;
        std::array<Vec2,Beats> course;
        for(int k=0;k<Beats;++k) course[k]=track(e,k*Step,start,sector,width);
        for(int i=0;i<=56;++i) {
            const float dx=((i+1)/2)*(i%2?-5.f:5.f);
            float loss=dx*dx*.048f+delay;
            if(loss>=cost) break;
            const float x=e.origin.x+dx*width/480.f;
            if(x<span || width-x<span) continue;
            const float motion=wing(e,x,width);
            if(e.kind==EnemyKind::Warden && motion!=wing(e,e.origin.x,width)) continue;
            for(int k=0;k<Beats && loss<cost;++k) {
                const Vec2 p{x+motion*course[k].x,course[k].y};
                if(p.y<0.f) continue;
                if(p.y>FieldHeight+25.f) break;
                if(e.kind!=EnemyKind::Warden && std::min(p.x,width-p.x)<span) {
                    loss=cost;
                    break;
                }
                for(const auto& path:paths) {
                    const auto& other=path[k];
                    const float gap=span+other.radius+2.f;
                    const float r2=distanceSquared(other.pos,p);
                    if(r2>=gap*gap || other.pos.y< -18.f || other.pos.y>FieldHeight+20.f) continue;
                    // Weight a hidden firing port much more than brushing wings.
                    const float overlap=gap-std::sqrt(r2);
                    loss+=overlap*overlap*(2.f+overlap*overlap*.19f);
                }
            }
            if(loss<cost) {cost=loss;best={x,start};}
        }
    }
    return best;
}

static void route(std::vector<Enemy>& patrol,std::size_t first,int sector,float width) {
    Schedule paths;
    paths.reserve(patrol.size());
    const auto reserve=[&](const Enemy& e) {
        auto& path=paths.emplace_back();
        for(int k=0;k<Beats;++k) path[k]={flight(e,e.age+k*Step,sector,width),clearance(e)};
    };
    for(std::size_t i=0;i<first;++i) reserve(patrol[i]);
    // Large airframes hold station. Scouts thread the remaining lanes.
    for(bool scouts:{false,true}) {
        for(std::size_t i=first;i<patrol.size();++i) {
            auto& e=patrol[i];
            if((e.kind==EnemyKind::Scout)!=scouts) continue;
            if(!e.opensInboard) e.pos=e.origin=chooseLane(e,paths,sector,width);
            reserve(e);
        }
    }
}
} // namespace traffic
