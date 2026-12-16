namespace {
constexpr std::array<Phrase,5> lessonNames{{
    {"低速と受信","Focus & signal"},
    {"ショット","Fire"},
    {"火力の強化","Power up"},
    {"予兆の読み方","Read the cues"},
    {"ボム","Bomb"}
}};
constexpr std::array<Phrase,5> relayLessons{{
    {"敵弾をかすめる","Graze a round"},
    {"低速で撃ち返す","Return fire"},
    {"中継機を落とす","Cut the stream"},
    {"交差する弾を読む","Read the crossing"},
    {"残った一機を狙う","Cut the last relay"}
}};
struct LessonCaption { std::string_view prompt; std::string keys; std::string_view detail; };

LessonCaption trainingCaption(const Game& game,PromptDevice device) {
    const auto tr=[&](const char* ja,const char* en) {
        return game.settings.language==Language::English ? en : ja;
    };
    const auto& drill=game.training;
    const auto& map=game.settings.controls;
    using C=FlightControls;
    switch(drill.lesson) {
    case Lesson::TestFlight: {
        const auto& range=game.testFlight;
        const bool automatic=game.settings.get(Setting::AutoShot);
        if(game.player.deathbombTime>0.f)
            return {tr("今ならボムで復帰","Bomb to recover"),map.hint(C::Bomb,device),
                    tr("接触直後の金の目盛りが消えるまでに、ボムを押してみよう。","Press Bomb before the gold arc disappears to survive a hit.")};
        if(range.salute>0.f)
            return {tr("試験飛行クリア","Test complete"),std::string(ReportBackKey.label(device)),
                    tr("このまま自由に飛べる。ほかの機体を試すときはパイロット選択に戻ろう。","Keep flying as long as you like. Return to pilot select to try another ship.")};
        if(game.player.wingsReady)
            return {tr("低速を離して撃つ","Release focus & fire"),automatic?"AUTO":map.hint(C::Shot,device,true),
                    tr("水色の弧が消える前に、低速を解除して通常射撃。両翼からも弾が出る。","Release Focus and fire a bonus volley before the cyan arcs run out.")};
        if(!range.destroyed && !game.player.firing)
            return {tr("正面の標的を撃つ","Fire at the target"),automatic?"AUTO":map.hint(C::Shot,device,true),
                    tr("通常と低速で攻撃が変わる。標的は何度でも戻ってくる。","Compare normal and focused shots. Targets keep coming back.")};
        if(!range.volleys)
            return {tr("水色の帯で低速を維持","Focus in the blue lane"),map.hint(C::Focus,device),
                    tr("帯の中央で弾をかすめよう。自機の目盛りが3つ埋まれば充填完了。","Graze in the middle of the lane. Fill all three marks over your ship to charge the wings.")};
        if(!range.bombs)
            return {tr("専用ボムを試す","Test your bomb"),map.hint(C::Bomb,device),
                    tr("左右の標的が戻ったら、ボムの広がりを見てみよう。3秒ごとに補充される。","Watch the blast as both targets return. Bombs refill every three seconds.")};
        return {tr("自由飛行","Free flight"),map.hint(C::Focus,device),
                tr("低速を押しながら弾をかすめ、離して撃つ。水色の帯が次の練習位置だ。","Graze in focus, then release it and fire. Follow the blue lane for another pass.")};
    }
    case Lesson::Relay: {
        const auto& course=drill.course;
        const bool automatic=game.settings.get(Setting::AutoShot);
        const auto focus=map.hint(C::Focus,device);
        if(course.closing>0.f)
            return {tr("全機撃破","All relays down"),"CLEAR",
                    tr("金の印が出た弾は、発射元が落ちるまでは危険だ。","Even a marked round is dangerous until its relay falls.")};
        if(drill.retry>0.f)
            return {tr("帯へ戻ろう","Back to the strip"),focus,
                    tr("弾の中心には触れず、すぐ脇を通そう。撃破済みの機体は戻らない。","Pass beside each round, clear of its core. Defeated relays stay down.")};
        if(course.direct>0.f)
            return {tr("狙うのは敵弾","Fire into a round"),focus,
                    tr("今のは機体への直撃。次は水色の帯で低速を保ち、敵弾を通して倒そう。","You hit the hull directly. Hold Focus in the strip and hit the next relay through its rounds.")};
        if(std::any_of(game.enemies.begin(),game.enemies.end(),[](const auto& e){return e.relayWindow.lit();}))
            return {tr("金の印の弾を撃つ","Shoot the gold marks"),automatic?"AUTO  +  "+focus:map.hint(C::Shot,device,true),
                    tr("低速のまま連射。金の弧が消える前に中継機を落とすと、その機体の弾が消える。","Stay focused and keep firing. Drop the relay before its gold arcs fade to erase its rounds.")};
        if(course.cuts()==1)
            return {tr("左右どちらかの帯へ","Choose either strip"),focus,
                    tr("2機の射線が交差する。帯で低速を保ち、片方ずつ撃ち返そう。","The paths cross. Hold Focus in either strip to return fire to one relay at a time.")};
        if(course.cuts()==2)
            return {tr("残った帯へ移動","Switch strips"),focus,
                    tr("片方の弾だけが消えた。残る一機の弾をかすめ、低速で撃とう。","Only one set of rounds vanished. Graze the remaining stream and keep firing in Focus.")};
        return {tr("水色の帯でかすめる","Graze in the strip"),focus,
                tr("水色の帯で低速を保とう。弾がすぐ脇を通ると、同じ模様の弾に金の印が付く。","Hold Focus in the blue strip. A close pass puts gold marks on rounds from the same relay.")};
    }
    case Lesson::Receiver:
        if(game.signal.confirmed>0) return {tr("受信完了","Signal received"),"LINKED",tr("その調子。次は標的の下に回り込もう。","Good. Now get below the target.")};
        if(game.signal.syncing) return {tr("そのまま低速を維持","Stay in focus"),map.hint(C::Focus,device),
                tr("内側の水色の輪が一周すると受信完了。","Keep the ship inside until the blue ring fills.")};
        return {tr("白い輪で低速を維持","Focus in the ring"),map.hint(C::Focus,device),
                tr("白い輪に入って低速を保とう。自機の中央に当たり判定が見える。","Move into the white ring and hold Focus to see your hitbox.")};
    case Lesson::Target:
        if(game.settings.get(Setting::AutoShot))
            return {tr("標的の下から狙う","Aim from below"),"AUTO",tr("自動で連射中。ショットボタンを押す間だけ射撃が止まる。","Auto-fire is on. Hold Fire to pause it.")};
        return {tr("標的の下から連射","Fire from below"),map.hint(C::Shot,device,true),
                tr("ショットボタンを押し続けよう。低速に切り替えると正面を狙いやすい。","Hold Fire for a steady stream. Use Focus to tighten your aim.")};
    case Lesson::Pickup:
        return {tr("緑のＰを回収","Collect the green P"),map.hint(C::Focus,device),
                tr("低速で近づくと引き寄せられる。両端の水色の印まで上がれば、遠くの分も回収。","Focus draws in nearby items. Reach the blue side marks to collect across the screen.")};
    case Lesson::Gate:
        if(drill.retry>0) return {tr("同じ隙間でもう一度","Try the same gap"),"RETRY",
                tr("画面上端の二本の線に注目。弾の列が来る前に、隙間の真下へ移動しよう。","Find the two marks above. Move under the gap before the first row reaches you.")};
        if(drill.crossed) return {tr("後ろの列も通す","Wait for row two"),"HOLD",
                tr("二列目が通りすぎるまで、左右に動きすぎないように。","Hold your line until the second row passes.")};
        return {drill.passed?tr("反対の隙間を通る","Take the other gap"):tr("上端の隙間に合わせる","Align with the gap"),drill.passed?"02 / 02":"01 / 02",
            tr("上端に光る二本の印が弾の切れ目。印の間に入ったら、二列目も見送ろう。","The two marks above show the opening. Line up between them and let both rows pass.")};
    case Lesson::Bomb:
        if(game.player.deathbombTime>0.f)
            return {tr("今、ボムで切り返す","Bomb to recover"),map.hint(C::Bomb,device),
                    tr("弾に触れた直後でも、金色の弧が消える前ならボムで助かる。","Even after a hit, you can survive if you bomb before the gold arc fades.")};
        if(drill.saved) return {tr("喰らいボム成功","Last-second save"),"SAVED",
                tr("接触した瞬間にボムで切り返した。本編では猶予が短くなる。","Your bomb saved you after a hit. The campaign gives you less time.")};
        if(drill.usedBomb) return {tr("進路を確保","Path clear"),"CLEAR",
                tr("ボムで近くの弾を消すと、しばらく無敵になる。","Bombs clear nearby rounds and briefly protect your ship.")};
        if(drill.retry>0) return {tr("ボムでもう一度","Try bombing again"),"RETRY",
                tr("進路が塞がれたら、弾の列が近づいたところでボムを使おう。","When the path is blocked, let the front row close in before bombing.")};
        if(drill.bombLive()) {
            if(!game.bullets.empty() && game.bullets.front().pos.y<game.player.pos.y-238.f)
                return {tr("弾を引きつける","Let them close in"),"WAIT",
                        tr("自機に近づくまで待とう。ボムはパイロットごとに攻撃範囲が違う。","Wait until the rounds are near. Each pilot's bomb has a different reach.")};
            return {tr("今、ボムで弾を消す","Bomb now"),map.hint(C::Bomb,device),
                    tr("ボムはパイロットごとに違う。いずれも自機の近くの弾を消せる。","Bombs vary by pilot. All of them clear shots around your ship.")};
        }
        return {tr("次はボムで突破","Get ready to bomb"),map.hint(C::Bomb,device),
                tr("今度は隙間がない。弾の列が迫ってきたら、ボムを一度押そう。","There's no gap this time. Press Bomb once as the rows close in.")};
    default: return {};
    }
}
}

