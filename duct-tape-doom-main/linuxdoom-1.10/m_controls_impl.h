extern void M_SaveDefaults(void);
/* Keyboard bindings, drawn with the IWAD's original Doom HUD font. */
extern int key_up,key_down,key_left,key_right,key_strafeleft,key_straferight;
extern int key_fire,key_use,key_strafe,key_speed;
int (*M_ControlsExtraKey)(int,int);
static struct {const char *name;int *key;int extra;} control_bindings[]={
    {"FORWARD",&key_up},{"BACKWARD",&key_down},
    {"STRAFE LEFT",&key_strafeleft},{"STRAFE RIGHT",&key_straferight},
    {"TURN LEFT",&key_left},{"TURN RIGHT",&key_right},
    {"FIRE",&key_fire},{"USE / OPEN",&key_use},
    {"RUN",&key_speed},{"STRAFE MODIFIER",&key_strafe},
    {"FLASHLIGHT",&key_flashlight},{"TIME SLOW",&key_bullettime},
    {"REWIND",&key_rewind},{"WEAPON GESTURE",&key_gesture},
    {"WEAPON WHEEL",&key_wheel},{"FIELD PDA",&key_pda},
    {"AUTOMAP",&key_map},{"PAUSE",&key_pause},
    {"NEXT WEAPON",&key_nextweapon},{"PREVIOUS WEAPON",&key_prevweapon},
    {"FIST / CHAINSAW",&key_weapon[0]},{"PISTOL",&key_weapon[1]},
    {"SHOTGUN / SSG",&key_weapon[2]},{"CHAINGUN",&key_weapon[3]},
    {"ROCKET LAUNCHER",&key_weapon[4]},{"PLASMA RIFLE",&key_weapon[5]},
    {"BFG",&key_weapon[6]},{"CHAINSAW",&key_weapon[7]},
    {"LEAN LEFT",NULL,0},{"LEAN RIGHT",NULL,1},
    {"USE/OPEN 2 (UZ)",&key_use_alt},{"CHANGE HUD",&key_hud}
};
static int controls_selected,controls_waiting,controls_help;
static int controls_get(int i){return control_bindings[i].key?*control_bindings[i].key:M_ControlsExtraKey?M_ControlsExtraKey(control_bindings[i].extra,-1):0;}
static void controls_set(int i,int value){if(control_bindings[i].key)*control_bindings[i].key=value;else if(M_ControlsExtraKey)M_ControlsExtraKey(control_bindings[i].extra,value);}
int M_ControlKeyAssigned(int key){
    for(int i=0;i<(int)(sizeof(control_bindings)/sizeof(control_bindings[0]));++i)
        if(control_bindings[i].key&&key&&*control_bindings[i].key==key)return 1;
    return 0;
}
static const struct {char *action,*key;} control_shortcuts[]={
    {"STARTUP GUIDE","F1"},{"SAVE GAME","F2"},{"LOAD GAME","F3"},
    {"SETTINGS / SEARCH","F4"},{"CHEATS / TESTS","F5"},{"QUICKSAVE","F6"},
    {"CREDITS (MENU) / SCREENSHOT","F7"},{"PHOTO MODE","F8"},{"QUICKLOAD","F9"},
    {"QUIT PROMPT","F10"},{"FULLSCREEN","F11"},{"SPY (MULTIPLAYER)","F12"},
    {"CONSOLE","~"},{"MAIN MENU","ESC"},
    {"FIRE","MOUSE 1"},{"ALT / TRICKS","MOUSE 2"},{"CYCLE WEAPON","WHEEL"},
    {"WHEEL SELECT","MOVE MOUSE"},{"WHEEL CONFIRM","RELEASE KEY"},
    {"VIDEO SEEK","[ / ]"},{"VIDEO FULLSCREEN","TRIPLE USE"},
    {"MAP PAN","ARROWS"},{"MAP ZOOM","- / +"},{"MAP FIT","0"},
    {"MAP FOLLOW","F"},{"MAP GRID","G"},{"MAP MARK","M"},{"MAP CLEAR MARKS","C"},
    {"PHOTO TARGET","TAB"},{"PHOTO SELF","P"},{"PHOTO MOVE","MOUSE"},
    {"PHOTO ZOOM","WHEEL"},{"PHOTO STEP","[ / ]"},{"PHOTO AUTO STEP","T"},
    {"PHOTO LAYERS","1 - 5"},{"PHOTO SCOPE","6"},{"PHOTO FOCUS","D"},
    {"PHOTO STYLE","C"},{"PHOTO HELP","H"},{"PHOTO CAPTURE","F7"},
    {"TINY MODE JUMP","SPACE"},{"TINY MODE CROUCH","C"},{"CHAT (MULTIPLAYER)","T"}
};
/* Compose the entry from the same bevelled IWAD artwork as the main menu.
   Capital C followed by small capitals, like the stock Options entry. */
