// Included after the guide's text helpers; uses the same readable font.
struct ConsoleState {
    bool open=false,wasPaused=false;
    std::string input,draft;
    std::vector<std::string> lines,history;
    int scroll=0,historyAt=0;
} console;
struct ConsoleCommand {const char *name,*cheat,*help;};
static const ConsoleCommand consoleCommands[]={
    {"god","iddqd","Toggle god mode"},{"giveall","idkfa","Weapons, ammo, armor and keys"},
    {"noclip","idclip","Walk through walls"},{"notarget","notarget","Monsters ignore you"},
    {"fly","idfly","Toggle flight"},
    {"kamehameha","kamehameha","BFG destruction test: timed charge, beam and explosion"},
    {"netmode",nullptr,"Local respawns and recoverable backpacks; netmode on/off"},
    {"tuinshotty",nullptr,"Toggle pump-free firing for the regular shotgun"},
    {"johnromeroboomstick","johnromeroboomstick","Give and equip the super shotgun"},
    {"johnromerogod","johnromerogod","Toggle Romero rockets"},
    {"iddqd","iddqd","Same as god"},{"idkfa","idkfa","Same as giveall"},
    {"idfa","idfa","Weapons, ammo and armor"},{"idclip","idclip","Same as noclip"},
    {"idfly","idfly","Same as fly"},
    {"help",nullptr,"List commands"},{"commands",nullptr,"List commands"},
    {"clear",nullptr,"Clear the console"},{"close",nullptr,"Return to the game"}
};
void consoleLog(const std::string &text){
    guideLoadFont();
    for(auto &line:guideWrap(text,612))console.lines.push_back(line);
    if(console.lines.size()>200)console.lines.erase(console.lines.begin(),console.lines.end()-200);
    console.scroll=0;
}
void consoleList(){
    consoleLog("ALL COMMANDS");
    for(auto &command:consoleCommands){
        std::string name=command.name;
        if(name=="iddqd"||name=="idkfa"||name=="idclip"||name=="idfly"||name=="commands")continue;
        if(name=="god")name+=" / iddqd";else if(name=="giveall")name+=" / idkfa";
        else if(name=="noclip")name+=" / idclip";else if(name=="fly")name+=" / idfly";
        else if(name=="help")name+=" / commands";
        consoleLog(name+" - "+command.help);
    }
}
void consoleClose(){
    if(!console.open)return;
    searchInput(false);console.open=false;paused=console.wasPaused;
}
void consoleToggle(){
    if(console.open){consoleClose();return;}
    if(panel.open||guide.open||lan_menu)return;
    console.wasPaused=paused;if(!netgame)paused=true;console.open=true;
    if(console.lines.empty())consoleLog("TUIN ENGINE CONSOLE / Tab shows all commands.");
    if(auto *window=SDL_GetKeyboardFocus())SDL_StartTextInput(window);
    console.historyAt=(int)console.history.size();console.input.clear();console.scroll=0;
}
void consoleExecute(std::string input){
    auto first=input.find_first_not_of(" \t"),last=input.find_last_not_of(" \t");
    if(first==std::string::npos)return;
    input=input.substr(first,last-first+1);
    consoleLog("> "+input);
    if(console.history.empty()||console.history.back()!=input)console.history.push_back(input);
    if(console.history.size()>32)console.history.erase(console.history.begin());
    console.historyAt=(int)console.history.size();console.draft.clear();
    for(char &c:input)c=(char)std::tolower((unsigned char)c);
    if(input=="help"||input=="commands"){consoleList();return;}
    if(input=="clear"){console.lines.clear();return;}
    if(input=="close"){consoleClose();return;}
    bool isNetmode=input=="netmode"||input.rfind("netmode ",0)==0||input.rfind("netmode\t",0)==0;
    std::string netArg;
    if(isNetmode&&input.size()>7){auto at=input.find_first_not_of(" \t",7);if(at!=std::string::npos)netArg=input.substr(at);}
    std::string name=isNetmode?"netmode":input;
    const ConsoleCommand *command=nullptr;
    for(auto &candidate:consoleCommands)if(name==candidate.name){command=&candidate;break;}
    if(!command){consoleLog("Unknown command. Press Tab for the command list.");return;}
    if(gamestate!=GS_LEVEL||!players[consoleplayer].mo){consoleLog("Start or load a game first.");return;}
    if(netgame||demoplayback||demorecording||arcade_active){consoleLog("Cheats are unavailable in multiplayer, demos and scored Arcade runs.");return;}
    if(isNetmode){
        if(RunReplay_Playing()){consoleLog("Netmode cannot change during clean-run playback.");return;}
        if(!netArg.empty()&&netArg!="on"&&netArg!="off"&&netArg!="1"&&netArg!="0"){
            consoleLog("Usage: netmode [on/off]");return;
        }
        g_localrespawn=netArg.empty()?!g_localrespawn:(netArg=="on"||netArg=="1");
        consoleLog(g_localrespawn?"NETMODE ON - Use after death to respawn at map start. World progress and keys stay; recover your equipment from your dropped backpack.":"NETMODE OFF - Normal single-player death behavior restored.");
        return;
    }
    if(players[consoleplayer].health<=0){consoleLog("Load a game or respawn first.");return;}
    if(name=="tuinshotty"){
        if(RunReplay_Playing()){consoleLog("Cannot change shotgun cheats during replay.");return;}
        auto &player=players[consoleplayer];
        player.cheats^=CF_TUINSHOTTY;
        consoleLog((player.cheats&CF_TUINSHOTTY)?"TUINSHOTTY ON":"TUINSHOTTY OFF");
        return;
    }
    event_t key={ev_keydown,0,0,0};ST_Responder(&key);
    for(const char *p=command->cheat;*p;++p){key.data1=*p;ST_Responder(&key);}
    key.data1=0;ST_Responder(&key);
    consoleLog(players[consoleplayer].message?players[consoleplayer].message:"Command applied.");
}
void consoleText(const char *text){
    for(const unsigned char *p=(const unsigned char*)text;*p;++p)
        if(*p>=32&&*p<127&&*p!='`'&&*p!='~'&&console.input.size()<128)console.input+=(char)*p;
}
void consoleKey(int scan){
    switch(scan){
    case SDL_SCANCODE_ESCAPE:case SDL_SCANCODE_GRAVE:consoleClose();break;
    case SDL_SCANCODE_RETURN:case SDL_SCANCODE_KP_ENTER:{auto input=console.input;console.input.clear();consoleExecute(input);break;}
    case SDL_SCANCODE_BACKSPACE:if(!console.input.empty())console.input.pop_back();break;
    case SDL_SCANCODE_DELETE:console.input.clear();break;
    case SDL_SCANCODE_TAB:consoleList();break;
    case SDL_SCANCODE_PAGEUP:console.scroll=std::min(std::max(0,(int)console.lines.size()-14),console.scroll+7);break;
    case SDL_SCANCODE_PAGEDOWN:console.scroll=std::max(0,console.scroll-7);break;
    case SDL_SCANCODE_UP:
        if(console.historyAt==(int)console.history.size())console.draft=console.input;
        if(console.historyAt>0)console.input=console.history[--console.historyAt];break;
    case SDL_SCANCODE_DOWN:
        if(console.historyAt<(int)console.history.size())++console.historyAt;
        console.input=console.historyAt==(int)console.history.size()?console.draft:console.history[console.historyAt];break;
    default:break;
    }
}
void consoleDraw(unsigned *pixels){
    image=pixels;guideLoadFont();fill(0,0,width,height,0);
    fill(0,0,width,282,0xf00c1922);fill(0,0,width,2,gGold);
    guideText("TUIN ENGINE CONSOLE",12,10,gGold,true);
    guideText("~ / Esc: close   Tab: commands   Up/Down: history",12,31,gMuted);
    int end=std::max(0,(int)console.lines.size()-console.scroll),begin=std::max(0,end-14);
    int y=53;for(int n=begin;n<end;++n,y+=14)guideText(console.lines[n],12,y,gInk);
    fill(8,253,624,22,gCard);std::string input=console.input;
    while(!input.empty()&&guideTextWidth("> "+input+"_")>600)input.erase(input.begin());
    guideText("> "+input+"_",12,258,gTeal);
}
