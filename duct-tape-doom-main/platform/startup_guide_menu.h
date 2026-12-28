/* Startup guide presentation and controls. Reuses optionTabs: every persisted
   F4 option has the same value, dependency and description in this menu. */
static std::array<std::array<GuideGlyph,95>,2> guideFonts;
static bool guideFontReady=false,guideLucida=false;
static constexpr unsigned gBg=0xff0a1219,gPanel=0xff111e28,gCard=0xff192a36,
    gEdge=0xff30434d,gGold=0xffefbd70,gInk=0xffe6edf0,gMuted=0xff9bafb9,
    gTeal=0xff6edac0,gOff=0xff71838c,gRed=0xffff9a88;
void guideLoadFont(){
 if(guideFontReady)return;guideFontReady=true;
 guideLucida=guideSystemFont(guideFonts);
 // Other platforms retain the loaded game's readable small font.
 if(!guideLucida){loadFont();for(int size=0;size<2;++size)for(int c=32;c<127;++c){
  auto &g=guideFonts[size][c-32];const Glyph *source=glyphFor((char)c);
  if(source){g.w=source->width;g.h=source->height;g.pixels=source->shade;g.advance=g.w+1;}
  else g.advance=spaceWidth;
 }}
}
int guideTextWidth(const std::string &s,bool large=false){int w=0;for(unsigned char c:s)w+=guideFonts[large][c>=32&&c<127?c-32:'?'-32].advance;return w;}
void guideText(const std::string &s,int x,int y,unsigned color=gInk,bool large=false){
 for(unsigned char c:s){const auto &g=guideFonts[large][c>=32&&c<127?c-32:'?'-32];
  for(int yy=0;yy<g.h;++yy)for(int xx=0;xx<g.w;++xx){unsigned a=g.pixels[yy*g.w+xx];
   if(a&&x+xx>=0&&x+xx<width&&y+yy>=0&&y+yy<height)image[(y+yy)*width+x+xx]=shaded(color,a);}
  x+=g.advance;
 }
}
std::string guideClip(std::string s,int maxWidth){
 if(guideTextWidth(s)<=maxWidth)return s;
 while(!s.empty()&&guideTextWidth(s+"...")>maxWidth)s.pop_back();return s+"...";
}
std::vector<std::string> guideWrap(const std::string &s,int maxWidth){
 std::vector<std::string> lines;std::string line,word;
 auto append=[&](){if(word.empty())return;if(!line.empty()&&guideTextWidth(line+" "+word)>maxWidth){lines.push_back(line);line.clear();}
  if(!line.empty())line+=' ';line+=word;word.clear();};
 for(char c:s){if(c==' '||c=='\n'){append();if(c=='\n'){lines.push_back(line);line.clear();}}else word+=c;}
 append();if(!line.empty())lines.push_back(line);return lines;
}
void guideBox(int x,int y,int w,int h,unsigned color){
 fill(x+2,y,w-4,h,color);fill(x,y+2,w,h-4,color);
}
template<size_t N> std::vector<unsigned> guideDecode(const uint32_t (&runs)[N],int count){
 std::vector<unsigned> pixels;pixels.reserve(count);for(size_t i=0;i+1<N;i+=2)pixels.insert(pixels.end(),runs[i],runs[i+1]);return pixels;
}
struct GuideOptionPage {const char *title;std::vector<Option*> options;};
std::vector<GuideOptionPage> guideOptionPages(){
 std::vector<GuideOptionPage> pages;
 for(auto &section:guide.tabs[guide.category].sections){
  for(size_t first=0;first<section.options.size();first+=5){GuideOptionPage page{section.title,{}};
   for(size_t i=first;i<std::min(first+5,section.options.size());++i)page.options.push_back(&section.options[i]);pages.push_back(std::move(page));}
 }return pages;
}
static const char *guideRelated[]={
 "rewind|bullet_time|romero_commentary|startup_guide", "fps|startup_guide", "rewind", "bullet_time|bullet_time_speed",
 "mod_fluid_weapons|mod_fluid_sounds|mod_fluid_monsters|fluid_fast_pistol", "fluid_idle_gestures|fluid_rocket_fire", "controller_auto_aim|controller_sensitivity|controller_gesture|controller_alt_gesture",
 "pda|monster_scanner|combat_notices|key_pickup_hands", "sliding_doors", "blood|blood_style|barrel_corpse_gibs|blood_spray",
 "boss_ammo|boss_health_bars", "boss_second_phases|boss_health_bars", "boss_second_phases", "timed_berserk", "run_replay_smooth|rewind|bullet_time",
 "run_replay_smooth", "", "", "", "", "", "breakable_walls|through_walls|door_blowout|breach_doors",
 "hit_flinch|death_motion|advanced_tactics|aggressive_ai", "baked_lights|window_glass|shootable_lights|flashlight_shadows",
 "sky_layers|weather|fog|outdoor_wall_finish", "room_acoustics|sound_output|ambience|footsteps", "romero_commentary", "hud_style|voxel_models|fps",
 "controller_auto_aim", "fps|scale|msaa|bake_only_lights", "teleporter_previews", "secret_dissolve", "breakable_walls|destruction2|through_walls|breach_doors", "quake_rocket_impact", "hud_style", "impact_dents|breakable_walls"};
