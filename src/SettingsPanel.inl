// Two lenses share a background plate and the same live samples. Only the
// setting under inspection changes between exposures. Nothing steps the
// player's run, changes their controls or starts a sound while browsing.
void Presentation::Impl::inspectionGlass(const Game& g,Setting row,MenuButton box,float dt,bool muted) {
    using enum Setting;
    const bool audio=volumeRow(row);
    const auto& settings=g.settings;
    const bool newDials=audio && !volumeRow(inspection);
    if(inspection==Count) glassShownAt=clock;
    if(inspection!=row || inspectionStep!=settings.get(row)) {
        inspection=row;
        inspectionStep=settings.get(row);
        inspectionAge=0.f;
    }
    inspectionAge+=dt;
    const bool trigger=row==AutoShot;
    if(trigger) pilotPreview.update(g.pilot,dt*.37f);
    const auto& pilot=pilotInfo(g.pilot,language);
    const auto start=quads.size();
    consolePlate(Finish::Case,box,1,0xffffff,17.f);
    for(int i=0;i<2;++i) {
        const bool right=i!=0;
        const auto [x,y,width,height]=inspectionLens(box,right);
        const float cx=x+width*.5f,cy=y+height*.5f;
        const bool focused=row==Core && right;
        const bool firing=trigger && settings.firing(right);
        const bool lit=audio?(right?row==Effects:row==Music):trigger?firing:
                       row==Core?focused || settings.alwaysShowCore():right;
        const auto caption=audio?(right?tr("効果音","Effects"):"BGM"):
                           trigger?(right?tr("ショットを押す","Fire held"):tr("ショットを離す","Fire released")):
                           row==Core?(right?tr("低速移動","Focus"):tr("通常移動","Cruise")):
                           row==Reentry?(right?tr("再開カウント","Countdown"):tr("一時停止","Paused")):
                           right?tr("現在の設定","Your setting"):tr("標準","Default");
        consolePlate(Finish::Glass,{x,y,width,height},1,0xffffff,5.5f);
        if(!audio && row!=Shake && row!=Rumble) {
            cover(CrossingFloor,x+5,y+5,width-10,height-10,.48f,.56f,1.35f);
            const float shade=row==Shade && !right?0.f:settings.shade();
            if(shade>0.f) rect(x+5,y+5,width-10,height-10,Ink,shade);
        }
        const float sy=cy+(trigger?35.f:row==Glow?20.f:0.f);
        const float sx=cx+(row==Reentry?49.f:0.f);
        const auto show=[&]() {
            if(audio) {
                // The dial reads the effective slider position. Muting closes
                // both valves without losing the saved fader positions.
                const int value=muted?0:right?settings.effects():settings.music();
                for(float side:{-1.f,1.f})
                    fitting(Fitting::Speaker,cx+72.f*side,cy,67,.66f);
                auto& amount=pressureReadings[i];
                amount=newDials || muted?value*.1f:std::lerp(amount,value*.1f,1.f-std::exp(-dt*30.f));
                pressureDial(cx,cy,VolumeDial::Diameter,amount,right?0x14504d:0x951c0e,value>0);
                if(!muted) for(int n=0;n<=10;++n) {
                    const float a=VolumeDial::angle(n*.1f),dx=std::cos(a),dy=std::sin(a);
                    const float inner=n%5==0?43.f:46.f;
                    line(cx+inner*dx,cy+inner*dy,cx+49.f*dx,cy+49.f*dy,
                         n==value?2.8f:1.6f,n==value?LacquerInk:Letterpress,.92f);
                }
                code(muted?"OFF":digits(value,2),cx,cy+35,17,value?Letterpress:LacquerInk,.5f);
                return;
            }
            if(row==Shade || row==Glow) {
                // Fixed arcs of sample shells on the glass, with no emitters
                // or projectile simulation. The same shells stay on top.
                if(row==Glow) {
                    const float gain=right?settings.glow():1.f;
                    shape(art::Halo,cx,cy-14.f,213,111,Gold,.96f*gain);
                    shape(art::Halo,cx,cy-14.f,148,107,Vermilion,.79f*gain);
                    shape(art::Ring,cx,cy-14.f,81,81,Champagne,.85f*gain);
                    shape(art::Disc,cx,cy-14.f,22,22,Ivory,.90f*gain);
                }
                for(int side:{-1,1}) for(int k=-3;k<=3;++k) {
                    const float a=k*.24f;
                    const auto type=side==1?BulletKind::Orb:BulletKind::Diamond;
                    const auto tile=art::projectileTile(type,BossSignature::None,0,false,1);
                    shape(tile,cx+side*(92.f*std::cos(a)-28.f),cy+79.f*std::sin(a),13.4f,14.1f,0xffffff);
                }
            }
            if(trigger) {
                const auto& demo=pilotPreview.flight(false);
                if(firing) for(auto shot:demo.shots) {
                    if(shot.fromWing) continue;
                    shot.pos={sx+shot.pos.x-demo.player.pos.x,sy+shot.pos.y-demo.player.pos.y};
                    if(shot.pos.y>y+21.f && shot.pos.y<sy && std::abs(shot.pos.x-sx)<80.f)
                        playerShot(shot,pilot.accent);
                }
            }
            if(row==Shake || row==Rumble) {
                // Trace the sampled recoil instead of setting the menu in motion.
                const float gain=right?(row==Shake?settings.shake():settings.rumble()):1.f;
                for(int k=-3;k<=3;++k) rect(x+12,cy+k*17.f,width-24,1,Ice,k?.15f:.43f);
                for(int k=-5;k<=5;++k) rect(cx+19*k,y+16,1,height-32,Ice,.19f);
                float last=cy;
                for(int k=1;k<=96;++k) {
                    const float t=k/96.f;
                    const float sample=row==Shake?(1.f-t)*std::sin(21.3f*t)*std::cos(6.9f*t):
                                                   .68f*std::sin(Pi*t)*std::sin(14.f*Pi*t);
                    const float v=cy-56.f*gain*sample;
                    line(cx+(k-49)*2.f,last,cx+(k-48)*2.f,v,2.f,right?Teal:Champagne);
                    last=v;
                }
                return;
            }
            const float scale=row==Core?2.25f:trigger?1.f:1.35f;
            const float saveZoom=zoom,saveX=originX,saveY=originY;
            originX+=sx*zoom; originY+=sy*zoom; zoom*=scale;
            fighter(g.pilot,0,0);
            if(focused) grazeLens({});
            const float count=settings.reentryDuration();
            const float remaining=right && count>0.f?count-std::fmod(inspectionAge,count+.85f):0.f;
            const bool resuming=row==Reentry && remaining>0.f;
            if(focused || settings.alwaysShowCore() || resuming) collisionCore({});
            zoom=saveZoom; originX=saveX; originY=saveY;
            if(row==Reentry) {
                const Vec2 dial{cx-53.f,cy};
                if(resuming) {
                    const int beat=std::clamp(int(std::ceil(remaining*3.f/count)),1,3);
                    returnClock({sx,sy},dial,remaining/count,beat,Teal);
                } else {
                    fitting(Fitting::Dial,dial.x,dial.y,71.f);
                    shape(art::Disc,dial.x,dial.y,60,60,Ink,.94f);
                    if(right) text(tr("再開","GO"),dial.x,dial.y+7,18,Teal,Type::Display,.5f);
                    else for(float sign:{-1.f,1.f}) rect(dial.x+sign*6.f-3.f,dial.y-12.f,6,24,Champagne);
                }
            }
        };
        show();
        consolePlate(lit?Finish::Blue:Finish::Glass,{x,y+height+6,width,36},1,0xffffff,5);
        pilotLamp(lit?Fitting::Turquoise:Fitting::Off,x+21,y+height+24,15,.54f*settings.glow());
        fitted(caption,cx+7,y+height+30,width-62,18,lit?Ivory:Ice,Type::Japanese,.5f);
    }
    if(clock-glassShownAt<.14f) fadeSpritesFrom(start,ease((clock-glassShownAt)/.14f));
}

