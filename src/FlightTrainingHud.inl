namespace {
constexpr std::array<Phrase,5> lessonNames{{
    {"低速と受信","Focus & signal"},
    {"ショット","Fire"},
    {"火力の強化","Power up"},
    {"予兆の読み方","Read the cues"},
    {"ボム","Bomb"}
}};
struct LessonCaption { std::string_view prompt; std::string keys; std::string_view detail; };

LessonCaption trainingCaption(const Game& game) {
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
            return {tr("今ならボムで復帰","Bomb to recover"),map.hint(C::Bomb),
                    tr("接触直後の金の目盛りが消えるまでに、ボムを押してみよう。","Press Bomb before the gold arc disappears to survive a hit.")};
        if(range.salute>0.f)
            return {tr("試験飛行クリア","Test complete"),"ESC  /  BACK",
                    tr("このまま自由に飛べる。ほかの機体を試すときはパイロット選択に戻ろう。","Keep flying as long as you like. Return to pilot select to try another ship.")};
        if(game.player.wingsReady)
            return {tr("低速を離して撃つ","Release focus & fire"),automatic?"AUTO":map.hint(C::Shot,true),
                    tr("翼の光が消える前に、低速を解除して通常射撃。翼から追加の一斉射撃が出る。","Before the wing lights fade, release Focus and fire a normal shot for a bonus volley.")};
        if(!range.destroyed && !game.player.firing)
            return {tr("正面の標的を撃つ","Fire at the target"),automatic?"AUTO":map.hint(C::Shot,true),
                    tr("通常と低速で攻撃が変わる。標的は何度でも戻ってくる。","Compare normal and focused shots. Targets keep coming back.")};
        if(!range.volleys)
            return {tr("水色の帯で低速を維持","Focus in the blue lane"),map.hint(C::Focus),
                    tr("帯の中央で左右の弾を続けてかすめよう。3発で翼が光る。","Skim both streams in the middle of the lane. Three grazes light your wings.")};
        if(!range.bombs)
            return {tr("専用ボムを試す","Test your bomb"),map.hint(C::Bomb),
                    tr("左右の標的が戻ったら、ボムの広がりを見てみよう。3秒ごとに補充される。","Watch the blast as both targets return. Bombs refill every three seconds.")};
        return {tr("自由飛行","Free flight"),map.hint(C::Focus),
                tr("低速を押しながら弾をかすめ、離して撃つ。水色の帯が次の練習位置だ。","Graze in focus, then release it and fire. Follow the blue lane for another pass.")};
    }
    case Lesson::Receiver:
        if(game.signal.confirmed>0) return {tr("受信完了","Signal received"),"LINKED",tr("その調子。次は標的の下に回り込もう。","Good. Now get below the target.")};
        if(game.signal.syncing) return {tr("そのまま低速を維持","Stay in focus"),map.hint(C::Focus),
                tr("内側の水色の輪が一周すると受信完了。","Keep the ship inside until the blue ring fills.")};
        return {tr("白い輪で低速を維持","Focus in the ring"),map.hint(C::Focus),
                tr("矢印キーか左スティックで白い輪へ。低速にすると自機の当たり判定が見える。","Move into the white ring and hold Focus to see your hitbox.")};
    case Lesson::Target:
        if(game.settings.get(Setting::AutoShot))
            return {tr("標的の下から狙う","Aim from below"),"AUTO",tr("自動で連射中。ショットボタンを押す間だけ射撃が止まる。","Auto-fire is on. Hold Fire to pause it.")};
        return {tr("標的の下から連射","Fire from below"),map.hint(C::Shot,true),
                tr("ショットボタンを押し続けよう。低速に切り替えると正面を狙いやすい。","Hold Fire for a steady stream. Use Focus to tighten your aim.")};
    case Lesson::Pickup:
        return {tr("緑のＰを回収","Collect the green P"),map.hint(C::Focus),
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
            return {tr("今、ボムで切り返す","Bomb to recover"),map.hint(C::Bomb),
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
            return {tr("今、ボムで弾を消す","Bomb now"),map.hint(C::Bomb),
                    tr("ボムはパイロットごとに違う。いずれも自機の近くの弾を消せる。","Bombs vary by pilot. All of them clear shots around your ship.")};
        }
        return {tr("次はボムで突破","Get ready to bomb"),map.hint(C::Bomb),
                tr("今度は隙間がない。弾の列が迫ってきたら、ボムを一度押そう。","There's no gap this time. Press Bomb once as the rows close in.")};
    default: return {};
    }
}
}