void Presentation::Impl::trainingHud(const Game& g,const FlightLayout& view) {
    const auto& drill=g.training;
    const auto caption=trainingCaption(g,device);
    const bool testing=drill.testing();
    const bool relay=drill.returning();
    const auto& labels=relay?relayLessons:lessonNames;
    const int step=relay?std::min(4,drill.course.step()):int(drill.lesson)-int(Lesson::Receiver);
    const auto& pilot=pilotInfo(g.pilot,language);
    const int accent=testing?(g.player.wingsReady?Gold:int(pilot.accent)):
                     drill.retry>0.f ? Red : relay || drill.lesson==Lesson::Bomb ? Gold : Teal;
    if(!view.sidePanels) {
        const auto& head=view.topHud;
        zoom=std::min(head.width/480.f,head.height/54.f);
        if(zoom<=0) return;
        originX=head.x+(head.width-480*zoom)*.5f;
        originY=head.y+(head.height-54*zoom)*.5f;
        if(relay) {
            code("RELAY    "+digits(step+1,2)+" / 05",9,18,12,accent);
            text(drill.course.direct>0.f?tr("帯に戻って敵弾を狙う","Return to the strip"):tr("帯で低速を保って連射","Focus & fire in the strip"),471,18,13,Ice,Type::Japanese,1);
        } else if(testing) {
            const auto& test=g.testFlight;
            const int done=int(test.destroyed>0)+int(test.volleys>0)+int(test.bombs>0);
            code("TEST FLIGHT   "+digits(done)+" / 3",9,18,13,accent);
            code(ReportBackKey.label(device),471,18,13,Ice,1);
        } else code("TRAINING    "+digits(step+1,2)+" / 05",9,18,12,accent);
        fitted(caption.prompt,9,42,260,19,Paper);
        if(!relay && step==0) text(device==PromptDevice::Gamepad?tr("左スティックで移動","Move with left stick"):tr("矢印キーで移動","Move with arrows"),471,18,13,Ice,Type::Japanese,1);
        else if(drill.lesson==Lesson::Pickup)
            text(tr("左右の水色の印まで上がると一斉回収","Fly to the blue marks to collect all"),471,18,13,Ice,Type::Japanese,1);
        consolePlate(Finish::Ceramic,{277,23,199,29},1,0xffffff,4);
        fitted(caption.keys,376,43,176,16,Letterpress,Type::Mono,.5f);
        return;
    }
    zoom=view.left.height/720.f;
    if(zoom<=0.f) return;
    originX=originY=0;
    const auto [left,right,w]=instrumentDesks(g,view.field.x/zoom,view.right.x/zoom,view.left.width/zoom);
    const float mid=left+w*.5f,end=right+w;
    const float glow=g.settings.glow();
    const bool slim=w<211.f;
    serviceWings(TitleAction::Training,mid,75,106);
    fitted(relay?tr("反撃訓練","Relay drill"):testing?tr("試験飛行","Test flight"):tr("飛行訓練","Flight school"),
           mid,128,w-4,35,Ivory,Type::Display,.5f);
    const auto sign=relay?"R E L A Y   /   R E T U R N":testing?"F R E E   R A N G E":tr("F L I G H T   S C H O O L","B A S I C S");
    fitted(sign,mid,153,w-8,13,Champagne,Type::Display,.5f);
    brassRule(left+2,left+w-2,174);
    if(testing) {
        const auto& test=g.testFlight;
        const std::array results{test.destroyed,test.volleys,test.bombs};
        const std::array stats{tr("標的撃破","Targets"),tr("追加射撃","Wing volleys"),tr("ボム","Bomb")};
        for(int i=0;i<3;++i) {
            const float y=220.f+57.f*i;
            const bool done=results[i]>0;
            pilotLamp(done?Fitting::Turquoise:Fitting::Off,left+12,y,21,glow);
            fitted(stats[i],left+33,y+6,w-93,19,done?Ivory:Ice);
            consolePlate(Finish::Glass,{left+w-53,y-18,53,36},1,0xffffff,6);
            fitted(digits(results[i],2),left+w-26,y+7,36,20,done?Teal:Ice,Type::Mono,.5f);
        }
        brassRule(left+2,left+w-2,381);
        fitted(pilot.weapon,mid,422,w,19,Ivory,Type::Japanese,.5f);
        fitted(pilot.bombName,mid,454,w,19,pilot.accent,Type::Japanese,.5f);
    } else {
        rect(left+11.f,221,2,217,Brass,.54f);
        for(int i=0;i<int(labels.size());++i) {
            const float y=221.f+54.f*i;
            const bool current=step==i;
            const float offset=slim?37.f:66.f;
            if(current) consolePlate(Finish::Lacquer,{left+25,y-23,w-25,46},1.f,0xffffff,7.f);
            pilotLamp(current?Fitting::Amber:i<step?Fitting::Turquoise:Fitting::Off,left+12,y,current?23.f:17.f,glow);
            if(!slim) code(digits(i+1,2),left+38,y+5,14,i<=step?Champagne:Muted);
            fitted(labels[i].in(language),left+offset,y+6,w-offset-12,19,current?Ivory:Ice);
        }
    }
    mountedPilot(g,left,w);
    brassRule(left+2,left+w-2,629);
    fitted((testing?ReportBackKey:KeyLegend{"ESC","START"}).label(device),left,660,w*.48f,14,Champagne,Type::Mono);
    fitted(testing?tr("機体選択へ","Pilot select"):tr("一時停止","Pause"),left+w,662,w*.49f,17,Ice,Type::Japanese,1);

    const float cx=right+w*.5f;
    pilotLamp(drill.retry>0.f?Fitting::Ruby:Fitting::Amber,right+12,68,22,glow);
    fitted(testing?std::string(pilot.callsign)+"  /  TEST":"T A S K    /    "+digits(step+1,2)+"  /  05",
           right+34,73,w-35,15,Champagne,Type::Mono);
    fitted(caption.prompt,cx,125,w,22,Ivory,Type::Japanese,.5f);
    consolePlate(Finish::Ceramic,{right,144,w,46},1,0xffffff,6);
    fitted(caption.keys,cx,174,w-32,20,Letterpress,Type::Mono,.5f);
    wrapped(caption.detail,right,226,w,slim?15.f:17.f,slim?20.f:25.f,1,Ice);
    const auto indicator=[&](float row,std::string_view name,std::string_view value,float amount,int ink) {
        fitted(name,right,row,w*.52f,14,Champagne,Type::Mono);
        fitted(value,end,row,w*.45f,17,ink,Type::Mono,1.f);
        if(amount<0.f) return;
        consolePlate(Finish::Glass,{right,row+9,w,15},1,0xffffff,3);
        rect(right+6,row+14,(w-12)*std::clamp(amount,0.f,1.f),5,ink);
    };
    if(testing) {
        const auto& p=g.player;
        wingIndicator(g,right+w*.5f,354,std::min(61.f,w-127.f));
        indicator(362,"GRAZE",p.wingsReady?"READY":digits(p.grazeChain,2),std::max(0.f,p.chainTime/GrazeWindow),p.wingsReady?Teal:accent);
        indicator(422,"BOMB",p.bombs?"READY":"RELOAD",1.f-g.testFlight.reload/TestFlight::Reload,p.bombs?Teal:Ice);
    } else if(relay) {
        float window=0.f;
        for(const auto& e:g.enemies) window=std::max(window,e.relayWindow.left);
        indicator(367,"RETURN",digits(drill.course.pulses,2),window/GrazeWindow,Gold);
        indicator(431,"CUT",digits(drill.course.rounds,2),-1.f,Teal);
    } else {
        const bool recovery=g.player.deathbombTime>0.f;
        const bool radio=drill.lesson==Lesson::Receiver;
        const bool supply=drill.lesson==Lesson::Pickup;
        const bool shooting=drill.lesson==Lesson::Target;
        const auto label=radio?"SIGNAL":supply?"POWER":shooting?"TARGET":recovery?"SAVE":
                         drill.warning()?"CHARGE":drill.retry>0?"RESET":"LIVE";
        const bool linked=g.signal.confirmed>0.f;
        const float hull=shooting && !g.enemies.empty()?float(g.enemies.front().hp)/std::max(1,g.enemies.front().maxHp):0.f;
        const float rate=radio?(linked?1.f:g.signal.progress):supply?float(g.player.power)/MaxPower:
                         shooting?hull:recovery?g.rescueRemaining():drill.warning()?drill.progress():0.f;
        pressureDial(right+45,395,87,rate,LacquerInk,true);
        fitted(label,right+105,389,w-105,15,Champagne,Type::Mono);
        if(supply) fitted(digits(g.player.power)+" / "+digits(MaxPower),right+105,420,w-105,19,PowerGreen,Type::Mono);
        else if(!shooting && !radio && !recovery && !drill.warning()) {
            pilotLamp(drill.retry>0?Fitting::Ruby:Fitting::Amber,right+116,411,21,glow);
        } else fitted(digits(int(std::clamp(rate,0.f,1.f)*100.f))+"%",right+105,420,w-105,20,accent,Type::Mono);
    }
    brassRule(right+2,end-2,472);
    const std::array<std::string_view,4> controls{tr("移動","Move"),tr("低速","Focus"),tr(slim?"射撃":"ショット","Fire"),tr("ボム","Bomb")};
    const auto& bindings=g.settings.controls;
    using C=FlightControls;
    std::string movement;
    constexpr std::array directions{C::Up,C::Left,C::Down,C::Right};
    const bool shortNames=std::all_of(directions.begin(),directions.end(),
                                      [&](auto action) {return bindings.label(action).size()==1;});
    for(const auto action:directions) {
        if(!movement.empty() && !shortNames) movement+=" ";
        movement+=bindings.label(action);
    }
    if(device==PromptDevice::Gamepad) movement="D-PAD / STICK";
    const std::array<std::string,4> keys{movement,
        bindings.hint(C::Focus,device),bindings.hint(C::Shot,device,true),bindings.hint(C::Bomb,device)};
    for(int i=0;i<(relay?3:4);++i) {
        const float y=509+46.f*i;
        const bool ready=i==3 && (testing?g.player.bombs>0:drill.bombLive() && caption.keys!="WAIT");
        // The movement lamp follows actual steering, including the
        // analogue stick. The gold lamp marks bomb availability.
        const bool down=(i==0 && std::abs(exhaustDrift.x)+std::abs(exhaustDrift.y)>.08f) ||
                        (i==1 && g.player.focused) || (i==2 && g.player.firing);
        const float key=std::min(w*.61f,146.f);
        pilotLamp(ready?Fitting::Amber:down?Fitting::Turquoise:Fitting::Off,right+8,y-1,15,glow);
        fitted(controls[i],right+22,y+5,w-key-27,16,down||ready?Ivory:Ice);
        if(i) controlKey(end-key,y-13,key,keys[i],down || ready);
        else ivoryKey(end-key,y-13,key,keys[i],down);
    }
}