// The title's second cockpit view looks down towards the real controls.
// Let the lamp respond to the selected dial, even while it is being dragged.
void Presentation::Impl::receiverWindow(const Game& g,bool muted,float left,float top,float w,float h) {
    const auto scene=artwork(ReceiverCheck);
    const float fx=std::lerp(.72f,.80f,ease((.98f-w/h)/.24f)),fy=.35f;
    if(!scene.texture.IsValid() || !canopyPipeline || !rainConstants.IsValid() || !rainQuad) {
        cover(scene.texture.IsValid()?ReceiverCheck:Key,left,top,w,h,fx,fy);
        return;
    }
    const float sw=float(scene.area.right),sh=float(scene.area.bottom);
    const float fit=std::max(w/sw,h/sh);
    const float rx=w/(sw*fit),ry=h/(sh*fit);
    const auto row=g.options.row;
    const bool tuning=volumeRow(row) && !g.options.bindings.visible();
    const int value=tuning?g.settings.get(row):std::max(g.settings.music(),g.settings.effects());
    const float level=muted?0.f:float(value)*.1f;
    const float age=inspection==row && inspectionStep==value?inspectionAge:0.f;
    const float contact=tuning && level>0.f?1.f-ease(age/.38f):0.f;
    const std::array<float,RainConstants> values{
        -1.f,1.f,2.f,-2.f,fx*(1.f-rx),fy*(1.f-ry),rx,ry,
        clock,g.settings.glow(),3.f,level,contact
    };
    drawIllustration(scene,canopyPipeline.get(),rainConstants,values);
}

