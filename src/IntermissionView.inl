void Presentation::Impl::intermissionPanel(const Game& g) {
    const int w=context->window->GetWidth(),h=context->window->GetHeight();
    const auto area=intermissionLayout(w,h);
    const auto& view=area.view;
    zoom=view.scale; originX=view.x; originY=view.y;
    const float left=-originX/zoom,top=-originY/zoom,fillW=w/zoom,fillH=h/zoom;
    const auto& rest=g.intermission;
    const auto& stored=g.intermissionPreview();
    const bool retry=rest.prompt==Intermission::Prompt::Continue;
    const bool replace=rest.prompt==Intermission::Prompt::Replace;
    const auto& district=districts[stored.nextSector-1];
    const auto& pilot=pilotInfo(stored.pilot,language);
    const auto accent=replace?Gold:district.accent;
    const float x=area.primary.x;
    rect(left,top,fillW,fillH,Ink);
    cover(backgrounds[stored.nextSector-1],left,top,fillW,fillH,.52f,.48f,1.04f,.86f);
    if(!view.compact) {
        auto figure=artwork(standingFor(stored.pilot));
        if(figure.texture.IsValid()) {
            const float scale=1270.f/figure.area.bottom;
            const float y=36.f;
            image(figure,950.f,y+figure.area.bottom*scale*.5f,figure.area.right*scale,figure.area.bottom*scale,
                  0xffffff,1,0,stored.pilot!=Pilot::Nagi);
        }
    }
    rain(left,top,fillW,fillH,view.compact?28:64,clock,.13f);
    shape(art::FadeY,640.f,658,2600,206,Ink,.91f,Pi);
    rect(left,top,x-left+467.f,fillH,Ink,.90f);
    shape(art::FadeX,x+625,360,316,fillH,Ink,.90f);
    insignia(x,54,27,accent);
    code("DISTRICT ZERO  /  STORY",x+44,75,16,Ice);
    code(clockText(stored.elapsed),x+540,75,20,Paper,1);
    rect(x,99,540,1,Ice,.32f);
    fitted(retry?tr("この地区から再開しますか？","Retry this district?"):
           replace?tr("中断データを上書きしますか？","Replace saved flight?"):tr("中断した飛行","Saved flight"),
           x-2,164,540,replace || retry?33.f:40.f,Paper,Type::Display);
    code("NEXT   /   "+digits(stored.nextSector,2)+"   "+std::string(difficultyName(stored.difficulty)),
         x,221,17,accent);
    fitted(district.name.in(language),x-3,288,view.compact?372.f:540.f,49,Paper,Type::Display);
    if(view.compact) {
        pilotPortrait(stored.pilot,x+388,195,152,99);
        stroke(x+388,195,152,99,Ice,.56f);
    }
    rect(x,315,540,1,Ice,.34f);
    code("PILOT",x,346,14,Ice);
    code("SCORE",x+121,346,14,Ice);
    code("HULL",x+341,346,14,Ice);
    code("BOMB",x+427,346,14,Ice);
    code("PWR",x+506,346,14,Ice);
    fitted(pilot.name,x,386,108,28,pilot.accent,Type::Display);
    code(digits(stored.score,8),x+121,386,31,Paper);
    code(digits(stored.lives),x+345,386,30,Paper);
    code(digits(std::min(stored.bombs+1,MaxBombs)),x+431,386,30,Paper);
    code(digits(stored.power),x+510,386,30,Paper);
    rect(x,410,540,1,Ice,.34f);
    if(retry) {
        fitted(tr("前の地区までの選択と得点を引き継ぎます。","Keep your choices and score from earlier districts."),
               x,445,540,18,Paper);
    } else if(replace) {
        std::string update=tr("新しい中断地点　","New save   ");
        update+=districts[g.sector].name.in(language);
        update+="  /  ";
        update+=pilotInfo(g.pilot,language).name;
        update+="  /  ";
        update+=difficultyName(g.difficulty);
        fitted(update,x,445,540,18,accent);
    } else text(tr("再開すると、この中断データは消えます。","Resuming consumes this save."),x,445,18,Paper);
    if(rest.failed) text(tr("保存できませんでした。空き容量や保存先をご確認ください。","Save failed. Check free space and write access."),x,479,17,Red);
    else if(retry || (!replace && stored.report.restarts))
        fitted(tr("再開後は自己ベストの対象外です。","Continues do not set high scores."),x,477,540,18,Gold);
    else text(replace?tr("上書きすると、以前の飛行には戻れません。","Replacing the save erases the previous flight."):tr("「最初から」を選んでも、中断データは残ります。","A new flight keeps this save until you overwrite it."),x,477,17,Ice);
    const auto button=[&](MenuButton b,MenuCommand command,bool selected,std::string_view label) {
        const bool hot=hover==command;
        rect(b.x,b.y,b.width,b.height,selected?(replace && !rest.second?0x543026:0x1c3d42):Ink,.95f);
        stroke(b.x,b.y,b.width,b.height,selected?accent:Ice,selected||hot?1.f:.45f);
        if(selected) {
            rect(b.x,b.y,4,b.height,accent);
            key(b.x+19,b.y+19,72,"ENTER / A",Paper);
        }
        text(label,b.x+(selected?111:b.width*.5f),b.y+38,21,hot?accent:Paper,Type::Japanese,selected?0.f:.5f);
    };
    button(area.primary,MenuCommand::RestPrimary,!rest.second,retry?tr("再開する","Continue"):replace?tr("上書きする","Replace"):tr("続きから","Resume"));
    button(area.secondary,MenuCommand::RestSecondary,rest.second,replace || retry?tr("やめる","Cancel"):tr("最初から","New flight"));
    key(area.back.x,area.back.y+11,69,"ESC / B");
    text(tr("戻る","Back"),area.back.x+86,area.back.y+29,18,hover==MenuCommand::RestBack?Teal:Ice);
}