void Presentation::Impl::testFlightGuide(const Game& g) {
    const auto& test=g.testFlight;
    const float centre=test.centre(g.fieldWidth);
    const float u=test.charge();
    const float tail=test.age-test.due(TestFlight::Pairs-1);
    const float open=1.f-ease(test.fade(FieldHeight));
    const float bank=1.f-ease((tail-.08f)/.28f);
    const float light=test.released ? 1.f-ease((test.age-test.due(test.released-1))/.17f) : 0.f;
    const int ink=bulletInk(BulletKind::Orb,g.sector);
    // Two physical ports at the rim. Only the narrow inlay is a graze lane.
    const float safe=TestFlight::Spacing-TestFlight::Radius-PlayerHitRadius-1.f;
    const bool inside=std::abs(g.player.pos.x-centre)<=safe;
    rect(centre-safe,0,2*safe,FieldHeight,Teal,open*(inside?.16f:.09f));
    for(int side:{-1,1}) {
        const float x=test.outlet(g.fieldWidth,side);
        const float edge=centre+side*safe;
        for(int i=0;i<16;++i) {
            const float y=22.f+40.f*i;
            rect(edge-.6f,y,1.2f,11.f,Teal,.60f*open);
        }
        const float y=std::clamp(g.player.pos.y,42.f,FieldHeight-17.f);
        const float tip=centre+side*28.f;
        line(tip,y,tip+side*9,y-7,2,Teal,.9f*open);
        line(tip,y,tip+side*9,y+7,2,Teal,.9f*open);
        if(bank<=0.f) continue;
        rect(x-7,0,14,14,Ink,.95f*bank);
        stroke(x-7,0,14,14,ink,bank);
        rect(x-2,0,4,11,Paper,(.34f+.66f*u)*bank);
        line(x-5,16,x,21,1.6f,ink,bank);
        line(x,21,x+5,16,1.6f,ink,bank);
        // The light belongs to one port. Do not wash the cyan graze lane red.
        const float flare=2.f*(TestFlight::Spacing-safe);
        shape(art::Halo,x,8,flare*(.82f+.18f*light),44+23*light,ink,
              (.18f+.22f*u+.45f*light)*bank*g.settings.glow());
        for(int i=0;i<TestFlight::Pairs;++i)
            rect(x+side*(14.f+8.f*i)-2,2,4,10,i<test.released?Muted:ink,bank*(i<test.released?.5f:.95f));
        const float a=x+side*36;
        line(a,6,a+side*56,6,2,Muted,bank*.6f);
        line(a+side*56*(1.f-u),6,a+side*56,6,2,ink,bank);
    }
    for(const auto& target:g.enemies) {
        if(target.pos.y<36.f) continue;
        const float w=target.radius+6.f;
        const float y=target.pos.y-w-11.f;
        rect(target.pos.x-w-2,y-2,w*2.f+4,7,Ink,.82f);
        rect(target.pos.x-w,y,2*w,3,Muted,.47f);
        rect(target.pos.x-w,y,2*w*target.hp/target.maxHp,3,Teal,.97f);
    }
}

