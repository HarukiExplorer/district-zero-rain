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
    } else {
        rect(left,top,SettingsEdge-left,h,Ink);
        rect(SettingsEdge,top,1.f,h,Teal,.34f);
    }
    insignia(first.x,40,28,Teal);
    code("F L I G H T   /   S E T U P",first.x+40,61,14,Ice);
    text("設定",first.x-2,107,42,Paper,Type::Display);
    if(muted) text("M  ミュート中",first.x+first.width,102,17,Gold,Type::Japanese,1);

    struct Caption { std::string_view label,hint; };
    constexpr std::array<Caption,SettingCount> captions{{
        {"BGM","音楽の音量を調整します。"},
        {"効果音","通信音、射撃音、操作音の音量を調整します。"},
        {"オートショット","ON では自動で連射。Z・Space・A を押す間だけ止まります。"},
        {"当たり判定の表示","機体の中心にある白い点が、自機の当たり判定です。"},
        {"背景を暗くする","戦闘中の背景を暗くして、弾と予兆を見やすくします。"},
        {"ボム・撃破時の光","ボムやボス撃破の発光と路面の反射を抑えられます。"},
        {"画面の揺れ","被弾、ボム、撃破時の揺れを調整します。"},
        {"ゲームパッドの振動","振動の強さを変更すると、短く振動します。"},
        {"戦闘の再開カウント","一時停止から戻るとき、自機の位置を確認する時間を設けます。"}
    }};
    constexpr std::array<std::string_view,4> shades{"標準","少し暗く","暗く","最も暗く"};
    constexpr std::array<std::string_view,3> gains{"OFF","弱い","標準"}, lights{"最小","控えめ","標準"};
    constexpr std::array<std::string_view,3> delays{"OFF","1.2 秒","2.4 秒"};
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
            const auto label=id==Setting::Core ? (value?"常時":"低速時") :
                             id==Setting::AutoShot ? (value?"ON":"OFF") :
                             id==Setting::Reentry ? delays[value] :
                             id==Setting::Shade ? shades[value] : id==Setting::Glow ? lights[value] : gains[value];
            text(label,right-128,mid+7,18,selected?Teal:Paper,Type::Japanese,.5f);
        }
    }
    rect(first.x,566,first.width,39,Ink,.78f);
    text(captions[static_cast<int>(g.options.row)].hint,first.x+12,592,16,Ice);
    const auto back=settingsBackButton(view.compact);
    rect(back.x,back.y,back.width,back.height,Ink,.91f);
    stroke(back.x,back.y,back.width,back.height,hover==MenuCommand::CloseOptions?Teal:Ice,.67f);
    text("戻る",back.x+17,back.y+35,20,Paper);
    code("ESC / B",back.x+back.width-16,back.y+34,14,Ice,1);
    text("↑ ↓  選択      ← →  変更",first.x+first.width,655,17,Paper,Type::Japanese,1);
}
