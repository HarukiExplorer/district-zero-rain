namespace {
constexpr std::array<std::string_view,5> lessonNames{"低速と受信","ショット","火力の強化","予兆の読み方","ボム"};
struct LessonCaption { std::string_view prompt; std::string keys; std::string_view detail; };

LessonCaption trainingCaption(const Game& game) {
    const auto& drill=game.training;
    const auto& map=game.settings.controls;
    using C=FlightControls;
    switch(drill.lesson) {
    case Lesson::Receiver:
        if(game.signal.confirmed>0) return {"受信完了","LINKED","その調子。次は標的の下に回り込もう。"};
        if(game.signal.syncing) return {"そのまま低速を維持",map.hint(C::Focus),"内側の水色の輪が一周すると受信完了。"};
        return {"白い輪で低速を維持",map.hint(C::Focus),"矢印キーか左スティックで白い輪へ。低速にすると自機の当たり判定が見える。"};
    case Lesson::Target:
        if(game.settings.get(Setting::AutoShot))
            return {"標的の下から狙う","AUTO","自動で連射中。ショットボタンを押す間だけ射撃が止まる。"};
        return {"標的の下から連射",map.hint(C::Shot,true),"ショットボタンを押し続けよう。低速に切り替えると正面を狙いやすい。"};
    case Lesson::Pickup:
        return {"緑のＰを回収",map.hint(C::Focus),"近づいて火力を上げよう。低速中は少し遠くのアイテムも引き寄せられる。"};
    case Lesson::Gate:
        if(drill.retry>0) return {"同じ隙間でもう一度","RETRY","画面上の水色の印に注目。弾の列が来る前に、その真下へ移動しよう。"};
        if(drill.crossed) return {"後ろの列も通す","HOLD","二列目が通りすぎるまで、左右に動きすぎないように。"};
        return {drill.passed?"反対の隙間を通る":"水色の印の真下へ",drill.passed?"02 / 02":"01 / 02",
            "上端に光る二本の印が弾の切れ目。印の間に入ったら、二列目も見送ろう。"};
    case Lesson::Bomb:
        if(game.player.deathbombTime>0.f)
            return {"今、ボムで切り返す",map.hint(C::Bomb),"弾に触れた直後でも、金色の弧が消える前ならボムで助かる。"};
        if(drill.saved) return {"喰らいボム成功","SAVED","接触した瞬間にボムで切り返した。本編では猶予が短くなる。"};
        if(drill.usedBomb) return {"進路を確保","CLEAR","ボムで近くの弾を消すと、しばらく無敵になる。"};
        if(drill.retry>0) return {"ボムでもう一度","RETRY","進路が塞がれたら、弾の列が近づいたところでボムを使おう。"};
        if(drill.bombLive()) {
            if(!game.bullets.empty() && game.bullets.front().pos.y<game.player.pos.y-238.f)
                return {"弾を引きつける","WAIT","自機に近づくまで待とう。ボムはパイロットごとに攻撃範囲が違う。"};
            return {"今、ボムで弾を消す",map.hint(C::Bomb),"ボムはパイロットごとに違う。いずれも自機の近くの弾を消せる。"};
        }
        return {"次はボムで突破",map.hint(C::Bomb),"今度は隙間がない。弾の列が迫ってきたら、ボムを一度押そう。"};
    default: return {};
    }
}
}