void Presentation::Impl::settingsPanel(const Game& g,bool muted,float dt) {
    const int ww=context->window->GetWidth(),wh=context->window->GetHeight();
    const auto view=settingsViewport(ww,wh);
    zoom=view.scale; originX=view.x; originY=view.y;
    const float left=-originX/zoom,top=-originY/zoom,w=ww/zoom,h=wh/zoom;
    const auto first=settingRow(Setting::Music,view.compact);
    if(g.screen==Screen::Title || view.compact || g.bossIntro.active()) {
        if(g.screen==Screen::Title) receiverWindow(g,muted,left,top,w,h);
        else {
            cover(Key,left,top,w,h,.72f,.42f,1.06f,.81f);
            rain(left,top,w,h,view.compact?36:60,clock,.14f);
        }
        shape(art::FadeX,first.x+first.width*.44f,360,first.width*1.74f,h,Ink,.98f);
        if(view.compact) {
            const float reveal=g.screen==Screen::Title?ease((w/h-.76f)/.28f):0.f;
            rect(left,top,w,h,Ink,.47f-.39f*reveal);
        }
    } else {
        rect(left,top,SettingsEdge-left,h,Ink);
        rect(SettingsEdge,top,1.f,h,Brass,.57f);
    }
    fitting(Fitting::Wing,first.x+44,45,90);
    text("F L I G H T    S E T U P",first.x+106,51,15,Champagne,Type::Display);
    if(g.options.bindings.visible()) {
        bindingPanel(g,view.compact);
        return;
    }
    consoleSwitch(setupLanguageButton(view.compact),MenuCommand::ChangeLanguage,tr("ENGLISH","日本語"),{"L","R3"},false,17);
    fitted(tr("設定","Setup"),first.x,100,114,39,Ivory,Type::Display);
    const auto controls=bindingsButton(view.compact);
    consoleSwitch(controls,MenuCommand::OpenBindings,tr("操作設定","Controls"),{"T","Y"},false,18);
    muteSwitch(settingsMuteButton(view.compact),muted,g.settings.glow());

    struct Caption { std::string_view label,hint; };
    const std::array<Caption,SettingCount> captions{{
        {"BGM",device==PromptDevice::Gamepad ?
            tr("左右で音楽の音量を調整します。","Move left or right to adjust music volume.") :
            tr("音楽の音量を調整します。レバーをドラッグしても変更できます。","Adjust the music volume with the arrows or drag the lever.")},
        {tr("効果音","Sound effects"),tr("通信音、射撃音、操作音の音量を調整します。","Adjust radio, combat and menu sounds.")},
        {tr("オートショット","Auto fire"),tr("ON では自動で連射。ショットボタンを押す間だけ止まります。","Fire continuously. Hold the fire button to stop.")},
        {tr("当たり判定の表示","Hitbox"),tr("機体の中心にある白い点が、自機の当たり判定です。","Only the white core of your ship can be hit.")},
        {tr("背景を暗くする","Dim background"),tr("戦闘中の背景を暗くして、弾と予兆を見やすくします。","Darken the city so bullets and warning lines stand out.")},
        {tr("ボム・撃破時の光","Flash intensity"),tr("ボムやボス撃破の発光と路面の反射を抑えられます。","Adjust bombs, explosions and reflections on the street.")},
        {tr("画面の揺れ","Screen shake"),tr("被弾、ボム、撃破時の揺れを調整します。","Adjust shake from damage, bombs and explosions.")},
        {tr("ゲームパッドの振動","Controller vibration"),tr("振動の強さを変更すると、短く振動します。","Changing the strength plays a short vibration.")},
        {tr("戦闘の再開カウント","Resume countdown"),tr("一時停止から戻るとき、自機の位置を確認する時間を設けます。","Take a moment to locate your ship when you unpause.")}
    }};
    const std::array<std::string_view,4> shades{tr("標準","Default"),tr("少し暗く","Slight"),tr("暗く","Dark"),tr("最も暗く","Darkest")};
    const std::array<std::string_view,3> gains{"OFF",tr("弱い","Low"),tr("標準","Default")}, lights{tr("最小","Minimal"),tr("控えめ","Reduced"),tr("標準","Default")};
    const std::array<std::string_view,3> delays{"OFF",tr("1.2 秒","1.2 s"),tr("2.4 秒","2.4 s")};
    consolePlate(Finish::Case,{first.x-19,109,first.width+38,460},1.f,0xffffff,12);
    int description=static_cast<int>(g.options.row);
    for(int i=0;i<SettingCount;++i) {
        const auto id=static_cast<Setting>(i);
        const auto row=settingRow(id,view.compact);
        const bool selected=g.options.row==id, hot=hover==settingCommand(id);
        const int value=g.settings.get(id),limit=FlightSettings::Limits[i];
        const float right=row.x+row.width,mid=row.y+row.height*.5f;
        if(hot) description=i;
        consolePlate(selected?Finish::Lacquer:Finish::Blue,row,1,selected||hot?0xffffff:0xb2bab9,6);
        pilotLamp(selected?Fitting::Amber:hot?Fitting::Turquoise:Fitting::Off,
                  row.x+22,mid,16,g.settings.glow());
        fitted(captions[i].label,row.x+39,mid+7,row.width-304,19,selected?Ivory:Paper);
        for(int sign:{-1,1}) {
            const float x=right-arrowInset(id,sign);
            const bool active=sign<0?value>0:value<limit;
            for(int end:{-1,1}) line(x+sign*3,mid,x-sign*3,mid+end*7,2,Champagne,active?.98f:.18f);
        }
        if(volumeRow(id)) {
            const VolumeRail rail(row);
            rect(rail.zero-1,mid,limit*rail.Pitch+2,6,Ink);
            rect(rail.zero,mid+1,value*rail.Pitch,3,Teal,.91f);
            for(int n=0;n<=limit;++n) {
                const float height=n%5==0?7.f:4.f;
                rect(rail.at(n)-.75f,mid-5-height,1.5f,height,n<=value?Ivory:Brass,.94f);
            }
            const float head=rail.at(value);
            fitting(Fitting::Lever,head,mid+3,29);
            code(digits(value),right-55,mid+6,18,Ivory,1);
        } else {
            const float arc=(float(value)/limit-.5f)*Pi*1.34f;
            fitting(selected?Fitting::Valve:Fitting::Knob,right-178,mid,32,1,arc);
            const auto label=id==Setting::Core ? (value?tr("常時","Always"):tr("低速時","In focus")) :
                             id==Setting::AutoShot ? (value?"ON":"OFF") :
                             id==Setting::Reentry ? delays[value] :
                             id==Setting::Shade ? shades[value] : id==Setting::Glow ? lights[value] : gains[value];
            fitted(label,right-107,mid+7,95,18,selected?Ivory:Paper,Type::Japanese,.5f);
        }
    }
    const bool glass=hasInspectionGlass(g,view.compact);
    if(glass) inspectionGlass(g,g.options.row,settingsGlass(view.compact),dt,muted);
    else inspection=Setting::Count;
    consolePlate(Finish::Glass,{first.x,571,first.width,39},1.f,0xffffff,6);
    const bool turn=glass && volumeRow(g.options.row) && volumeRow(Setting(description)) &&
                    device==PromptDevice::Keyboard && !muted;
    const auto hint=turn?tr("矢印・レバーのほか、メーターの目盛りを直接なぞっても調整できます。",
                            "Use the arrows, drag a lever or turn the dial along its scale."):captions[description].hint;
    fitted(hint,first.x+14,596,first.width-28,16,Paper);
    const auto back=settingsBackButton(view.compact);
    consoleSwitch(back,MenuCommand::CloseOptions,tr("戻る","Back"),CancelKey);
    // The lamp on the cabin sill sits just behind this legend.
    const float centre=first.x+first.width-142.f;
    consolePlate(Finish::Glass,{centre-142,624,284,48},.96f,0xffffff,6);
    rect(centre,635,1,26,Brass,.56f);
    for(bool horizontal:{false,true}) {
        const float cx=centre+(horizontal?34.f:-107.f);
        if(device==PromptDevice::Gamepad) {
            rect(cx-13,643.5f,26,9,horizontal?Champagne:Muted,horizontal?1.f:.55f);
            rect(cx-4.5f,635,9,26,horizontal?Muted:Champagne,horizontal?.55f:1.f);
            shape(art::Disc,cx,648,5,5,Ink);
        } else text(horizontal?"← →":"↑ ↓",cx,655,18,Champagne,Type::Japanese,.5f);
        fitted(horizontal?tr("変更","Adjust"):tr("選択","Select"),cx+61,654,76,17,Ivory,Type::Japanese,.5f);
    }
}