void Presentation::Impl::trainingHud(const Game& g,const FlightLayout& view) {
    const auto& drill=g.training;
    const auto caption=trainingCaption(g);
    const bool testing=drill.testing();
    const int step=int(drill.lesson)-int(Lesson::Receiver);
    const auto& pilot=pilotInfo(g.pilot,language);
    const int accent=testing?(g.player.wingsReady?Gold:int(pilot.accent)):
                     drill.retry>0.f ? Red : drill.lesson==Lesson::Bomb ? Gold : Teal;
    if(!view.sidePanels) {
        const auto& head=view.topHud;
        zoom=std::min(head.width/480.f,head.height/54.f);
        if(zoom<=0) return;
        originX=head.x+(head.width-480*zoom)*.5f;
        originY=head.y+(head.height-54*zoom)*.5f;
        if(testing) {
            const auto& test=g.testFlight;
            const int done=int(test.destroyed>0)+int(test.volleys>0)+int(test.bombs>0);
            code("TEST FLIGHT   "+digits(done)+" / 3",9,18,13,accent);
            code("ESC / BACK",471,18,13,Ice,1);
        } else code("TRAINING    "+digits(step+1,2)+" / 05",9,18,12,accent);
        fitted(caption.prompt,9,42,263,19,Paper);
        if(step==0) text(tr("矢印 / スティックで移動","Move with arrows / stick"),471,18,13,Ice,Type::Japanese,1);
        else if(drill.lesson==Lesson::Pickup)
            text(tr("左右の水色の印まで上がると一斉回収","Fly to the blue marks to collect all"),471,18,13,Ice,Type::Japanese,1);
        code(caption.keys,471,42,std::min(17.f,318.f/float(std::max<std::size_t>(1,caption.keys.size()))),accent,1);
        return;
    }
    zoom=std::min(view.left.width/314.f,view.left.height/720.f);
    if(zoom<=0) return;
    originX=view.left.x+(view.left.width-264.f*zoom)*.5f;
    originY=(view.left.height-720.f*zoom)*.5f;
    insignia(0,46,25,Red);
    code("D I S T R I C T   Z E R O",36,66,13,Ice);
    fitted(testing?tr("試験飛行","Test flight"):tr("飛行訓練","Flight school"),0,138,264,42,Paper,Type::Display);
    code(testing?tr("T E S T   F L I G H T","F R E E   R A N G E"):tr("F L I G H T   S C H O O L","B A S I C   F L I G H T"),2,168,12,accent);
    rect(2,190,261,1,Ice,.35f);
    if(testing) {
        const auto& test=g.testFlight;
        const std::array results{test.destroyed,test.volleys,test.bombs};
        const std::array labels{tr("標的撃破","Targets"),tr("追加射撃","Wing volleys"),tr("ボム","Bomb")};
        for(int i=0;i<3;++i) {
            const float y=234.f+58.f*i;
            const int tint=results[i]?Teal:Muted;
            stroke(3,y-14,18,18,tint);
            if(results[i]) {
                line(6,y-7,11,y-1,2.f,tint);
                line(11,y-1,20,y-13,2.f,tint);
            }
            text(labels[i],36,y+2,19,results[i]?Paper:Ice);
            code(digits(results[i],2),262,y+2,23,tint,1);
        }
        rect(2,389,261,1,Ice,.35f);
        text(pilot.weapon,2,431,18,Paper);
        text(pilot.bombName,2,465,18,accent);
    } else for(int i=0;i<int(lessonNames.size());++i) {
        const float y=230.f+51.f*i;
        const bool current=step==i;
        if(i<4) rect(9,y+9,1,34,Ice,.23f);
        const int ink=current?accent:i<step?Teal:Muted;
        shape(current?art::Gem:art::Disc,9,y,current?14.f:6.f,current?16.f:6.f,ink);
        code(digits(i+1,2),30,y+5,14,ink);
        text(lessonNames[i].in(language),67,y+7,20,current?Paper:Ice);
        if(i<step) {
            line(238,y,243,y+5,2,Teal);
            line(243,y+5,254,y-6,2,Teal);
        }
    }
    pilotPortrait(g.pilot,1,507,262,112);
    shape(art::FadeX,78,563,155,112,Ink,.93f);
    stroke(1,507,262,112,pilot.accent,.72f);
    code(pilot.callsign,14,538,14,pilot.accent);
    text(pilot.name,14,590,26,Paper,Type::Display);
    code(testing?"ESC  /  BACK":"ESC  /  START",1,669,14,Ice);
    text(testing?tr("機体選択へ","Pilot select"):tr("一時停止","Pause"),263,670,16,Ice,Type::Japanese,1);

    originX=view.right.x+(view.right.width-264.f*zoom)*.5f;
    code(testing?std::string(pilot.callsign)+"  /  TEST":"T A S K    /    "+digits(step+1,2),0,67,14,accent);
    fitted(caption.prompt,0,125,260,22,Paper);
    rect(0,148,264,43,Navy,.94f);
    rect(0,148,3,43,accent);
    code(caption.keys,132,176,19,accent,.5f);
    wrapped(caption.detail,0,234,260,18,29,1,Ice);
    if(testing) {
        const auto& p=g.player;
        code("GRAZE",0,354,14,Ice);
        code(p.wingsReady?"READY":digits(p.grazeChain,2),263,354,19,p.wingsReady?Gold:accent,1);
        rect(0,368,263,3,Muted,.34f);
        rect(0,368,263*std::max(0.f,p.chainTime/GrazeWindow),3,p.wingsReady?Gold:accent);
        code("BOMB",0,413,14,Ice);
        code(p.bombs?"READY":"RELOAD",263,413,15,p.bombs?Teal:Muted,1);
        rect(0,427,263,3,Muted,.34f);
        rect(0,427,263*(1.f-g.testFlight.reload/TestFlight::Reload),3,Teal);
    } else if(drill.lesson==Lesson::Gate || drill.lesson==Lesson::Bomb) {
        // Separate progress from arrival. The lamp runs out as the marked
        // launch points at the top of the actual field discharge.
        code(g.player.deathbombTime>0.f?"BOMB":drill.warning()?"CHARGE":drill.retry>0?"RESET":"LIVE",0,390,13,accent);
        rect(0,407,263,3,Muted,.34f);
        if(drill.warning()) rect(0,407,263*drill.progress(),3,accent);
        else if(g.player.deathbombTime>0.f) rect(0,407,263*g.rescueRemaining(),3,Gold);
    } else if(drill.lesson==Lesson::Receiver) {
        code("SIGNAL",0,390,13,accent);
        rect(0,407,263,3,Muted,.34f);
        rect(0,407,263*g.signal.progress,3,Teal);
    }
    rect(0,471,264,1,Ice,.3f);
    const std::array<std::string_view,4> controls{tr("移動","Move"),tr("低速","Focus"),tr("ショット","Fire"),tr("ボム","Bomb")};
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
    if(shortNames) movement+="  /  STICK";
    const std::array<std::string,4> keys{movement,
        bindings.hint(C::Focus),bindings.hint(C::Shot),bindings.hint(C::Bomb)};
    for(int i=0;i<4;++i) {
        const float y=512+42.f*i;
        const int tint=(i==1 && g.player.focused) || (i==2 && g.player.firing) || (i==3 && (testing?g.player.bombs>0:drill.bombLive() && caption.keys!="WAIT")) ? accent : Ice;
        text(controls[i],0,y,17,tint);
        code(keys[i],264,y,std::min(16.f,278.f/float(keys[i].size())),tint,1);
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
    insignia(72,68,30,Teal);
    code("FLIGHT SCHOOL  /  "+std::string(pilotInfo(g.pilot,language).callsign),124,91,15,Ice);
    fitted(tr("訓練完了","Training complete"),71,204,544,64,Paper,Type::Display);
    rect(74,236,457,1,Teal,.53f);
    for(int i=0;i<int(lessonNames.size());++i) {
        const float y=280+i*45.f;
        code(digits(i+1,2),75,y,16,Teal);
        text(i==4 && g.training.saved?tr("ボム　／　喰らいボム成功","Bomb  /  Last-second save"):lessonNames[i].in(language),135,y,21,Paper);
        line(508,y-8,514,y-2,2.4f,Teal);
        line(514,y-2,528,y-16,2.4f,Teal);
    }
    text(tr("準備は整った。七両目を迎えに行こう。","Ready. Let's bring Car Seven home."),74,533,20,Ice);
    const auto& go=RetryButton;
    rect(go.x,go.y,go.width,go.height,hover==MenuCommand::Launch?0x214551:Navy,.96f);
    stroke(go.x,go.y,go.width,go.height,Teal,.87f);
    key(go.x+15,go.y+15,79,"ENTER / A");
    text(tr("本編へ","Campaign"),go.x+118,go.y+35,21,Paper);
    const auto& back=ResultReturnButton;
    text(tr("Esc  タイトルへ","Esc  Title"),back.x+7,back.y+27,17,hover==MenuCommand::ReturnToTitle?Teal:Ice);
}