void Presentation::Impl::trainingHud(const Game& g,const FlightLayout& view) {
    const auto& drill=g.training;
    const auto caption=trainingCaption(g);
    const int step=int(drill.lesson)-int(Lesson::Receiver);
    const auto& pilot=pilotInfo(g.pilot);
    const int accent=drill.retry>0.f ? Red : drill.lesson==Lesson::Bomb ? Gold : Teal;
    if(!view.sidePanels) {
        const auto& head=view.topHud;
        zoom=std::min(head.width/480.f,head.height/54.f);
        if(zoom<=0) return;
        originX=head.x+(head.width-480*zoom)*.5f;
        originY=head.y+(head.height-54*zoom)*.5f;
        code("TRAINING    "+digits(step+1,2)+" / 05",9,18,12,accent);
        text(caption.prompt,9,42,19,Paper);
        if(step==0) text("矢印 / スティックで移動",471,18,13,Ice,Type::Japanese,1);
        code(caption.keys,471,42,17,accent,1);
        return;
    }
    zoom=std::min(view.left.width/314.f,view.left.height/720.f);
    if(zoom<=0) return;
    originX=view.left.x+(view.left.width-264.f*zoom)*.5f;
    originY=(view.left.height-720.f*zoom)*.5f;
    insignia(0,46,25,Red);
    code("D I S T R I C T   Z E R O",36,66,13,Ice);
    text("飛行訓練",0,138,42,Paper,Type::Display);
    code("F L I G H T   S C H O O L",2,168,12,Teal);
    rect(2,190,261,1,Ice,.35f);
    for(int i=0;i<int(lessonNames.size());++i) {
        const float y=230.f+51.f*i;
        const bool current=step==i;
        if(i<4) rect(9,y+9,1,34,Ice,.23f);
        const int ink=current?accent:i<step?Teal:Muted;
        shape(current?art::Gem:art::Disc,9,y,current?14.f:6.f,current?16.f:6.f,ink);
        code(digits(i+1,2),30,y+5,14,ink);
        text(lessonNames[i],67,y+7,20,current?Paper:Ice);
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
    code("ESC  /  START",1,669,14,Ice);
    text("一時停止",263,670,16,Ice,Type::Japanese,1);

    originX=view.right.x+(view.right.width-264.f*zoom)*.5f;
    code("T A S K    /    "+digits(step+1,2),0,67,14,accent);
    text(caption.prompt,0,125,22,Paper);
    rect(0,148,264,43,Navy,.94f);
    rect(0,148,3,43,accent);
    code(caption.keys,132,176,19,accent,.5f);
    wrapped(caption.detail,0,234,260,18,29,1,Ice);
    if(drill.lesson==Lesson::Gate || drill.lesson==Lesson::Bomb) {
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
    constexpr std::array<std::string_view,4> controls{"移動","低速","ショット","ボム"};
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
        const int tint=(i==1 && g.player.focused) || (i==2 && g.player.firing) || (i==3 && drill.bombLive() && caption.keys!="WAIT") ? accent : Ice;
        text(controls[i],0,y,17,tint);
        code(keys[i],264,y,std::min(16.f,278.f/float(keys[i].size())),tint,1);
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
    code("FLIGHT SCHOOL  /  "+std::string(pilotInfo(g.pilot).callsign),124,91,15,Ice);
    text("訓練完了",71,204,64,Paper,Type::Display);
    rect(74,236,457,1,Teal,.53f);
    for(int i=0;i<int(lessonNames.size());++i) {
        const float y=280+i*45.f;
        code(digits(i+1,2),75,y,16,Teal);
        text(i==4 && g.training.saved?"ボム　／　喰らいボム成功":lessonNames[i],135,y,21,Paper);
        line(508,y-8,514,y-2,2.4f,Teal);
        line(514,y-2,528,y-16,2.4f,Teal);
    }
    text("準備は整った。七両目を迎えに行こう。",74,533,20,Ice);
    const auto& go=RetryButton;
    rect(go.x,go.y,go.width,go.height,hover==MenuCommand::Launch?0x214551:Navy,.96f);
    stroke(go.x,go.y,go.width,go.height,Teal,.87f);
    key(go.x+15,go.y+15,79,"ENTER / A");
    text("本編へ",go.x+118,go.y+35,21,Paper);
    const auto& back=ResultReturnButton;
    text("Esc  タイトルへ",back.x+7,back.y+27,17,hover==MenuCommand::ReturnToTitle?Teal:Ice);
}