void Presentation::Impl::relayCourseGuide(const Game& g) {
    using Course=RelayCourse;
    // Keep the inlay during a retry, even if the pilot is close enough
    // to prevent the replacement craft entering at the top of the field.
    const auto& course=g.training.course;
    for(int i=0;i<int(course.banks.size());++i) {
        if(!course.needs(i)) continue;
        const auto target=std::find_if(g.enemies.begin(),g.enemies.end(),[i](const auto& e){
            return Course::index(e.relayId)==i;
        });
        const bool answering=target!=g.enemies.end() && target->relayWindow.lit();
        const float centre=Course::lane(i,g.fieldWidth);
        constexpr float bottom=FieldHeight-8.f;
        constexpr float top=Course::SettleY+14.f;
        const bool inside=std::abs(g.player.pos.x-centre)<=Course::HalfWidth && g.player.pos.y>=top;
        // The inlay is wholly inside the safe graze interval. The course
        // changes sides after the solo. Keep both approaches visible.
        const int ink=inside && answering?Gold:Teal;
        rect(centre-Course::HalfWidth,top,2*Course::HalfWidth,bottom-top,ink,inside?.23f:.10f);
        for(int side:{-1,1}) {
            const float edge=centre+side*Course::HalfWidth;
            for(int j=0;j<8;++j)
                rect(edge-.75f,top+j*22.f,1.5f,13.f,ink,inside?.94f:.69f);
            for(float y:{top,bottom}) line(edge,y,edge+side*6,y,1.6f,ink,.95f);
            const float x=centre+side*22.f;
            for(int k:{-1,1})
                line(x,Course::GateY,x+side*6,Course::GateY+k*6,2.f,ink,inside?.37f:.93f);
        }
        if(target==g.enemies.end()) continue;
        const auto& e=*target;
        const auto path=Course::path(i,g.fieldWidth);
        const int trim=art::relayTrim(e.relayId);
        const float x=e.pos.x,y=e.pos.y;
        const float bar=y-49.f;
        const int cells=e.maxHp/RelayWindow::PulseDamage;
        for(int j=0;j<cells;++j) {
            const float left=x+13.f*(j-cells*.5f);
            const float value=std::clamp(float(e.hp)/RelayWindow::PulseDamage-j,0.f,1.f);
            rect(left-1,bar-1,13,6,Ink,.92f);
            rect(left,bar,11,4,Muted,.65f);
            rect(left,bar,value*11.f,4,answering?Gold:trim,.98f);
        }
        if(e.age<Course::Inbound) continue;
        const float lead=Course::due(i,e.volley)-e.age;
        const float charge=1.f-ease(lead/(e.volley%Course::Run?Course::Beat:1.28f));
        const float visible=ease((e.age-Course::Inbound)/.26f);
        const float flash=e.volley ? 1.f-ease((e.age-Course::due(i,e.volley-1))/.16f) : 0.f;
        // Each stripe is a fixed time interval along the physical path.
        // Its moving notch sweeps once before the first round of a run.
        for(int j=0;j<28;++j) {
            const auto a=path.pointAt(Course::Travel*j/28.f);
            const auto b=path.pointAt(Course::Travel*(j+.68f)/28.f);
            line(a.x,a.y,b.x,b.y,1.6f,trim,visible*(answering?.28f:.50f));
        }
        if(e.volley%Course::Run==0 && lead<1.28f) {
            const float time=(1.f-lead/1.28f)*Course::Travel;
            const auto p=path.pointAt(time);
            const auto v=path.velocityAt(time);
            shape(art::Chev,p.x,p.y,12,8,trim,.92f,std::atan2(v.y,v.x)-Pi*.5f);
        }
        for(int side:{-1,1}) {
            const float start=side>0?0.f:Pi;
            arc(x,y,34,34,start-side*.39f,-side*.96f*charge,2.1f,trim,.96f);
        }
        shape(art::Halo,x,y,60,60,trim,.52f*flash*g.settings.glow());
    }
}

