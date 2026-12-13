void Presentation::Impl::settingsPanel(const Game& g,bool muted) {
    const int ww=context->window->GetWidth(),wh=context->window->GetHeight();
    const auto view=practiceViewport(ww,wh);
    zoom=view.scale; originX=view.x; originY=view.y;
    const float left=-originX/zoom,top=-originY/zoom,w=ww/zoom,h=wh/zoom;
    const auto first=settingRow(Setting::Music,view.compact);
    if(g.screen==Screen::Title || view.compact || g.bossIntro.active()) {
        cover(Key,left,top,w,h,.72f,.42f,1.06f,.81f);
        rain(left,top,w,h,view.compact?36:60,clock,.14f);
        shape(art::FadeX,first.x+first.width*.44f,360,first.width*1.74f,h,Ink,.98f);
        if(view.compact) rect(left,top,w,h,Ink,.47f);
    } else {
        rect(left,top,SettingsEdge-left,h,Ink);
        rect(SettingsEdge,top,1.f,h,Teal,.34f);
    }
    insignia(first.x,40,28,Teal);
    code("F L I G H T   /   S E T U P",first.x+40,61,14,Ice);
    if(g.options.bindings.visible()) {
        bindingPanel(g,view.compact);
        return;
    }
    languageButton(setupLanguageButton(view.compact));
    fitted(tr("設定","Setup"),first.x-2,107,118,42,Paper,Type::Display);
    const auto controls=bindingsButton(view.compact);
    rect(controls.x,controls.y,controls.width,controls.height,Ink,.92f);
    stroke(controls.x,controls.y,controls.width,controls.height,Teal,hover==MenuCommand::OpenBindings?1.f:.56f);
    text(tr("操作設定","Controls"),controls.x+14,controls.y+28,18,Paper);
    code("T / Y",controls.x+controls.width-14,controls.y+27,15,Teal,1);
    if(muted) text(tr("M  ミュート中","M  Muted"),first.x+first.width,102,17,Gold,Type::Japanese,1);

    struct Caption { std::string_view label,hint; };
    const std::array<Caption,SettingCount> captions{{
        {"BGM",tr("音楽の音量を調整します。","Set the music volume.")},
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
    for(int i=0;i<SettingCount;++i) {
        const auto id=static_cast<Setting>(i);
        const auto row=settingRow(id,view.compact);
        const bool selected=g.options.row==id, hot=hover==settingCommand(id);
        const int value=g.settings.get(id),limit=FlightSettings::Limits[i];
        const float right=row.x+row.width,mid=row.y+row.height*.5f;
        rect(row.x,row.y,row.width,row.height,selected?0x16353d:hot?Navy:Ink,.94f);
        stroke(row.x,row.y,row.width,row.height,selected?Teal:Ice,selected?.93f:hot?.55f:.21f);
        if(selected) rect(row.x,row.y,4,row.height,Teal);
        text(captions[i].label,row.x+19,mid+7,19,selected?Paper:Ice);
        for(int sign:{-1,1}) {
            const float x=right-128.f+sign*101.f;
            const bool active=sign<0?value>0:value<limit;
            const int tint=selected || hot ? Teal : Ice;
            for(int end:{-1,1}) line(x+sign*3,mid,x-sign*3,mid+end*7,2,tint,active?.91f:.19f);
        }
        if(id==Setting::Music || id==Setting::Effects) {
            for(int n=0;n<10;++n)
                rect(right-200+n*11.f,mid-6,8,12,n<value?Teal:Muted,n<value?.96f:.28f);
            code(digits(value),right-55,mid+6,18,Paper,1);
        } else {
            const auto label=id==Setting::Core ? (value?tr("常時","Always"):tr("低速時","In focus")) :
                             id==Setting::AutoShot ? (value?"ON":"OFF") :
                             id==Setting::Reentry ? delays[value] :
                             id==Setting::Shade ? shades[value] : id==Setting::Glow ? lights[value] : gains[value];
            text(label,right-128,mid+7,18,selected?Teal:Paper,Type::Japanese,.5f);
        }
    }
    rect(first.x,566,first.width,39,Ink,.78f);
    fitted(captions[static_cast<int>(g.options.row)].hint,first.x+12,592,first.width-24,16,Ice);
    const auto back=settingsBackButton(view.compact);
    rect(back.x,back.y,back.width,back.height,Ink,.91f);
    stroke(back.x,back.y,back.width,back.height,hover==MenuCommand::CloseOptions?Teal:Ice,.67f);
    text(tr("戻る","Back"),back.x+17,back.y+35,20,Paper);
    code("ESC / B",back.x+back.width-16,back.y+34,14,Ice,1);
    text(tr("↑ ↓  選択      ← →  変更","↑ ↓  Select      ← →  Adjust"),first.x+first.width,655,17,Paper,Type::Japanese,1);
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
    const int active=edit.capturing()?Gold:Teal;
    const std::array<std::string_view,C::KeyCount> names{
        tr("ショット","Fire"),tr("低速","Focus"),tr("ボム","Bomb"),tr("ショット予備","Alt. fire"),tr("上に移動","Move up"),tr("左に移動","Move left"),tr("下に移動","Move down"),tr("右に移動","Move right")
    };
    text(tr("操作設定","Controls"),x-2,107,39,Paper,Type::Display);
    code("FLIGHT ONLY",right,103,15,Teal,1);
    rect(x,118,table.width,31,Ink,.86f);
    code("ACTION",x+16,139,13,Ice);
    code("KEYBOARD",keyColumn.x+77,139,13,chosen>=C::KeyCount?Ice:Teal,.5f);
    code("GAMEPAD",padColumn.x+77,139,13,chosen>=C::KeyCount && chosen<C::Count?Teal:Ice,.5f);
    for(int i=0;i<C::KeyCount;++i) {
        const auto row=bindingBox(i,compact);
        const bool selected=edit.row==i;
        rect(x,row.y,table.width,row.height,selected?0x162c38:Ink,.91f);
        if(selected) rect(x,row.y,3,row.height,active);
        text(names[i],x+16,row.y+28,18,selected?Paper:Ice);
        if(i>=C::Up) {
            const std::array<std::string_view,4> arrows{"↑","←","↓","→"};
            text(arrows[i-C::Up],keyColumn.x-24,row.y+27,17,Muted,Type::Japanese,.5f);
        }
    }
    for(int slot=0;slot<C::Count;++slot) {
        const auto box=bindingBox(slot,compact);
        const bool focused=slot==chosen,hot=hover==bindingCommand(slot);
        const bool held=(edit.held&(1u<<slot))!=0;
        const int ink=focused?active:slot==edit.swapped?Gold:hot||held?Teal:Ice;
        const float mid=box.x+.5f*box.width;
        if(held || hot || focused) rect(box.x,box.y,box.width,box.height,ink,held?.26f:hot?.12f:.085f);
        stroke(box.x,box.y,box.width,box.height,ink,focused||held||hot?.95f:.32f);
        if(held) rect(box.x+4,box.y+box.height-4,box.width-8,2,ink);
        if(focused && edit.capturing()) {
            for(int i=-1;i<=1;++i)
                rect(mid+i*13-3,box.y+18,6,6,Gold,.36f+.61f*wave(clock*8.f-i*1.25f));
        } else code(layout.label(slot),mid,box.y+27,18,focused||held?Paper:Ice,.5f);
    }
    code("-",right-77,bindingBox(C::Alternate,compact).y+26,16,Muted,.5f);
    const float cx=right-77,cy=bindingBox(C::Up,compact).y+70;
    rect(padColumn.x,cy-70,padColumn.width,185,Ink,.94f);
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
    rect(x,544,table.width,59,Ink,.91f);
    fitted(note,x+13,568,table.width-26,16,edit.capturing() || edit.confirmingReset() || edit.swapped>=0 ? Gold : Paper);
    fitted(tr("矢印キーでも移動できます。メニューの操作は変わりません。","Arrow keys still move your ship. Menu controls stay the same."),x+13,591,table.width-26,15,Ice);
    const auto back=settingsBackButton(compact),reset=bindingBox(C::Count,compact);
    const bool waiting=edit.capturing()||edit.confirmingReset();
    rect(back.x,back.y,back.width,back.height,Ink,.96f);
    stroke(back.x,back.y,back.width,back.height,hover==MenuCommand::CloseOptions?Teal:Ice,.76f);
    fitted(waiting?tr("取消","Cancel"):tr("戻る","Back"),back.x+14,back.y+34,73,19,Paper);
    code(edit.capturing()?"ESC / BACK":"ESC / B",back.x+back.width-12,back.y+33,14,Ice,1);
    if(!edit.capturing()) {
        const bool selected=chosen==C::Count || hover==bindingCommand(C::Count);
        const int ink=edit.confirmingReset()?Gold:selected?Teal:Ice;
        rect(reset.x,reset.y,reset.width,reset.height,Ink,.96f);
        stroke(reset.x,reset.y,reset.width,reset.height,ink,selected?1.f:.58f);
        text(edit.confirmingReset()?tr("初期化を決定","Confirm reset"):tr("初期配置に戻す","Reset controls"),reset.x+reset.width*.5f,reset.y+34,18,ink,Type::Japanese,.5f);
        const float centre=.5f*(back.x+back.width+reset.x);
        rect(centre-71,reset.y+5,142,45,Ink,.75f);
        text(tr("決定","Set"),centre-40,reset.y+34,16,Paper,Type::Japanese,.5f);
        code("ENTER / A",centre+19,reset.y+33,14,Ice,.5f);
    }
}