static_assert(sizeof(guideRelated)/sizeof(*guideRelated)==guidePageCount,"Every chapter needs a controls mapping");
Option *guideFind(const std::string &key){for(auto &tab:guide.tabs)for(auto &section:tab.sections)for(auto &o:section.options)if(o.key&&key==o.key)return &o;return nullptr;}
const char *guideToolTab(){switch(guide.page){case 1:case 20:return "Game";case 15:case 14:return "Run Replays";
 case 16:case 17:case 18:return "Video";case 19:return "Graffiti";case 28:return "Multiplayer";default:return nullptr;}}
void guideRefresh(){
 guide.controls.clear();guide.details=guide.binding=false;guide.detailScroll=0;guide.warning=0;guide.pending=nullptr;
 if(guide.options){auto pages=guideOptionPages();guide.optionPage=std::clamp(guide.optionPage,0,std::max(0,(int)pages.size()-1));
  if(!pages.empty())guide.controls=pages[guide.optionPage].options;
 }else{std::string keys=guideRelated[guide.page];size_t start=0;
  while(start<keys.size()){size_t end=keys.find('|',start);std::string key=keys.substr(start,end==std::string::npos?end:end-start);
   if(auto *o=guideFind(key))guide.controls.push_back(o);if(end==std::string::npos)break;start=end+1;}
 }
 int selected=guide.options?guide.category:guide.page,visible=guide.options?14:8;
 if(selected<guide.sideScroll)guide.sideScroll=selected;if(selected>=guide.sideScroll+visible)guide.sideScroll=selected-visible+1;
 guide.focus=guide.controls.empty()?101:0;
}
void guideOpen(){
 if(guide.open)return;P_RewindKey(0);guideLoadFont();guide.tabs=optionTabs(settings);guide.options=false;guide.page=guide.category=guide.optionPage=guide.sideScroll=0;guideRefresh();guide.focus=101;
 guide.open=true;guide.wasPaused=paused;if(!netgame)paused=true;guide.previousCursor=SDL_GetCursor();
 if(!guide.cursor){static auto pixels=guideDecode(guideHandRuns,guideHandWidth*guideHandHeight);
  SDL_Surface *surface=SDL_CreateSurfaceFrom(guideHandWidth,guideHandHeight,SDL_PIXELFORMAT_ARGB8888,pixels.data(),guideHandWidth*4);
  if(surface){guide.cursor=SDL_CreateColorCursor(surface,20,4);SDL_DestroySurface(surface);}}
 if(guide.cursor)SDL_SetCursor(guide.cursor);SDL_ShowCursor();
}
void guideClose(){if(!guide.open)return;paused=guide.wasPaused;guide.open=false;SDL_SetCursor(guide.previousCursor?guide.previousCursor:SDL_GetDefaultCursor());guide.previousCursor=nullptr;}
void showGuideFromSettings(){closePanel();guideOpen();}
void guidePage(int direction){
 if(guide.options){auto pages=guideOptionPages();guide.optionPage=std::clamp(guide.optionPage+direction,0,std::max(0,(int)pages.size()-1));}
 else guide.page=std::clamp(guide.page+direction,0,guidePageCount-1);
 guideRefresh();S_StartSound(NULL,Game_MenuSound(GAME_MENU_MOVE));
}
void guideMode(){guide.options=!guide.options;guide.sideScroll=0;guideRefresh();}
void guideSave(){settingsChanged();S_StartSound(NULL,Game_MenuSound(GAME_MENU_CHANGE));}
void guideResetDefaults(){
 guide.pending=nullptr;guide.binding=guide.details=false;
 const int fullscreen=settings.fullscreen,hudHelmet=settings.hudHelmet,hudStyle=settings.hudStyle,hudFace=settings.hudFace,hudLayout=settings.hudLayout,helmetFace=settings.helmetFace;const float hudScale=settings.hudScale;
 settings=Settings{};fitGame(settings);settings.fullscreen=fullscreen;settings.hudScale=hudScale;
 settings.hudHelmet=hudHelmet;settings.hudStyle=hudStyle;settings.hudFace=hudFace;settings.hudLayout=hudLayout;settings.helmetFace=helmetFace;
 // Emergency recovery uses a quiet baseline, rather than opting back into
 // destruction through the ordinary feature defaults.
 settings.breakableWalls=settings.throughWalls=settings.breachDoors=settings.deeperDig=0;
 settings.doorBlowout=settings.keyDoorShield=settings.switchDoorShield=0;
 settings.doorSparks=1; // Cosmetic default, independent of destruction.
 settings.slidingDoors=settings.destruction2=0;
 settings.secretDissolve=settings.impactDents=1;
 settings.playerSurfaceDamage=settings.monsterSurfaceDamage=settings.chainCollapses=settings.hangingFragments=0;
 guideSave();
 guide.tabs=optionTabs(settings);guide.options=false;guide.page=guide.category=guide.optionPage=guide.sideScroll=0;
 guideRefresh();guide.focus=107;guide.warning=5;guide.startupChecked=true;
 if(!netgame)paused=true;
}
void guideConfirm(bool yes){
 if(guide.warning==5){guide.warning=0;guide.pending=nullptr;return;}
 if(guide.warning==4){if(yes)guideResetDefaults();else{guide.warning=0;guide.pending=nullptr;}return;}
 if(yes&&guide.pending){*guide.pending->flag=1;if(guide.warning==6)settings.switchDoorShield=1;guideSave();}guide.warning=0;guide.pending=nullptr;
}
void guideChange(Option &o,int direction){
 if(!o.isEnabled(settings)){S_StartSound(NULL,Game_MenuSound(GAME_MENU_DENY));return;}
 if(o.kind==OptionKind::Check){
  if(!*o.flag&&(!strcmp(o.key,"outdoor_wall_finish")||!strcmp(o.key,"advanced_tactics")||!strcmp(o.key,"aggressive_ai")||!strcmp(o.key,"secret_dissolve")||!strcmp(o.key,"destruction2"))){guide.pending=&o;guide.warning=!strcmp(o.key,"destruction2")?6:!strcmp(o.key,"outdoor_wall_finish")?1:!strcmp(o.key,"secret_dissolve")?3:2;return;}
  *o.flag=!*o.flag;
 }else if(o.kind==OptionKind::Choice){int index=0,count=(int)o.values.size();if(!count)return;
  for(int i=0;i<count;++i)if(o.values[i]==*o.flag)index=i;*o.flag=o.values[(index+direction+count)%count];
 }else if(o.kind==OptionKind::Slider)*o.number=o.snap(*o.number+direction*o.step);
 else if(o.kind==OptionKind::Key){guide.pending=&o;guide.binding=true;return;}
 else return;
 guideSave();
}
void guideActivate(int control,int direction=1){
 guide.focus=control;
 if(control>=0&&control<(int)guide.controls.size()){guideChange(*guide.controls[control],direction);return;}
 switch(control){
 case 100:guidePage(-1);break;case 101:if(!guide.options&&guide.page+1==guidePageCount)guideClose();else guidePage(1);break;case 102:guideClose();break;
 case 107:guide.pending=nullptr;guide.binding=guide.details=false;guide.warning=4;break;
 case 103:guideMode();break;case 104:settings.startupGuide=!settings.startupGuide;guideSave();break;
 case 105:if(!guide.controls.empty()){guide.details=true;guide.detailScroll=0;if(guide.focus>=(int)guide.controls.size())guide.focus=0;}break;
 case 106:{const char *tab=guideToolTab();if(!tab)break;std::string name=tab;guideClose();I_Render3DSettingsMenu();
  for(size_t i=0;i<panel.tabs.size();++i)if(name==panel.tabs[i].title){selectTab((int)i);break;}break;}
 }
}
void guideKey(int key,int shift){
 if(guide.warning){if(key==SDL_SCANCODE_Y)guideConfirm(true);else if(key==SDL_SCANCODE_N||key==SDL_SCANCODE_ESCAPE||key==SDL_SCANCODE_RETURN||key==SDL_SCANCODE_KP_ENTER||key==SDL_SCANCODE_F4||(guide.warning==5&&key==SDL_SCANCODE_SPACE))guideConfirm(false);return;}
 if(guide.binding){if(key==SDL_SCANCODE_ESCAPE){guide.binding=false;guide.pending=nullptr;return;}
  int code=(key==SDL_SCANCODE_DELETE||key==SDL_SCANCODE_BACKSPACE)?0:key;
  if(code&&!validPeekBinding(code))return;int *other=guide.pending->flag==&settings.peekLeft?&settings.peekRight:&settings.peekLeft;
  if(code&&*other==code)*other=0;*guide.pending->flag=code;guide.binding=false;guide.pending=nullptr;guideSave();return;}
 if(guide.details){if(key==SDL_SCANCODE_ESCAPE||key==SDL_SCANCODE_RETURN||key==SDL_SCANCODE_H)guide.details=false;
  else if(key==SDL_SCANCODE_DOWN||key==SDL_SCANCODE_PAGEDOWN)++guide.detailScroll;else if(key==SDL_SCANCODE_UP||key==SDL_SCANCODE_PAGEUP)guide.detailScroll=std::max(0,guide.detailScroll-1);return;}
 std::vector<int> order;for(int i=0;i<(int)guide.controls.size();++i)order.push_back(i);for(int i:{107,103,104,100,101,102})order.push_back(i);if(!guide.options&&guideToolTab())order.push_back(106);
 switch(key){
 case SDL_SCANCODE_ESCAPE:case SDL_SCANCODE_F4:guideClose();break;
 case SDL_SCANCODE_TAB:case SDL_SCANCODE_UP:case SDL_SCANCODE_DOWN:{auto pos=std::find(order.begin(),order.end(),guide.focus);int i=pos==order.end()?0:(int)(pos-order.begin());
  int direction=key==SDL_SCANCODE_UP||(key==SDL_SCANCODE_TAB&&shift)?-1:1;guide.focus=order[(i+direction+(int)order.size())%order.size()];break;}
 case SDL_SCANCODE_LEFT:case SDL_SCANCODE_RIGHT:{int dir=key==SDL_SCANCODE_LEFT?-1:1;if(guide.focus>=0&&guide.focus<(int)guide.controls.size())guideActivate(guide.focus,dir);else guidePage(dir);break;}
 case SDL_SCANCODE_PAGEUP:guidePage(-1);break;case SDL_SCANCODE_PAGEDOWN:guidePage(1);break;
 case SDL_SCANCODE_HOME:if(guide.options)guide.optionPage=0;else guide.page=0;guideRefresh();break;
 case SDL_SCANCODE_END:if(guide.options)guide.optionPage=(int)guideOptionPages().size()-1;else guide.page=guidePageCount-1;guideRefresh();break;
 case SDL_SCANCODE_H:if(guide.focus>=0&&guide.focus<(int)guide.controls.size()){guide.details=true;guide.detailScroll=0;}break;
 case SDL_SCANCODE_RETURN:case SDL_SCANCODE_KP_ENTER:case SDL_SCANCODE_SPACE:guideActivate(guide.focus);break;
 default:break;
 }
}
int guideControlY(int index){return (guide.options?102:226)+index*(guide.options?31:28);}
void guideMouse(int x,int y,int button){
 if(guide.warning){if(button==1&&y>=240&&y<268){if(guide.warning==5&&x>=222&&x<490)guideConfirm(false);else if(x>=222&&x<344)guideConfirm(false);else if(x>=360&&x<490)guideConfirm(true);}return;}
 if(button==1&&y>=15&&y<43&&x>=278&&x<432){guideActivate(107);return;}
 if(guide.binding)return;
 if(guide.details){if(button==4)guide.detailScroll=std::max(0,guide.detailScroll-1);else if(button==5)++guide.detailScroll;
  else if(button==1&&y>=310&&y<340)guide.details=false;return;}
 if(button==4||button==5){int dir=button==4?-1:1;if(x<176)guide.sideScroll=std::clamp(guide.sideScroll+dir,0,std::max(0,(guide.options?(int)guide.tabs.size():guidePageCount)-(guide.options?14:8)));else guidePage(dir);return;}
 int control=-1;
 if(y>=15&&y<43&&x>=278&&x<432)control=107;
 else if(y>=15&&y<43&&x>=442&&x<622)control=103;
 else if(y>=352&&y<371&&x>=16&&x<620)control=104;
 else if(y>=374&&y<398){if(x>=184&&x<276)control=100;else if(x>=284&&x<376)control=101;else if(x>=468&&x<624)control=102;}
 else if(x>=18&&x<166&&y>=78&&y<78+(guide.options?14:8)*18){
  int index=guide.sideScroll+(y-78)/18,count=guide.options?(int)guide.tabs.size():guidePageCount;
  if(button==1&&index<count){if(guide.options){guide.category=index;guide.optionPage=0;}else guide.page=index;guideRefresh();}return;
 }else if(x>=184&&x<624){for(int i=0;i<(int)guide.controls.size();++i){int top=guideControlY(i);if(y>=top&&y<top+25){control=i;break;}}
  if(guide.options&&y>=268&&y<340&&button==1&&guide.focus>=0&&guide.focus<(int)guide.controls.size()){guide.details=true;guide.detailScroll=0;return;}
  if(!guide.options&&guideToolTab()&&guide.controls.size()<4&&y>=guideControlY((int)guide.controls.size())&&y<guideControlY((int)guide.controls.size())+25)control=106;
 }
 if(control<0)return;if(button==0){guide.focus=control;return;}
 if(button==1||button==3){if(control>=0&&control<(int)guide.controls.size()&&guide.controls[control]->kind!=OptionKind::Check&&guide.controls[control]->kind!=OptionKind::Key)
   guideActivate(control,button==3||x<536?-1:1);else guideActivate(control);}
}
void guideButton(int x,int y,int w,const std::string &label,int control,unsigned accent=gMuted){
 guideBox(x,y,w,24,gEdge);guideBox(x+1,y+1,w-2,22,guide.focus==control?0xff2b404c:gCard);if(guide.focus==control)fill(x,y+3,2,18,gGold);
 guideText(guideClip(label,w-16),x+8,y+6,accent);
}
void guideOption(Option &o,int index){
 int y=guideControlY(index);bool enabled=o.isEnabled(settings),focused=guide.focus==index;
 guideBox(184,y,440,25,focused?0xff28404c:gCard);if(focused)fill(184,y+3,2,19,gGold);
 guideText(guideClip(o.title,290),194,y+7,enabled?gInk:gOff);
 if(o.kind==OptionKind::Check){bool on=*o.flag!=0;guideBox(564,y+5,50,16,!enabled?0xff25313a:on?0xff204d44:0xff2f3c45);
  fill(on?601:568,y+8,8,10,enabled?(on?gTeal:gOff):gOff);guideText(on?"ON":"OFF",on?570:582,y+8,enabled?(on?gTeal:gInk):gOff);
 }else{std::string value=guide.binding&&guide.pending==&o?"PRESS KEY":valueText(o);
  guideText(guideClip(value,112),496,y+7,enabled?gTeal:gOff);guideText("<",484,y+7,gMuted);guideText(">",614,y+7,gMuted);}
}
void guideDraw(unsigned *pixels){
 image=pixels;guideLoadFont();fill(0,0,width,height,gBg);
 // Quiet grid, inset cards and a warm accent keep the menu distinct from F4.
 for(int y=0;y<height;y+=16)fill(0,y,width,1,0xff0d1821);for(int x=0;x<width;x+=16)fill(x,0,1,height,0xff0d1821);
 fill(16,12,3,33,gGold);guideText("TUIN ENGINE",28,12,gGold,true);guideText("FIELD GUIDE / F1: OPEN OR CLOSE",29,34,gMuted);
 guideButton(278,16,154,"EMERGENCY RESET",107,gRed);
 guideButton(442,16,182,guide.options?"READ THE GUIDE":"ALL OPTIONS",103,gGold);
 guideBox(12,56,158,288,gPanel);guideBox(178,56,450,288,gPanel);
 guideText(guide.options?"CATEGORIES":"CHAPTERS / SCROLL",22,62,gMuted);
 int count=guide.options?(int)guide.tabs.size():guidePageCount,visible=guide.options?14:8;
 guide.sideScroll=std::clamp(guide.sideScroll,0,std::max(0,count-visible));
 for(int i=0;i<visible&&i+guide.sideScroll<count;++i){int n=i+guide.sideScroll,y=78+i*18;bool selected=n==(guide.options?guide.category:guide.page);
  if(selected){guideBox(18,y,146,17,0xff2a3c45);fill(18,y+3,2,11,gGold);}
  std::string label=guide.options?guide.tabs[n].title:guidePages[n].title;
  guideText(guideClip(label,134),25,y+4,selected?gGold:gMuted);
 }
 if(guide.options)guideText("WHEEL TO SCROLL",20,332,gMuted);
 int total=guide.options?(int)guideOptionPages().size():guidePageCount,current=guide.options?guide.optionPage:guide.page;
 if(guide.options){auto pages=guideOptionPages();guideText(guideClip(guide.tabs[guide.category].title,420),190,64,gGold,true);
  if(!pages.empty())guideText(guideClip(pages[guide.optionPage].title,420),190,86,gMuted);
 }else{guideText(guideClip(guidePages[guide.page].title,420),190,65,gGold,true);int y=90;
  for(const char *paragraph:guidePages[guide.page].paragraphs){for(auto &line:guideWrap(paragraph,420)){guideText(line,190,y);y+=12;}y+=4;}
 }
 for(int i=0;i<(int)guide.controls.size();++i)guideOption(*guide.controls[i],i);
 if(!guide.options&&guideToolTab()&&guide.controls.size()<4)guideButton(184,guideControlY((int)guide.controls.size()),440,std::string("OPEN ")+guideToolTab()+" TOOLS IN F4 >",106,gTeal);
 if(guide.options){fill(190,264,426,1,gEdge);int selected=guide.focus>=0&&guide.focus<(int)guide.controls.size()?guide.focus:0;
  if(!guide.controls.empty()){Option &o=*guide.controls[selected];std::string tip=o.isEnabled(settings)?o.tip:"Unavailable with your current settings. "+std::string(o.tip);
   auto lines=guideWrap(tip,420);for(int i=0;i<std::min(4,(int)lines.size());++i)guideText(guideClip(lines[i],420),190,273+i*12,gMuted);
   guideText("CLICK HERE / H: FULL DESCRIPTION",190,327,gTeal);}
 }
 guideBox(16,351,608,20,guide.focus==104?0xff28404c:gPanel);
 guideText(std::string(settings.startupGuide?"[X]":"[ ]")+" SHOW THIS GUIDE ON STARTUP",24,356,gInk);guideText("CHANGES SAVE IMMEDIATELY",452,356,gTeal);
 guideText(std::to_string(current+1)+" / "+std::to_string(total),20,380,gGold);
 guideButton(184,374,92,"< PREV",100);guideButton(284,374,92,!guide.options&&guide.page+1==guidePageCount?"FINISH":"NEXT >",101);guideButton(468,374,156,"CONTINUE TO GAME",102,gGold);
 if(guide.details||guide.binding||guide.warning){
  fill(172,54,458,292,gBg);guideBox(180,60,444,280,gCard);fill(190,70,3,26,gGold);
  if(guide.warning==4||guide.warning==5){
   bool done=guide.warning==5;guideText(done?"DEFAULTS RESTORED":"EMERGENCY RESET",204,74,done?gTeal:gRed,true);
   guideText("Don't you worry,",312,112,gGold,true);guideText("I got ya covered.",312,133,gGold,true);
   int y=167;std::string message=done?"Reset complete. Destruction and sliding doors off. HUD choices, fullscreen, saves and recordings kept.":"Reset options with destruction and sliding doors off? Keep HUD choices, fullscreen, saves and recordings.";
   for(auto &line:guideWrap(message,292)){guideText(line,312,y);y+=14;}
   if(done){guideButton(222,240,268,"BACK TO THE GUIDE",-1,gTeal);guideText("ENTER / ESC: BACK",204,298,gMuted);}
   else{guideButton(222,240,122,"NO / CANCEL",-1);guideButton(360,240,130,"YES, RESET",-1,gRed);guideText("Y: RESET     N / ENTER / ESC: CANCEL",204,298,gMuted);}
  }else if(guide.warning){guideText(guide.warning==1?"HIGHLY EXPERIMENTAL":guide.warning==3?"EXPERIMENTAL SECRET WALLS":guide.warning==6?"DESTRUCTION 2.0":"HARDER MONSTER AI",204,74,gGold,true);
   std::string warning=guide.warning==6?"Experimental material damage, door fatigue and physical chunks. Can affect performance and progression. Wall/door breach switches and shields remain independent. Enable Destruction 2.0?":guide.warning==3?"Automatic secret-door detection can be wrong on custom maps. This experimental visual effect keeps the original door movement and collision. Enable heavy stone secret slabs?":guide.warning==1?"Outdoor wall finishing is visual only. It can cause incorrect walls, clipping and rendering glitches. Are you sure you want to enable it?":"This changes monster behaviour and can make combat very hard, especially with pistol starts. Enable this feature?";
   int y=118;for(auto &line:guideWrap(warning,390)){guideText(line,204,y);y+=16;}
   guideButton(222,240,122,"NO / CANCEL",-1);guideButton(360,240,130,"YES, ENABLE",-1,gRed);
   guideText("Y: ENABLE     N / ENTER / ESC: CANCEL",204,298,gMuted);
  }else if(guide.binding){guideText("CHOOSE A KEY",204,74,gGold,true);guideText("PRESS A KEY. ESC CANCELS; DELETE CLEARS.",204,124,gInk);
  }else if(!guide.controls.empty()){
   Option &o=*guide.controls[std::clamp(guide.focus,0,(int)guide.controls.size()-1)];guideText(guideClip(o.title,390),204,78,gGold);
   auto lines=guideWrap(o.tip,390);guide.detailScroll=std::clamp(guide.detailScroll,0,std::max(0,(int)lines.size()-12));
   for(int i=0;i<12&&i+guide.detailScroll<(int)lines.size();++i)guideText(lines[i+guide.detailScroll],204,108+i*16,gInk);
   guideButton(204,312,398,"BACK / ESC    WHEEL: SCROLL DESCRIPTION",-1,gTeal);
  }
 }
}
void guideStartup(){
 if(guide.startupChecked||!settings.accelerated)return;if(gamestate!=GS_LEVEL&&gamestate!=GS_DEMOSCREEN)return;
 guide.startupChecked=true;if(!settings.startupGuide||netgame||demoplayback||demorecording)return;
 if(M_CheckParm((char*)"-rendercheck")&&!M_CheckParm((char*)"-renderguide"))return;
#ifdef DOOM_TEST_DRIVER
 if(!getenv("DOOM_TEST_STARTUP_GUIDE")&&!M_CheckParm((char*)"-renderguide"))return;
#endif
 guideOpen();
}
void guideShutdown(){guideClose();if(guide.cursor)SDL_DestroyCursor(guide.cursor);guide.cursor=guide.previousCursor=nullptr;}

// Deterministic preview views for checking layout through the native renderer.
extern "C" void I_TestStartupGuidePreview(int mode){
 if(mode==1){guide.options=true;guide.category=1;guide.optionPage=0;guideRefresh();}
 else if(mode==2){guide.page=24;guideRefresh();guide.pending=guideFind("outdoor_wall_finish");guide.warning=1;}
 else if(mode==3){guide.page=12;guideRefresh();}
 else if(mode==4){guide.warning=4;guide.pending=nullptr;}
 else if(mode==5){guide.warning=5;guide.pending=nullptr;}
 else if(mode==6){guide.page=32;guideRefresh();}
 else if(mode==7){guide.page=32;guideRefresh();guide.pending=guideFind("destruction2");guide.warning=6;}
}