void Presentation::Impl::trainingReport(const Game& g) {
    const int w=context->window->GetWidth(),h=context->window->GetHeight();
    const auto view=practiceViewport(w,h);
    zoom=view.scale; originX=view.x; originY=view.y;
    const float left=-originX/zoom,top=-originY/zoom;
    if(g.pilot==Pilot::Nagi) {
        cover(Key,left,top,w/zoom,h/zoom,.70f,.40f,1.05f,view.compact?.39f:.85f);
    } else {
        const Art portrait=g.pilot==Pilot::Kohaku?KohakuPortrait:ShionPortrait;
        const float x=view.compact?left:468.f;
        rect(left,top,w/zoom,h/zoom,Ink);
        cover(portrait,x,top,left+w/zoom-x,h/zoom,.53f,.16f,1.f,view.compact?.5f:.94f);
        if(!view.compact) shape(art::FadeX,x+116,360,233,h/zoom,Ink,1);
    }
    shape(art::FadeX,300,360,758,h/zoom,Ink,.96f);
    rain(left,top,w/zoom,h/zoom,view.compact?24:54,clock,.12f);
    serviceWings(TitleAction::Training,118,85,92);
    code("FLIGHT SCHOOL   /   "+std::string(pilotInfo(g.pilot,language).callsign),187,91,16,Champagne);
    const bool relay=g.training.course.started;
    const auto& labels=relay?relayLessons:lessonNames;
    fitted(relay?tr("反撃訓練 修了","Relay drill complete"):tr("訓練完了","Training complete"),69,185,534,61,Ivory,Type::Display);
    const auto page=flightLedger({6,213,627,282});
    for(int i=0;i<int(labels.size());++i) {
        const float y=page.y+22+i*38.f;
        const float x=page.x;
        code(digits(i+1,2),x,y,17,Sepia);
        const auto name=i==4 && g.training.saved?tr("ボム　／　喰らいボム成功","Bomb  /  Last-second save"):labels[i].in(language);
        fitted(name,x+58,y,page.width-122,21,Letterpress);
        if(i<4) rect(x,y+11,page.width,1,Sepia,.27f);
        const float stamp=x+page.width-18,t=ease((reportAge-i*.06f)/.23f);
        const float d=26+5*(1.f-t);
        shape(art::Ring,stamp,y-7,d,d,LacquerInk,.83f);
        line(stamp-7,y-8,stamp-2,y-2,2.7f,LacquerInk);
        line(stamp-2,y-2,stamp+8,y-14,2.7f,LacquerInk);
    }
    if(relay) {
        code("RETURN   "+digits(g.training.course.pulses,2),74,540,19,Gold);
        code("CUT   "+digits(g.training.course.rounds,2),608,540,19,Teal,1);
    } else fitted(tr("準備は整った。七両目を迎えに行こう。","Ready. Let's bring Car Seven home."),74,540,533,20,Paper);
    consoleSwitch(RetryButton,MenuCommand::Launch,tr("本編へ","Campaign"),ConfirmKey,true);
    consoleSwitch(HitPracticeButton,MenuCommand::RelayCourse,relay?tr("もう一度","Retry drill"):tr("反撃訓練","Relay drill"),{"T","Y"});
    consoleSwitch(ResultReturnButton,MenuCommand::ReturnToTitle,tr("タイトルへ","Title"),ReportBackKey,false,17);
}
