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
    fitting(Fitting::Wing,x+37,67,76);
    code("DISTRICT ZERO   /   STORY",x+90,72,15,Champagne);
    code(clockText(stored.elapsed),x+540,73,20,Ivory,1);
    brassRule(x,x+540,99);
    fitted(retry?tr("この地区から再開しますか？","Retry this district?"):
           replace?tr("中断データを上書きしますか？","Replace saved flight?"):tr("中断した飛行","Saved flight"),
           x-2,161,540,replace || retry?33.f:40.f,Ivory,Type::Display);
    // The front of the ticket always identifies the existing save. Only
    // the small indicator below it describes the proposed replacement.
    const auto caption=retry?"CONTINUE":replace?"ON FILE":"NEXT";
    consolePlate(Finish::Glass,{x-4,188,548,107},1,0xffffff,9);
    stationBadge(stored.nextSector,x+48,241,78);
    code(std::string(caption)+"   /   "+digits(stored.nextSector,2)+"   "+std::string(difficultyName(stored.difficulty)),
         x+103,225,15,accent);
    fitted(district.name.in(language),x+102,270,view.compact?267.f:411.f,37,Ivory,Type::Display);
    if(view.compact) {
        pilotPortrait(stored.pilot,x+385,199,146,85);
        stroke(x+385,199,146,85,Champagne,.56f);
    }
    paperTicket({x-4,311,549,97});
    const int strike=0x43271d;
    const int stamp=0x8c3c2b;
    code("PILOT",x+24,342,14,stamp);
    code("SCORE",x+136,342,14,stamp);
    code("HULL",x+309,342,14,stamp);
    code("BOMB",x+369,342,14,stamp);
    code("POWER",x+480,342,14,stamp,.5f);
    fitted(pilot.name,x+23,382,103,26,strike,Type::Display);
    code(digits(stored.score,8),x+136,382,28,strike);
    code(digits(stored.lives),x+325,382,28,strike,.5f);
    code(digits(std::min(stored.bombs+1,MaxBombs)),x+385,382,28,strike,.5f);
    code(digits(stored.power),x+480,382,28,stamp,.5f);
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
        if(selected) consoleSwitch(b,command,label,"ENTER / A",true,20);
        else {
            const bool hot=hover==command;
            consolePlate(hot?Finish::Ceramic:Finish::Blue,b);
            fitted(label,b.x+b.width*.5f,b.y+37,b.width-38,20,hot?Ink:Paper,Type::Japanese,.5f);
        }
    };
    button(area.primary,MenuCommand::RestPrimary,!rest.second,retry?tr("再開する","Continue"):replace?tr("上書きする","Replace"):tr("続きから","Resume"));
    button(area.secondary,MenuCommand::RestSecondary,rest.second,replace || retry?tr("やめる","Cancel"):tr("最初から","New flight"));
    consoleSwitch(area.back,MenuCommand::RestBack,tr("戻る","Back"),"ESC / B",false,17);
}