void Presentation::Impl::bindingPanel(const Game& g,bool compact) {
    const auto& edit=g.options.bindings;
    const auto& layout=g.settings.controls;
    const auto table=settingRow(Setting::Music,compact);
    using C=FlightControls;
    const float x=table.x,right=x+table.width;
    const auto keyColumn=bindingBox(C::Shot,compact);
    const auto padColumn=bindingBox(C::PadShot,compact);
    const int chosen=edit.slot();
    const int active=edit.capturing()?Gold:Champagne;
    const std::array<std::string_view,C::KeyCount> names{
        tr("ショット","Fire"),tr("低速","Focus"),tr("ボム","Bomb"),tr("ショット予備","Alt. fire"),tr("上に移動","Move up"),tr("左に移動","Move left"),tr("下に移動","Move down"),tr("右に移動","Move right")
    };
    text(tr("操作設定","Controls"),x,106,39,Ivory,Type::Display);
    code("FLIGHT ONLY",right,103,15,Champagne,1);
    consolePlate(Finish::Glass,{x,116,table.width,33},1.f,0xffffff,5);
    code("ACTION",x+16,139,13,Ice);
    code("KEYBOARD",keyColumn.x+77,139,13,chosen>=C::KeyCount?Ice:active,.5f);
    code("GAMEPAD",padColumn.x+77,139,13,chosen>=C::KeyCount && chosen<C::Count?active:Ice,.5f);
    for(int i=0;i<C::KeyCount;++i) {
        const auto row=bindingBox(i,compact);
        const bool selected=edit.row==i;
        consolePlate(selected?Finish::Blue:Finish::Glass,{x,row.y,table.width,row.height},1.f,0xffffff,5);
        pilotLamp(selected?Fitting::Amber:Fitting::Off,x+21,row.y+20,15,g.settings.glow());
        text(names[i],x+39,row.y+27,18,selected?Ivory:Paper);
        if(i>=C::Up) {
            const std::array<std::string_view,4> arrows{"↑","←","↓","→"};
            text(arrows[i-C::Up],keyColumn.x-24,row.y+27,17,Muted,Type::Japanese,.5f);
        }
    }
    for(int slot=0;slot<C::Count;++slot) {
        const auto box=bindingBox(slot,compact);
        const bool focused=slot==chosen,hot=hover==bindingCommand(slot);
        const bool held=(edit.held&(1u<<slot))!=0;
        const int ink=focused?Ivory:held||hot?0x371e12:Paper;
        const float mid=box.x+.5f*box.width;
        const float dip=held?2.f:0.f;
        consolePlate(focused?Finish::Lacquer:(hot||held)?Finish::Ceramic:Finish::Blue,
                     {box.x,box.y+dip,box.width,box.height-dip},1,0xffffff,6);
        if(held || hot || focused || slot==edit.swapped)
            pilotLamp(held || slot==edit.swapped?Fitting::Turquoise:Fitting::Amber,box.x+17,box.y+21+dip,13,g.settings.glow());
        if(focused && edit.capturing()) {
            for(int i=-1;i<=1;++i)
                rect(mid+i*13-3,box.y+18,6,6,Gold,.36f+.61f*wave(clock*8.f-i*1.25f));
        } else code(layout.label(slot),mid,box.y+27+dip,18,ink,.5f);
    }
    code("-",right-77,bindingBox(C::Alternate,compact).y+26,16,Muted,.5f);
    const float cx=right-77,cy=bindingBox(C::Up,compact).y+70;
    consolePlate(Finish::Glass,{padColumn.x,cy-70,padColumn.width,185},1.f,0xffffff,7);
    fitting(Fitting::Gear,cx,cy,98,.81f);
    shape(art::Disc,cx,cy,76,76,Navy);
    rect(cx-9,cy-26,18,52,Ice,.92f);
    rect(cx-26,cy-9,52,18,Ice,.92f);
    for(int sign:{-1,1}) {
        rect(cx+sign*18-1,cy-5,2,10,Navy);
        rect(cx-5,cy+sign*18-1,10,2,Navy);
    }
    shape(art::Disc,cx,cy,10,10,Navy);
    code("D-PAD / STICK",cx,cy+62,14,Ice,.5f);
    text(tr("固定","Fixed"),cx,cy+86,14,Muted,Type::Japanese,.5f);
    const auto note=edit.confirmingReset()?tr("全てのキーとボタンを初期配置に戻しますか？","Reset all flight controls to their defaults?"):
                    edit.capturing()?(chosen<C::KeyCount ?
                        (edit.rejected?tr("そのキーは使えません。別のキーを押してください。","That key is unavailable. Try another."):
                                       tr("割り当てるキーを押してください。M・P・T は予約済みです。","Press a key. M, P and T are reserved.")):
                        (edit.rejected?tr("そのボタンは使えません。別のボタンを押してください。","That button is unavailable. Try another."):
                                       tr("ボタンを押してください。Y・START・BACK は予約済みです。","Press a button. Y, START and BACK are reserved."))):
                    edit.swapped>=0?tr("使用中の割り当てと交換しました。","Swapped the two controls."):
                    chosen==C::Count?tr("戦闘用の操作だけを初期配置に戻します。","Restore the default flight controls."):
                    tr("変更する欄を選んで決定。使用中の割り当ては交換されます。","Select a control. Choosing one in use swaps the two.");
    consolePlate(Finish::Glass,{x,544,table.width,59},1.f,0xffffff,7);
    fitted(note,x+13,568,table.width-26,16,edit.capturing() || edit.confirmingReset() || edit.swapped>=0 ? Gold : Paper);
    fitted(tr("矢印キーでも移動できます。メニューの操作は変わりません。","Arrow keys still move your ship. Menu controls stay the same."),x+13,591,table.width-26,15,Ice);
    const auto back=settingsBackButton(compact),reset=bindingBox(C::Count,compact);
    const bool waiting=edit.capturing()||edit.confirmingReset();
    consoleSwitch(back,MenuCommand::CloseOptions,waiting?tr("取消","Cancel"):tr("戻る","Back"),
                  edit.capturing()?ReportBackKey:CancelKey,false,19);
    if(!edit.capturing()) {
        const bool selected=chosen==C::Count || hover==bindingCommand(C::Count);
        const int ink=edit.confirmingReset()?Gold:selected?Ivory:Ice;
        consolePlate(selected?Finish::Lacquer:Finish::Blue,reset);
        text(edit.confirmingReset()?tr("初期化を決定","Confirm reset"):tr("初期配置に戻す","Reset controls"),reset.x+reset.width*.5f,reset.y+34,18,ink,Type::Japanese,.5f);
        const float centre=.5f*(back.x+back.width+reset.x);
        consolePlate(Finish::Glass,{centre-71,reset.y+5,142,45},1.f,0xffffff,5);
        text(tr("決定","Set"),centre-40,reset.y+34,16,Paper,Type::Japanese,.5f);
        code(ConfirmKey.label(device),centre+19,reset.y+33,14,Ice,.5f);
    }
}