static void controls_main_label(int x,int y){
    static const struct {const char *lump;int first,last,top,width,small;} letters[]={
        {"M_SCRNSZ",15,28,4,17,0},{"M_OPTION",47,63,0,16,0},
        {"M_OPTION",63,78,0,15,0},{"M_OPTION",30,42,0,12,0},
        {"M_SCRNSZ",28,42,0,14,0},{"M_OPTION",47,63,0,16,0},
        {"M_LOADG",0,15,0,11,1},{"M_RDTHIS",99,113,0,14,0}
    };
    for(int i=0;i<8;++i){
        const byte *p=M_CacheMenuPatch((char*)letters[i].lump,PU_CACHE);
        int w=p[0]|p[1]<<8;byte pixels[32][32];byte solid[32][32];
        memset(solid,0,sizeof(solid));
        for(int col=letters[i].first;col<letters[i].last&&col<w;++col){
            const byte *o=p+8+col*4;unsigned off=(unsigned)o[0]|(unsigned)o[1]<<8|(unsigned)o[2]<<16|(unsigned)o[3]<<24;
            for(const byte *post=p+off;post[0]!=255;post+=post[1]+4)
                for(int row=0;row<post[1];++row){
                    int yy=post[0]+row;if(yy>=32)continue;
                    pixels[yy][col-letters[i].first]=post[3+row];solid[yy][col-letters[i].first]=1;
                }
        }
        int outTop=letters[i].small?4:0,outHeight=15-outTop;
        for(int dx=0;dx<letters[i].width;++dx)for(int dy=0;dy<outHeight;++dy){
            int sx=dx*(letters[i].last-letters[i].first)/letters[i].width;
            int sy=letters[i].top+dy*(15-letters[i].top)/outHeight;
            if(solid[sy][sx])arcade_box(x+dx,y+outTop+dy,1,1,pixels[sy][sx]);
        }
        x+=letters[i].width;
    }
}
static const char *controls_keyname(int key){
    static char name[2];
    switch(key){
    case 0:return "UNBOUND";case ' ':return "SPACE";
    case KEY_UPARROW:return "UP";case KEY_DOWNARROW:return "DOWN";
    case KEY_LEFTARROW:return "LEFT";case KEY_RIGHTARROW:return "RIGHT";
    case KEY_RSHIFT:return "SHIFT";case KEY_RCTRL:return "CTRL";case KEY_RALT:return "ALT";
    case KEY_ENTER:return "ENTER";case KEY_TAB:return "TAB";case KEY_PAUSE:return "PAUSE";
    default:if(key>=33&&key<=126){name[0]=(char)toupper(key);name[1]=0;return name;}return "KEY";
    }
}
static void Controls_Open(int choice){
    (void)choice;controls_open=1;controls_waiting=0;controls_help=0;controls_selected=0;
}
static void controls_draw(void){
    int count=controls_help?sizeof(control_shortcuts)/sizeof(control_shortcuts[0]):sizeof(control_bindings)/sizeof(control_bindings[0]);
    int first=controls_selected>=10?controls_selected-9:0;
    arcade_box(12,32,296,157,0);
    M_WriteText(108,37,controls_help?"SHORTCUTS":"CONTROLS");
    M_WriteText(25,51,controls_help?"FIXED / CONTEXTUAL SHORTCUTS":controls_waiting?"PRESS A KEY - ESC CANCELS":"ENTER TO REBIND - BACKSPACE CLEARS");
    for(int row=0;row<10&&first+row<count;++row){
        int i=first+row,y=69+row*10;
        if(i==controls_selected)M_WriteText(19,y,">");
        M_WriteText(30,y,controls_help?control_shortcuts[i].action:(char*)control_bindings[i].name);
        M_WriteText(210,y,controls_help?control_shortcuts[i].key:controls_waiting&&i==controls_selected?"?":(char*)controls_keyname(controls_get(i)));
    }
    M_WriteText(25,174,"UP/DOWN: SELECT   ESC: BACK");
    char page[64];snprintf(page,sizeof(page),"%d-%d OF %d   TAB: %s",first+1,first+10<count?first+10:count,count,controls_help?"BINDINGS":"SHORTCUTS");
    M_WriteText(25,183,page);
}
static int controls_input(event_t *ev){
    if(!controls_open)return 0;
    if(ev->type!=ev_keydown)return 1;
    int key=ev->data1,count=controls_help?sizeof(control_shortcuts)/sizeof(control_shortcuts[0]):sizeof(control_bindings)/sizeof(control_bindings[0]);
    if(controls_waiting){
        if(key==KEY_ESCAPE){controls_waiting=0;return 1;}
        /* Keep menu, console, HUD and function keys available. */
        if(!((key>='a'&&key<='z')||(key>='0'&&key<='9')||key==KEY_TAB||key==KEY_PAUSE||
             key==' '||key==KEY_RCTRL||key==KEY_RALT||key==KEY_RSHIFT||
             key==KEY_UPARROW||key==KEY_DOWNARROW||key==KEY_LEFTARROW||key==KEY_RIGHTARROW||
             key==','||key=='.'||key==KEY_MINUS||key==KEY_EQUALS)){
            S_StartSound(NULL,sfx_oof);return 1;
        }
        int old=controls_get(controls_selected);
        for(int i=0;i<count;++i)if(i!=controls_selected&&controls_get(i)==key)controls_set(i,old);
        controls_set(controls_selected,key);
        controls_waiting=0;M_SaveDefaults();
        S_StartSound(NULL,sfx_pistol);return 1;
    }
    if(key==KEY_ESCAPE){controls_open=0;return 1;}
    if(key==KEY_TAB||key==KEY_LEFTARROW||key==KEY_RIGHTARROW){controls_help=!controls_help;controls_selected=0;return 1;}
    if(key==KEY_UPARROW)controls_selected=(controls_selected+count-1)%count;
    else if(key==KEY_DOWNARROW)controls_selected=(controls_selected+1)%count;
    else if(key==KEY_ENTER&&!controls_help)controls_waiting=1;
    else if(key==KEY_BACKSPACE&&!controls_help){controls_set(controls_selected,0);M_SaveDefaults();}
    return 1;
}
