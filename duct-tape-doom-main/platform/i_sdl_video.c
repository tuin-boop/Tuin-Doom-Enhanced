extern int r_photoactive;
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "doomdef.h"
#include "doomstat.h"
#include "p_tiny.h"
#include "p_tick.h"
#include "r_state.h"
#include "p_rewind.h"
#include "time_controls.h"
#include "d_main.h"
#include "g_game.h"
#include "d_event.h"
#include "i_system.h"
#include "i_video.h"
#include "m_argv.h"
#include "v_video.h"
#include "game_profile.h"
#include <SDL3/SDL.h>
#include "../assets/branding/app_icon.h"
#if defined(_WIN32) && !defined(DOOM_TEST_DRIVER)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#ifdef DOOM_RENDER3D
#include "i_render3d.h"
extern int I_VideoUseTap(uint64_t milliseconds);
extern int I_VideoFullscreen(void);
extern int I_VideoSeekHotkey(int direction);
extern int I_VideoWallScroll(float steps);
extern void I_VideoResetUseTaps(void);
extern int key_use,key_fire;
extern int I_GraffitiEquipped(void);
extern void I_GraffitiFire(int,int),I_GraffitiRelease(void),I_GraffitiPutAway(void);
static boolean videoUsePadConsumed;
static boolean accel;
static boolean guideKeyHeld;
static time_key_t flashlightKey;
static unsigned flashlightKeyLevel;
static void flashlightKeyAction(int action){
    if(action==TIME_KEY_TAP)I_Render3DToggleFlashlight();
    else if(action==TIME_KEY_HOLD)I_Render3DToggleHeadlamp();
}
static int timeKeyAllowed(int focused) {
    return focused&&gamestate==GS_LEVEL&&!menuactive&&!automapactive&&!paused&&!r_photoactive&&
        !I_PdaOpen()&&!I_Render3DSettingsOpen()&&!I_Render3DWheelOpen();
}
#endif

static SDL_Window *window;

static SDL_Renderer *renderer;
static SDL_Texture *texture;
static uint32_t palette[256], pixels[SCREENWIDTH * SCREENHEIGHT];
static int buttons, keys[SDL_SCANCODE_COUNT];
static boolean captured;
#ifdef DOOM_TEST_DRIVER
static boolean guideTestKeyboardActive;
static int guideTestKeyboardEvent(const SDL_Event *event){
    return guideTestKeyboardActive&&(event->type==SDL_EVENT_KEY_DOWN||event->type==SDL_EVENT_KEY_UP)&&
        event->key.which==0x47554944u&&event->key.windowID==SDL_GetWindowID(window);
}
void I_TestGuideKeyInput(int scan,int down,int repeat){
    SDL_Event event={0};event.type=down?SDL_EVENT_KEY_DOWN:SDL_EVENT_KEY_UP;
    event.key.windowID=SDL_GetWindowID(window);event.key.which=0x47554944u;
    event.key.scancode=(SDL_Scancode)scan;event.key.key=SDL_GetKeyFromScancode((SDL_Scancode)scan,0,true);
    event.key.down=down!=0;event.key.repeat=repeat!=0;
    guideTestKeyboardActive=true;SDL_PushEvent(&event);I_StartTic();guideTestKeyboardActive=false;
}
#ifdef DOOM_RENDER3D
void I_TestFlashlightHold(void){
    flashlightKeyAction(TimeKeyPoll(&flashlightKey,flashlightKey.pressed+TIME_KEY_HOLD_MS,1));
}
#endif
void I_TestGuideTextInput(const char *text){
    SDL_Event event={0};event.type=SDL_EVENT_TEXT_INPUT;event.text.windowID=SDL_GetWindowID(window);event.text.text=text;
    SDL_PushEvent(&event);I_StartTic();
}
#endif
extern boolean menuactive;
// Melt the picker directly into the first live title instead of previewing it twice.
static Uint32 *pickerPage;
static Uint64 pickerStart;
static int pickerDelay[SCREENWIDTH/2];
void I_AdoptPickerWindow(SDL_Window *picker,Uint32 *page){
    window=picker;pickerPage=page;pickerStart=0;
    pickerDelay[0]=SDL_rand(14);
    for(int i=1;i<SCREENWIDTH/2;i++){
        int delay=pickerDelay[i-1]+SDL_rand(3)-1;
        pickerDelay[i]=SDL_clamp(delay,0,15);
    }
}
static void meltPicker(Uint32 *frame){
    Uint64 now=SDL_GetTicks();
    if(!pickerStart)pickerStart=now;
#ifdef DOOM_TEST_REAL_STARTUP
    // Hidden title runs have no swapchain frame pacing.
    if(SDL_getenv("TUIN_TEST_TITLE"))SDL_Delay(16);
#endif
    int tick=(int)((now-pickerStart)*35/1000);
    if(gamestate!=GS_DEMOSCREEN||menuactive||tick>=39){
        SDL_free(pickerPage);pickerPage=NULL;
#ifdef DOOM_TEST_REAL_STARTUP
        if(SDL_getenv("TUIN_TEST_TITLE")&&tick>=39){
            fprintf(stderr,"PASS picker melted directly into engine title\n");
            I_Quit();
        }
#endif
        return;
    }
    for(int x=0;x<SCREENWIDTH;x++){
        int t=tick-pickerDelay[x/2];
        int drop=t<=0?0:t<5?(1<<t)-1:16+(t-5)*10;
        for(int y=drop;y<SCREENHEIGHT;y++)
            frame[y*SCREENWIDTH+x]=pickerPage[(y-drop)*SCREENWIDTH+x];
    }
}
extern boolean paused;
static SDL_Gamepad *gamepad;
static uint64_t controllerLastInput,controllerLastSample;
static uint64_t controllerRescanAt;
static uint64_t lastF4Input;
static boolean gamepadButtonDown[SDL_GAMEPAD_BUTTON_COUNT];
#ifdef DOOM_TEST_DRIVER
static boolean controllerTestSampling;
#endif

static int translate(SDL_Scancode key);
static void post(evtype_t type,int a,int b,int c);

#ifdef DOOM_RENDER3D
/* SDL and the Windows physical-key fallback share one latch: a held key or
 * a delayed SDL event must never toggle the guide twice. */
static void guideKeySample(int down) {
    if(down&&!guideKeyHeld){
        controllerLastInput=0;G_SetControllerActive(false);
        if(I_PdaOpen())I_PdaKey(SDL_SCANCODE_ESCAPE);
        if(r_photoactive)I_PhotoKey(SDL_SCANCODE_ESCAPE);
        I_Render3DWheelKey(-1);
        for(int i=0;i<SDL_SCANCODE_COUNT;++i)if(keys[i]){post(ev_keyup,keys[i],0,0);keys[i]=0;}
        buttons=0;post(ev_mouse,0,0,0);
        I_Render3DSettingsKey(SDL_SCANCODE_F1,0);
        fprintf(stderr,"F1 guide: toggled via focused keyboard input.\n");
    }
    guideKeyHeld=down!=0;
}
#ifdef DOOM_TEST_DRIVER
void I_TestGuidePhysicalInput(int down){guideKeySample(down);}
#endif
#endif

static int controllerAxis(SDL_GamepadAxis axis)
{
    int value=gamepad?SDL_GetGamepadAxis(gamepad,axis):0;
    int magnitude=value<0?-value:value;
    const int deadzone=5200;
    if(magnitude<=deadzone)return 0;
    int scaled=(magnitude-deadzone)*127/(32767-deadzone);
    return value<0?-scaled:scaled;
}

static void openGamepad(SDL_JoystickID id)
{
    if(gamepad||!SDL_IsGamepad(id))return;
    gamepad=SDL_OpenGamepad(id);
    if(gamepad){fprintf(stderr,"Controller connected: %s (id %d).\n",SDL_GetGamepadName(gamepad)?SDL_GetGamepadName(gamepad):"Xbox-compatible gamepad",(int)id);fflush(stderr);}
    controllerLastInput=controllerLastSample=0;
    G_SetControllerActive(false);
}

static void controllerKey(SDL_Scancode scan,boolean down)
{
#ifdef DOOM_RENDER3D
    if(accel&&I_Render3DSettingsOpen()) {if(down)I_Render3DSettingsKey(scan,0);return;}
    if(accel&&scan==SDL_SCANCODE_P) {if(down)I_PdaToggle();return;}
    if(accel&&I_PdaOpen()) {if(down)I_PdaKey(scan);return;}
    if(accel&&scan==SDL_SCANCODE_Q) {I_Render3DWheelKey(down);return;}
    if(accel&&scan==SDL_SCANCODE_F) {if(down)I_Render3DToggleFlashlight();return;}
#endif
    int key=scan==SDL_SCANCODE_TAB?key_map:translate(scan);
    if(key)post(down?ev_keydown:ev_keyup,key,0,0);
}

static int controllerBinding(int action,int fallback)
{
#ifdef DOOM_RENDER3D
    if(accel)return I_Render3DControllerBinding(action);
#endif
    return fallback;
}

static boolean controllerActionDown(int action,int fallback)
{
    int binding=controllerBinding(action,fallback);
    if(!gamepad)return false;
    if(action==0&&binding<0)
        return SDL_GetGamepadAxis(gamepad,SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)>8000;
    if(action==7&&binding==-1)
        return SDL_GetGamepadAxis(gamepad,SDL_GAMEPAD_AXIS_LEFT_TRIGGER)>8000;
    if(action!=7&&binding>=0&&binding==controllerBinding(7,-2))return false;
    if(action!=8&&binding>=0&&binding==controllerBinding(8,-2))return false;
    return binding>=0&&binding<SDL_GAMEPAD_BUTTON_COUNT&&
           SDL_GetGamepadButton(gamepad,(SDL_GamepadButton)binding);
}

static void controllerButton(const SDL_GamepadButtonEvent *event,boolean down)
{
    if(!gamepad||event->which!=SDL_GetGamepadID(gamepad))return;
    if(event->button<SDL_GAMEPAD_BUTTON_COUNT)gamepadButtonDown[event->button]=down;
    SDL_Scancode scan=SDL_SCANCODE_UNKNOWN;
    switch(event->button) {
        case SDL_GAMEPAD_BUTTON_DPAD_UP: scan=SDL_SCANCODE_UP;break;
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN: scan=SDL_SCANCODE_DOWN;break;
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT: scan=SDL_SCANCODE_LEFT;break;
        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: scan=SDL_SCANCODE_RIGHT;break;
        case SDL_GAMEPAD_BUTTON_SOUTH:
#ifdef DOOM_RENDER3D
            if((accel&&(I_Render3DSettingsOpen()||I_PdaOpen()))||menuactive)scan=SDL_SCANCODE_RETURN;
#else
            if(menuactive)scan=SDL_SCANCODE_RETURN;
#endif
            break;
        case SDL_GAMEPAD_BUTTON_START: scan=SDL_SCANCODE_ESCAPE;break;
        default: break;
    }
    if(scan!=SDL_SCANCODE_UNKNOWN)controllerKey(scan,down);
#ifdef DOOM_RENDER3D
    if(!down&&event->button==controllerBinding(1,SDL_GAMEPAD_BUTTON_SOUTH))videoUsePadConsumed=false;
#endif
    if(menuactive||gamestate!=GS_LEVEL||paused)return;
#ifdef DOOM_RENDER3D
    if(accel&&I_Render3DSettingsOpen())return;
    /* A remapped gesture owns its button; it must not also open another
       tool or run the fixed LB/RB weapon-cycle shortcut. LT is the default. */
    if(accel&&(event->button==controllerBinding(7,-2)||event->button==controllerBinding(8,-2)))return;
    if(accel&&!P_TinyFlying()&&!I_PdaOpen()&&!I_Render3DWheelOpen()&&!r_photoactive&&event->button==controllerBinding(1,SDL_GAMEPAD_BUTTON_SOUTH)){
        if(!down)videoUsePadConsumed=false;
        else {int wasFullscreen=I_VideoFullscreen();int changed=I_VideoUseTap(SDL_GetTicks());if(wasFullscreen||changed)videoUsePadConsumed=true;}
    }
#endif
    if(event->button==controllerBinding(3,SDL_GAMEPAD_BUTTON_NORTH))controllerKey(SDL_SCANCODE_Q,down);
    if(event->button==controllerBinding(4,SDL_GAMEPAD_BUTTON_BACK))controllerKey(SDL_SCANCODE_P,down);
    if(event->button==controllerBinding(5,SDL_GAMEPAD_BUTTON_WEST))controllerKey(SDL_SCANCODE_TAB,down);
    if(event->button==controllerBinding(6,SDL_GAMEPAD_BUTTON_LEFT_STICK))controllerKey(SDL_SCANCODE_F,down);
#ifdef DOOM_RENDER3D
    if(accel&&down&&gamestate==GS_LEVEL&&!menuactive&&!paused&&
       (event->button==SDL_GAMEPAD_BUTTON_LEFT_SHOULDER||event->button==SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER))
        I_Render3DWheelCycle(event->button==SDL_GAMEPAD_BUTTON_LEFT_SHOULDER?-1:1);
#endif
}

static void releaseGamepadButtons(void)
{
    G_SetControllerGesture(false);
    G_SetControllerAltGesture(false);
#ifdef DOOM_RENDER3D
    videoUsePadConsumed=false;
#endif
    if(!gamepad)return;
    SDL_JoystickID id=SDL_GetGamepadID(gamepad);
    for(int button=0;button<SDL_GAMEPAD_BUTTON_COUNT;++button)if(gamepadButtonDown[button]) {
        SDL_GamepadButtonEvent release={0};release.which=id;release.button=(Uint8)button;
        controllerButton(&release,false);
    }
    memset(gamepadButtonDown,0,sizeof(gamepadButtonDown));
}

static void sampleGamepad(boolean focused)
{
#ifdef DOOM_TEST_DRIVER
    if(!controllerTestSampling)return;
#endif
    uint64_t now=SDL_GetTicksNS();
    if(gamepad&&!SDL_GamepadConnected(gamepad)) {
        fprintf(stderr,"Controller handle disconnected; clearing input and reconnecting.\n");fflush(stderr);
        releaseGamepadButtons();SDL_CloseGamepad(gamepad);gamepad=NULL;
        G_SetControllerAxes(0,0,0);G_SetControllerActive(false);controllerLastInput=0;
    }
    /* Some Bluetooth and power-saving adapters miss their removal/add events
     * while the app is suspended. Periodically rescan only while no pad is open. */
    if(!gamepad&&now>=controllerRescanAt) {
        controllerRescanAt=now+1000000000ULL;
        int count=0;SDL_JoystickID *ids=SDL_GetGamepads(&count);
        if(ids){for(int i=0;i<count&&!gamepad;++i)openGamepad(ids[i]);SDL_free(ids);}
    }
    float seconds=controllerLastSample?(float)((now-controllerLastSample)/1e9):1.0f/60.0f;
    if(seconds>0.05f)seconds=0.05f;
    controllerLastSample=now;
    if(!gamepad||!focused) {
        P_TinyPad(0,0,0);
#ifdef DOOM_RENDER3D
        if(accel)I_GraffitiFire(4,0);
#endif
        if(gamepad)post(ev_joystick,0,0,0);
        G_SetControllerAxes(0,0,0);G_SetControllerActive(false);controllerLastInput=0;return;
    }
    boolean inGame=gamestate==GS_LEVEL&&!menuactive&&!paused;
#ifdef DOOM_RENDER3D
    boolean wheelOpen=accel&&I_Render3DWheelOpen();
    if(accel&&(I_PdaOpen()||I_Render3DSettingsOpen()))inGame=false;
#else
    boolean wheelOpen=false;
#endif
    int moveX=inGame&&!wheelOpen?controllerAxis(SDL_GAMEPAD_AXIS_LEFTX):0;
    int moveY=inGame&&!wheelOpen?controllerAxis(SDL_GAMEPAD_AXIS_LEFTY):0;
    int turnX=inGame&&!wheelOpen?controllerAxis(SDL_GAMEPAD_AXIS_RIGHTX):0;
    float lookX=(inGame||wheelOpen)?controllerAxis(SDL_GAMEPAD_AXIS_RIGHTX)/127.0f:0;
    float lookY=(inGame||wheelOpen)?controllerAxis(SDL_GAMEPAD_AXIS_RIGHTY)/127.0f:0;
    int fire=0,use=0,speed=0;
    int gesture=0,altGesture=0;
    if(inGame&&!wheelOpen) {
        fire=controllerActionDown(0,-1)?1:0;
        speed=controllerActionDown(2,SDL_GAMEPAD_BUTTON_EAST)?4:0;
        use=controllerActionDown(1,SDL_GAMEPAD_BUTTON_SOUTH)?8:0;
#ifdef DOOM_RENDER3D
        if(accel&&!r_photoactive){gesture=controllerActionDown(7,-1);altGesture=controllerActionDown(8,-2);}
        if(accel&&(I_VideoFullscreen()||videoUsePadConsumed))use=0;
#endif
    }
#ifdef DOOM_RENDER3D
    if(accel)I_GraffitiFire(4,inGame&&!wheelOpen&&fire);
    if(accel&&I_GraffitiEquipped())fire=0;
#endif
    P_TinyPad(inGame&&!wheelOpen&&SDL_GetGamepadButton(gamepad,SDL_GAMEPAD_BUTTON_SOUTH),inGame&&!wheelOpen&&SDL_GetGamepadButton(gamepad,SDL_GAMEPAD_BUTTON_EAST),inGame&&!wheelOpen&&SDL_GetGamepadButton(gamepad,SDL_GAMEPAD_BUTTON_LEFT_STICK));
    if(P_TinyFlying()){use=0;speed=0;}
    // Tally confirmation is the physical A/South button, independent of
    // gameplay action remaps. WI's Use-edge latch requires release to advance again.
    if(gamestate==GS_INTERMISSION&&!menuactive&&!paused){
        extern int joybuse;
        use=joybuse>=0&&joybuse<4&&SDL_GetGamepadButton(gamepad,SDL_GAMEPAD_BUTTON_SOUTH)?(1<<joybuse):0;
    }
    float sensitivity=1.0f;
#ifdef DOOM_RENDER3D
    if(accel)sensitivity=I_Render3DControllerSensitivity();
#endif
    turnX=(int)(turnX*sensitivity);
    if(turnX>254)turnX=254;else if(turnX< -254)turnX= -254;
    G_SetControllerAxes(inGame&&!wheelOpen?moveX:0,inGame&&!wheelOpen?moveY:0,turnX);
    G_SetControllerGesture(gesture!=0);
    G_SetControllerAltGesture(altGesture!=0);
    post(ev_joystick,fire|speed|use,0,0);
    if(inGame&&!wheelOpen&&(moveX||moveY||lookX||lookY||fire||speed||use||gesture||altGesture))controllerLastInput=now;
    G_SetControllerActive(inGame&&!wheelOpen&&controllerLastInput&&now-controllerLastInput<2500000000ULL);
#ifdef DOOM_RENDER3D
    if(wheelOpen) {
        float leftX=controllerAxis(SDL_GAMEPAD_AXIS_LEFTX)/127.0f;
        float leftY=controllerAxis(SDL_GAMEPAD_AXIS_LEFTY)/127.0f;
        if(leftX*leftX+leftY*leftY>=lookX*lookX+lookY*lookY)
            I_Render3DWheelStick(leftX,leftY);
        else I_Render3DWheelStick(lookX,lookY);
    }
    else if(inGame) {
        I_Render3DLook(lookY*320.0f*seconds*sensitivity);
    }
#else
    (void)lookX;(void)lookY;
#endif
}

#if defined(DOOM_TEST_DRIVER) && defined(DOOM_RENDER3D)
void I_TestControllerGestureInput(void){
    extern void I_TestControllerGestureBinding(int);
    extern void I_TestControllerAltGestureBinding(int);
    extern void G_BuildTiccmd(ticcmd_t*);
    extern int p_runaux;
    extern boolean gamekeydown[];
    SDL_Gamepad *saved=gamepad;
    /* Keep smoke tests isolated from physical adapters and their drivers. */
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI,"0");SDL_SetHint(SDL_HINT_JOYSTICK_RAWINPUT,"0");
    SDL_SetHint(SDL_HINT_JOYSTICK_WGI,"0");SDL_SetHint(SDL_HINT_JOYSTICK_DIRECTINPUT,"0");
    SDL_SetHint(SDL_HINT_JOYSTICK_GAMEINPUT,"0");SDL_SetHint(SDL_HINT_XINPUT_ENABLED,"0");
    if(!SDL_InitSubSystem(SDL_INIT_GAMEPAD))I_Error("Cannot initialize virtual controller test: %s",SDL_GetError());
    SDL_VirtualJoystickDesc desc;SDL_INIT_INTERFACE(&desc);
    desc.type=SDL_JOYSTICK_TYPE_GAMEPAD;desc.naxes=SDL_GAMEPAD_AXIS_COUNT;desc.nbuttons=SDL_GAMEPAD_BUTTON_COUNT;
    desc.axis_mask=(1u<<SDL_GAMEPAD_AXIS_COUNT)-1;desc.button_mask=(1u<<SDL_GAMEPAD_BUTTON_COUNT)-1;
    desc.name="Tuin virtual Xbox gesture test";
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"1");
    SDL_JoystickID id=SDL_AttachVirtualJoystick(&desc);
    gamepad=id?SDL_OpenGamepad(id):NULL;
    if(!gamepad)I_Error("Cannot open virtual controller: %s",SDL_GetError());
    SDL_Joystick *joystick=SDL_GetGamepadJoystick(gamepad);
    controllerTestSampling=true;accel=true;
    I_TestControllerAltGestureBinding(-2);
    I_TestControllerGestureBinding(-1);
    SDL_SetJoystickVirtualAxis(joystick,SDL_GAMEPAD_AXIS_LEFT_TRIGGER,32767);
    SDL_SetJoystickVirtualAxis(joystick,SDL_GAMEPAD_AXIS_RIGHT_TRIGGER,-32768);SDL_UpdateJoysticks();
    sampleGamepad(true);ticcmd_t command={0};G_BuildTiccmd(&command);
    if(!(p_runaux&2)||controllerActionDown(0,-1))I_Error("LT gesture: aux=%d LT=%d RT=%d binding=%d menu=%d paused=%d",p_runaux,SDL_GetGamepadAxis(gamepad,SDL_GAMEPAD_AXIS_LEFT_TRIGGER),SDL_GetGamepadAxis(gamepad,SDL_GAMEPAD_AXIS_RIGHT_TRIGGER),controllerBinding(7,-2),menuactive,paused);
    SDL_SetJoystickVirtualAxis(joystick,SDL_GAMEPAD_AXIS_RIGHT_TRIGGER,32767);SDL_UpdateJoysticks();
    sampleGamepad(true);G_BuildTiccmd(&command);
    if(!(p_runaux&2)||!controllerActionDown(0,-1))I_Error("LT gestures blocked independent RT fire input");
    SDL_SetJoystickVirtualAxis(joystick,SDL_GAMEPAD_AXIS_RIGHT_TRIGGER,-32768);SDL_UpdateJoysticks();
    sampleGamepad(false);G_BuildTiccmd(&command);
    if(p_runaux&2)I_Error("Controller gesture remained stuck after focus loss");
    sampleGamepad(true);gamekeydown['r']=true;
    SDL_SetJoystickVirtualAxis(joystick,SDL_GAMEPAD_AXIS_LEFT_TRIGGER,-32768);SDL_UpdateJoysticks();
    sampleGamepad(true);G_BuildTiccmd(&command);
    if(!(p_runaux&2))I_Error("Releasing LT cleared the physical keyboard R key");
    gamekeydown['r']=false;G_BuildTiccmd(&command);
    if(p_runaux&2)I_Error("Controller R input did not release");
    SDL_GamepadButtonEvent button={0};button.which=id;button.button=SDL_GAMEPAD_BUTTON_LEFT_SHOULDER;
    players[consoleplayer].readyweapon=wp_pistol;players[consoleplayer].pendingweapon=wp_nochange;
    controllerButton(&button,true);controllerButton(&button,false);
    if(players[consoleplayer].pendingweapon==wp_nochange)I_Error("Default LT binding broke LB weapon cycling");
    players[consoleplayer].pendingweapon=wp_nochange;
    I_TestControllerGestureBinding(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
    SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,true);SDL_UpdateJoysticks();
    controllerButton(&button,true);sampleGamepad(true);G_BuildTiccmd(&command);
    if(!(p_runaux&2)||players[consoleplayer].pendingweapon!=wp_nochange)I_Error("Remapped LB gesture also switched weapons");
    I_TestControllerGestureBinding(-2);sampleGamepad(true);G_BuildTiccmd(&command);
    if(p_runaux&2)I_Error("Disabled controller gestures still activated");
    I_TestControllerGestureBinding(-1);
    SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,false);
    SDL_SetJoystickVirtualAxis(joystick,SDL_GAMEPAD_AXIS_LEFT_TRIGGER,32767);SDL_UpdateJoysticks();
    event_t use={ev_joystick,8,0,0};G_Responder(&use);
    sampleGamepad(true);G_BuildTiccmd(&command);
    if((p_runaux&6)!=6)I_Error("Controller Use+LT did not reach heavy-weapon inspection");
    use.data1=0;G_Responder(&use);releaseGamepadButtons();G_BuildTiccmd(&command);
    if(p_runaux&2)I_Error("Controller gesture survived disconnect cleanup");
    I_TestControllerAltGestureBinding(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
    SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,true);SDL_UpdateJoysticks();
    players[consoleplayer].pendingweapon=wp_nochange;
    controllerButton(&button,true);sampleGamepad(true);G_BuildTiccmd(&command);
    if((p_runaux&3)!=3||players[consoleplayer].pendingweapon!=wp_nochange)I_Error("LB alternate gesture did not combine with LT or switched weapons");
    sampleGamepad(false);G_BuildTiccmd(&command);
    if(p_runaux&3)I_Error("Alternate gesture remained stuck after focus loss");
    sampleGamepad(true);I_TestControllerAltGestureBinding(-2);sampleGamepad(true);G_BuildTiccmd(&command);
    if(p_runaux&1)I_Error("Disabled alternate gesture still activated");
    // Drive the real intermission with a virtual A button, not a keyboard surrogate.
    extern void WI_Start(wbstartstruct_t*),WI_Ticker(void),D_ProcessEvents(void);
    int oldState=gamestate,oldAction=gameaction;boolean oldMenu=menuactive,oldPause=paused;
    wbstartstruct_t tally={0};tally.epsd=gameepisode-1;tally.last=0;tally.next=1;tally.pnum=consoleplayer;
    tally.maxkills=tally.maxitems=tally.maxsecret=1;tally.plyr[consoleplayer].in=true;tally.plyr[consoleplayer].skills=1;tally.plyr[consoleplayer].stime=10*TICRATE;
    gamestate=GS_INTERMISSION;gameaction=ga_nothing;menuactive=paused=false;
    players[consoleplayer].usedown=players[consoleplayer].attackdown=false;WI_Start(&tally);
    SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_SOUTH,true);SDL_UpdateJoysticks();
    sampleGamepad(true);D_ProcessEvents();G_BuildTiccmd(&command);players[consoleplayer].cmd=command;
    if(!(command.buttons&BT_USE))I_Error("Controller A did not reach tally Use input");WI_Ticker();
    for(int tick=0;tick<6*TICRATE;++tick)WI_Ticker();
    if(gameaction!=ga_nothing)I_Error("Holding A skipped multiple tally stages");
    for(int press=0;press<2;++press){
        SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_SOUTH,false);SDL_UpdateJoysticks();sampleGamepad(true);D_ProcessEvents();G_BuildTiccmd(&command);players[consoleplayer].cmd=command;
        if(command.buttons&BT_USE)I_Error("Tally A input remained stuck after release");WI_Ticker();
        SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_SOUTH,true);SDL_UpdateJoysticks();sampleGamepad(true);D_ProcessEvents();G_BuildTiccmd(&command);players[consoleplayer].cmd=command;WI_Ticker();
    }
    for(int tick=0;tick<12;++tick)WI_Ticker();if(gameaction!=ga_worlddone)I_Error("Controller A did not advance through tally");
    sampleGamepad(false);D_ProcessEvents();G_BuildTiccmd(&command);if(command.buttons&BT_USE)I_Error("Focus loss left tally A held");
    SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_SOUTH,false);SDL_UpdateJoysticks();
    gameaction=ga_nothing;WI_Start(&tally);
    for(int press=0;press<3 && gameaction==ga_nothing;++press){
        post(ev_mouse,1,0,0);post(ev_mouse,0,0,0);
        sampleGamepad(true);D_ProcessEvents();G_BuildTiccmd(&command);players[consoleplayer].cmd=command;
        if(!(command.buttons&BT_ATTACK))I_Error("Short mouse click lost with gamepad attached");
        WI_Ticker();
        G_BuildTiccmd(&command);players[consoleplayer].cmd=command;
        if(command.buttons&BT_ATTACK)I_Error("Tally mouse click stuck");
        WI_Ticker();
    }
    for(int tick=0;tick<12;++tick)WI_Ticker();
    if(gameaction!=ga_worlddone)I_Error("Mouse did not advance tally with controller attached");
    gamestate=oldState;gameaction=oldAction;menuactive=oldMenu;paused=oldPause;
    SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_SOUTH,false);SDL_UpdateJoysticks();
    puts("PASS controller tally: real A/South input, count completion, release-between-presses, next-stage advance and focus cleanup");
    SDL_CloseGamepad(gamepad);SDL_DetachVirtualJoystick(id);gamepad=saved;controllerTestSampling=false;
    G_SetControllerActive(false);G_SetControllerAxes(0,0,0);
}
#endif
static int translate(SDL_Scancode key)
{
    switch (key)
    {
        case SDL_SCANCODE_LEFT: return KEY_LEFTARROW;
        case SDL_SCANCODE_RIGHT: return KEY_RIGHTARROW;
        case SDL_SCANCODE_UP: return KEY_UPARROW;
        case SDL_SCANCODE_DOWN: return KEY_DOWNARROW;
        case SDL_SCANCODE_ESCAPE: return KEY_ESCAPE;
        case SDL_SCANCODE_RETURN: return KEY_ENTER;
        case SDL_SCANCODE_TAB: return KEY_TAB;
        case SDL_SCANCODE_BACKSPACE: return KEY_BACKSPACE;
        case SDL_SCANCODE_DELETE: return KEY_BACKSPACE;
        case SDL_SCANCODE_PAUSE: return KEY_PAUSE;
        case SDL_SCANCODE_LSHIFT: case SDL_SCANCODE_RSHIFT: return KEY_RSHIFT;
        case SDL_SCANCODE_LCTRL: case SDL_SCANCODE_RCTRL: return KEY_RCTRL;
        case SDL_SCANCODE_LALT: case SDL_SCANCODE_RALT: return KEY_RALT;
        case SDL_SCANCODE_EQUALS: case SDL_SCANCODE_KP_PLUS: return KEY_EQUALS;
        case SDL_SCANCODE_MINUS: case SDL_SCANCODE_KP_MINUS: return KEY_MINUS;
        case SDL_SCANCODE_SPACE: return ' ';
        default:
            if (key >= SDL_SCANCODE_A && key <= SDL_SCANCODE_Z)
                return 'a' + key - SDL_SCANCODE_A;
            if (key >= SDL_SCANCODE_1 && key <= SDL_SCANCODE_9)
                return '1' + key - SDL_SCANCODE_1;
            if (key == SDL_SCANCODE_0) return '0';
            if (key >= SDL_SCANCODE_F1 && key <= SDL_SCANCODE_F10)
                return KEY_F1 + key - SDL_SCANCODE_F1;
            if (key == SDL_SCANCODE_F11) return KEY_F11;
            if (key == SDL_SCANCODE_F12) return KEY_F12;
            if (key == SDL_SCANCODE_COMMA) return ',';
            if (key == SDL_SCANCODE_PERIOD) return '.';
            if (key == SDL_SCANCODE_LEFTBRACKET) return '[';
            if (key == SDL_SCANCODE_RIGHTBRACKET) return ']';
            return 0;
    }
}

int I_KeyboardScanKey(int scan){return translate((SDL_Scancode)scan);}
int I_KeyboardKeyScan(int key){if(!key)return 0;for(int s=1;s<SDL_SCANCODE_COUNT;++s)if(translate((SDL_Scancode)s)==key)return s;return 0;}

static void post(evtype_t type, int a, int b, int c)
{
    event_t event = { type, a, b, c };
    D_PostEvent(&event);
}

static void capture_mouse(boolean value)
{
    if (value != captured)
    {
        SDL_SetWindowRelativeMouseMode(window, value);
        captured = value;
    }
}

void I_InitGraphics(void)
{
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO))
        I_Error("Could not initialize graphics: %s", SDL_GetError());
    boolean safeMode=M_CheckParm("-safemode")!=0;
    int width = safeMode?960:1280, height = safeMode?600:800;
    int arg = M_CheckParm("-width");
    if (arg && arg + 1 < myargc) width = atoi(myargv[arg + 1]);
    arg = M_CheckParm("-height");
    if (arg && arg + 1 < myargc) height = atoi(myargv[arg + 1]);
    if (width < 320 || width > 8192 || height < 240 || height > 8192)
        I_Error("Window dimensions must be between 320x240 and 8192x8192");
    boolean startFullscreen=!safeMode&&M_CheckParm("-fullscreen")!=0;
    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if(startFullscreen)flags|=SDL_WINDOW_FULLSCREEN;
    // Render checks draw off screen: no window comes up over the user's work
    if (M_CheckParm("-rendercheck")) flags |= SDL_WINDOW_HIDDEN;
    char title[128];
    snprintf(title, sizeof(title), "%s%s - Esc: menu | F11: fullscreen", Game_Title(), safeMode?" - Safe Mode":"");
    if(window)SDL_SetWindowTitle(window,title);
    else window = SDL_CreateWindow(title, width, height, flags);
    if (!window)
        I_Error("Could not open the game window: %s", SDL_GetError());
    SDL_Surface *appIcon=SDL_LoadPNG_IO(SDL_IOFromConstMem(tuin_app_icon_png,sizeof(tuin_app_icon_png)),true);
    if(appIcon){SDL_SetWindowIcon(window,appIcon);SDL_DestroySurface(appIcon);}
    if(!startFullscreen)SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    uint64_t controllerInitStart=SDL_GetTicksNS();
    fprintf(stderr,"Startup: initializing controllers.\n");fflush(stderr);
    /* Synthetic smoke inputs must not enumerate or open the user's devices. */
#ifndef DOOM_TEST_DRIVER
    if(SDL_InitSubSystem(SDL_INIT_GAMEPAD)) {
        int count=0;SDL_JoystickID *ids=SDL_GetGamepads(&count);
        if(ids){for(int i=0;i<count&&!gamepad;++i)openGamepad(ids[i]);SDL_free(ids);}
    }
#endif
    SDL_SetWindowMinimumSize(window, 320, 240);
    fprintf(stderr,"Startup: controller initialization took %.1f ms.\n",(SDL_GetTicksNS()-controllerInitStart)/1e6);fflush(stderr);
#ifdef DOOM_RENDER3D
    // Safe Mode must bypass device creation, including the GPU-backed classic view.
    accel = !safeMode && I_Render3DInit(window);
    {extern int lan_styled;lan_styled=accel;}
#endif
    if (
#ifdef DOOM_RENDER3D
        !accel
#else
        true
#endif
    )
    {
        renderer = SDL_CreateRenderer(window, safeMode?"software":NULL);
        if (!renderer) I_Error("Could not create renderer: %s", SDL_GetError());
        SDL_SetRenderLogicalPresentation(renderer, 320, 240, SDL_LOGICAL_PRESENTATION_LETTERBOX);
        if(safeMode)fprintf(stderr,"Safe Mode: classic renderer using %s.\n",SDL_GetRendererName(renderer));
        SDL_SetRenderVSync(renderer, 1);
        texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                                   SDL_TEXTUREACCESS_STREAMING, SCREENWIDTH, SCREENHEIGHT);
        if (!texture) I_Error("Could not create the game image: %s", SDL_GetError());
        SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
    }
    if (startFullscreen && !M_CheckParm("-rendercheck"))
    {
        SDL_ShowWindow(window);
        SDL_RaiseWindow(window);
        fprintf(stderr, "SDL window mode: %s (flags 0x%08x)\n",
                (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) ? "fullscreen" : "windowed",
                (unsigned)SDL_GetWindowFlags(window));
    }
}

void I_ShutdownGraphics(void)
{
    if(gamepad){releaseGamepadButtons();SDL_CloseGamepad(gamepad);gamepad=NULL;}
    G_SetControllerActive(false);
#ifdef DOOM_RENDER3D
    if (accel) { I_Render3DShutdown(); accel = false; }
#endif
    SDL_DestroyTexture(texture); texture = NULL;
    SDL_DestroyRenderer(renderer); renderer = NULL;
    SDL_free(pickerPage);pickerPage=NULL;
    SDL_DestroyWindow(window); window = NULL;
    SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}
void I_StartFrame(void)
{
#ifdef DOOM_RENDER3D
    if (accel) { I_Render3DStartFrame(); I_StartTic(); }
#endif
}
void I_UpdateNoBlit(void) { }

void I_StartTic(void)
{
    if (!window)
        return;
    boolean focused = (SDL_GetWindowFlags(window) & SDL_WINDOW_INPUT_FOCUS) != 0;
    if(M_CheckParm("-rendercheck"))focused=false; /* Hidden checks must not capture live input. */
#ifdef DOOM_TEST_DRIVER
    focused = false; /* Automated input must not capture the user's mouse. */
#endif
#ifdef DOOM_RENDER3D
    if(accel&&(I_PdaOpen()||I_Render3DSettingsOpen()))focused=false;
    if(accel&&(!focused||gamestate!=GS_LEVEL||menuactive||paused||I_PdaOpen()||I_Render3DSettingsOpen()||I_Render3DWheelOpen()||r_photoactive)){I_VideoResetUseTaps();I_GraffitiRelease();P_TinyRelease();}
#endif
    capture_mouse(focused && gamestate == GS_LEVEL && !menuactive && !paused);
#ifdef DOOM_RENDER3D
    if(accel&&I_PdaOpen())SDL_HideCursor();
    else if(accel&&I_Render3DSettingsOpen())SDL_ShowCursor();
#endif
#ifdef DOOM_RENDER3D
    static int lastPda=0;
    if(accel&&lastPda!=I_PdaOpen()){lastPda=I_PdaOpen();for(int i=0;i<SDL_SCANCODE_COUNT;++i)if(keys[i]){post(ev_keyup,keys[i],0,0);keys[i]=0;}buttons=0;post(ev_mouse,0,0,0);if(!lastPda)SDL_ShowCursor();}
#endif
    int dx = 0;
    boolean closeRequested=false,f4Pressed=false;
    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
#ifdef DOOM_RENDER3D
        if(event.type==SDL_EVENT_TEXT_INPUT&&accel&&I_Render3DSettingsOpen()){
            I_Render3DSettingsText(event.text.text);continue;
        }
#endif
        if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
            closeRequested=true;
            continue;
        }
        if(event.type==SDL_EVENT_GAMEPAD_ADDED){openGamepad(event.gdevice.which);continue;}
        if(event.type==SDL_EVENT_GAMEPAD_REMOVED&&gamepad&&event.gdevice.which==SDL_GetGamepadID(gamepad)){
            fprintf(stderr,"Controller removed (id %d).\n",(int)event.gdevice.which);fflush(stderr);
            releaseGamepadButtons();SDL_CloseGamepad(gamepad);gamepad=NULL;
            post(ev_joystick,0,0,0);G_SetControllerActive(false);controllerLastInput=controllerLastSample=0;continue;
        }
        if(event.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN||event.type==SDL_EVENT_GAMEPAD_BUTTON_UP){
            controllerButton(&event.gbutton,event.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN);continue;
        }
#ifdef DOOM_TEST_DRIVER
        /* Keyboard, mouse and focus events must not overwrite D_PostEvent
         * fixtures or move/fire while the user works in another window. */
        if(!guideTestKeyboardEvent(&event))continue;
#endif
#ifdef DOOM_RENDER3D
        if(accel&&(event.type==SDL_EVENT_KEY_DOWN||event.type==SDL_EVENT_KEY_UP)&&event.key.scancode==SDL_SCANCODE_GRAVE){
#ifdef DOOM_TEST_DRIVER
            if(!guideTestKeyboardEvent(&event))continue;
#endif
            if(event.type==SDL_EVENT_KEY_DOWN&&!event.key.repeat){
                if(I_PdaOpen())I_PdaToggle();if(r_photoactive)I_PhotoKey(SDL_SCANCODE_ESCAPE);
                capture_mouse(false);I_Render3DWheelKey(-1);I_Render3DPeekReset();P_RewindKey(0);
                for(int i=0;i<SDL_SCANCODE_COUNT;++i)if(keys[i]){post(ev_keyup,keys[i],0,0);keys[i]=0;}
                buttons=0;post(ev_mouse,0,0,0);dx=0;I_Render3DConsoleToggle();
            }
            continue;
        }
        // Global help owns F1 before modal PDA/photo handlers can consume it.
        if(accel&&(event.type==SDL_EVENT_KEY_DOWN||event.type==SDL_EVENT_KEY_UP)&&
           (event.key.scancode==SDL_SCANCODE_F1||event.key.key==SDLK_F1)){
            if(event.type==SDL_EVENT_KEY_UP)guideKeySample(0);
            else if(!event.key.repeat){guideKeySample(1);dx=0;}
            continue;
        }
        if(accel&&!I_Render3DSettingsOpen()&&(I_PdaOpen()||(!r_photoactive&&event.type==SDL_EVENT_KEY_DOWN&&key_pda&&translate(event.key.scancode)==key_pda&&!menuactive&&!automapactive&&!event.key.repeat))){
            int was=I_PdaOpen();
            if(!was)I_PdaToggle();
            else if(event.type==SDL_EVENT_KEY_DOWN&&!event.key.repeat){
                if(key_pda&&translate(event.key.scancode)==key_pda)I_PdaKey(SDL_SCANCODE_ESCAPE);
                else if(event.key.scancode!=SDL_SCANCODE_P)I_PdaKey(event.key.scancode);
            }
            else if(event.type==SDL_EVENT_MOUSE_MOTION)I_PdaMouse(event.motion.x,event.motion.y,0);
            else if(event.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&event.button.button==SDL_BUTTON_LEFT)I_PdaMouse(event.button.x,event.button.y,1);
            else if(event.type==SDL_EVENT_MOUSE_BUTTON_UP&&event.button.button==SDL_BUTTON_LEFT)I_PdaMouse(event.button.x,event.button.y,2);
            else if(event.type==SDL_EVENT_MOUSE_WHEEL)I_PdaScroll((int)event.wheel.y);
            if(was!=I_PdaOpen()){for(int i=0;i<SDL_SCANCODE_COUNT;++i)if(keys[i]){post(ev_keyup,keys[i],0,0);keys[i]=0;}buttons=0;post(ev_mouse,0,0,0);dx=0;}
            if(was||I_PdaOpen())continue;
        }
        if(accel&&(r_photoactive||(event.type==SDL_EVENT_KEY_DOWN&&event.key.scancode==SDL_SCANCODE_F8))){
            int was=r_photoactive;
            if(event.type==SDL_EVENT_KEY_DOWN&&!event.key.repeat)I_PhotoKey(event.key.scancode);
            else if(event.type==SDL_EVENT_MOUSE_MOTION)I_PhotoMove(event.motion.xrel,event.motion.yrel);
            else if(event.type==SDL_EVENT_MOUSE_WHEEL)I_PhotoZoom(event.wheel.y);
            if(was!=r_photoactive){for(int i=0;i<SDL_SCANCODE_COUNT;++i)if(keys[i]){post(ev_keyup,keys[i],0,0);keys[i]=0;}buttons=0;post(ev_mouse,0,0,0);dx=0;}
            if(event.type!=SDL_EVENT_WINDOW_FOCUS_LOST)continue;
        }
#endif
#ifdef DOOM_RENDER3D
        if(accel&&focused&&event.type==SDL_EVENT_MOUSE_WHEEL&&gamestate==GS_LEVEL&&!menuactive&&!paused&&
           !I_Render3DSettingsOpen()&&!I_Render3DWheelOpen()&&I_VideoWallScroll(event.wheel.y))continue;
#endif
        if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP)
        {
#ifdef DOOM_TEST_DRIVER
            /* Only explicitly marked SDL test keys can reach this branch. */
            if(!guideTestKeyboardEvent(&event))continue;
#endif
            controllerLastInput=0;G_SetControllerActive(false);
            SDL_Scancode scan = event.key.scancode;
            int actionFocused=focused;
#ifdef DOOM_TEST_DRIVER
            if(guideTestKeyboardEvent(&event))actionFocused=1;
#endif
            if (scan < 0 || scan >= SDL_SCANCODE_COUNT)
                continue;
            if(event.type==SDL_EVENT_KEY_DOWN&&scan==SDL_SCANCODE_F4){f4Pressed=true;lastF4Input=SDL_GetTicksNS();}
#ifdef DOOM_RENDER3D
            /* The in-game F4 panel takes the keyboard, key repeat included. */
            if (accel && I_Render3DSettingsOpen() && (scan != SDL_SCANCODE_F7 || I_Render3DCreditsOpen()))
            {
                if (event.type == SDL_EVENT_KEY_DOWN)
                    if((scan!=SDL_SCANCODE_F1&&scan!=SDL_SCANCODE_F6&&scan!=SDL_SCANCODE_F7)||!event.key.repeat)I_Render3DSettingsKey(scan, (event.key.mod & SDL_KMOD_SHIFT) != 0);
                continue;
            }
#endif
#ifdef DOOM_RENDER3D
            if(accel&&event.type==SDL_EVENT_KEY_DOWN&&!menuactive&&!I_Render3DWheelOpen()){
                static uint64_t lastVideoSeek=0;
                int seek=(scan==SDL_SCANCODE_KP_PLUS||scan==SDL_SCANCODE_RIGHTBRACKET)?1:
                         (scan==SDL_SCANCODE_KP_MINUS||scan==SDL_SCANCODE_LEFTBRACKET)?-1:0;
                uint64_t now=SDL_GetTicks();
                // A tap seeks immediately; normal keyboard repeat supplies
                // the initial hold delay. Cap repeats at five seeks/second.
                if(seek&&(!event.key.repeat||now-lastVideoSeek>=200)&&I_VideoSeekHotkey(seek)){
                    lastVideoSeek=now;continue;
                }
            }
#endif
            if (event.type == SDL_EVENT_KEY_DOWN && event.key.repeat)
                continue;
            if (event.type == SDL_EVENT_KEY_DOWN &&
                scan == SDL_SCANCODE_Q && (event.key.mod & SDL_KMOD_GUI))
                I_Quit();
#ifdef DOOM_RENDER3D
            if(accel&&key_wheel&&translate(scan)==key_wheel&&!menuactive&&!automapactive){
                I_Render3DWheelKey(event.type==SDL_EVENT_KEY_DOWN);
                for(int i=0;i<SDL_SCANCODE_COUNT;++i)if(keys[i]==key_fire||keys[i]==key_gesture){
                    post(ev_keyup,keys[i],0,0);keys[i]=0;
                }
                buttons=0;post(ev_mouse,0,0,0);dx=0;continue;
            }
            if(accel&&p_rewind&&key_rewind&&translate(scan)==key_rewind&&gamestate==GS_LEVEL&&!menuactive&&!automapactive) {
                P_RewindKey(event.type==SDL_EVENT_KEY_DOWN&&timeKeyAllowed(actionFocused));
                if(event.type==SDL_EVENT_KEY_DOWN)post(ev_cheatkey,translate(scan),0,0);
                continue;
            }
            if(accel&&translate(scan)&&((key_nextweapon&&translate(scan)==key_nextweapon)||(key_prevweapon&&translate(scan)==key_prevweapon))&&!menuactive&&!automapactive){
                if(event.type==SDL_EVENT_KEY_DOWN&&timeKeyAllowed(actionFocused))I_Render3DWheelCycle(translate(scan)==key_nextweapon?1:-1);
                continue;
            }
            if(accel&&I_Render3DWheelOpen()&&event.type==SDL_EVENT_KEY_DOWN&&
                (scan==SDL_SCANCODE_ESCAPE||scan==SDL_SCANCODE_F4||scan==SDL_SCANCODE_PAUSE))I_Render3DWheelKey(-1);
#endif
 #ifdef DOOM_RENDER3D
            if(accel&&gamestate==GS_LEVEL&&!menuactive&&!paused&&P_TinyActive()&&(scan==SDL_SCANCODE_SPACE||scan==SDL_SCANCODE_C)){P_TinyKey(scan==SDL_SCANCODE_SPACE?' ':'c',event.type==SDL_EVENT_KEY_DOWN);if(event.type==SDL_EVENT_KEY_DOWN)post(ev_cheatkey,translate(scan),0,0);continue;}
            if(accel&&I_Render3DPeekKey(scan,event.type==SDL_EVENT_KEY_DOWN)){
                if(event.type==SDL_EVENT_KEY_DOWN)post(ev_cheatkey,translate(scan),0,0);
                continue;
            }
 #endif
            if (scan == SDL_SCANCODE_F11)
            {
                if (event.type == SDL_EVENT_KEY_DOWN)
                {
                    int fullscreen=!(SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN);
                    if(SDL_SetWindowFullscreen(window,fullscreen)){
#ifdef DOOM_RENDER3D
                        if(accel)I_Render3DFullscreenChanged(fullscreen);
#endif
                        SDL_ShowWindow(window);SDL_RaiseWindow(window);
                    }
                }
                continue;
            }
#ifdef DOOM_RENDER3D
            if (accel && I_Render3DIsAccelerated() && (translate(scan) && (translate(scan) == key_flashlight || translate(scan) == key_bullettime)))
            {
                /* Also passed on, so cheats such as "idfly" can be typed. */
                if(translate(scan)==key_flashlight){
                    if(flashlightKeyLevel!=r_levelserial){TimeKeyCancel(&flashlightKey);flashlightKeyLevel=r_levelserial;}
                    flashlightKeyAction(TimeKeyEvent(&flashlightKey,event.type==SDL_EVENT_KEY_DOWN,SDL_GetTicks(),timeKeyAllowed(actionFocused)));
                }
                if(event.type==SDL_EVENT_KEY_DOWN&&!event.key.repeat&&timeKeyAllowed(actionFocused)){
                    if(translate(scan)==key_bullettime)P_BulletTimeToggle();
                }
            }
            else if(accel&&scan==SDL_SCANCODE_F6&&(menuactive||gamestate==GS_DEMOSCREEN)){
                if(event.type==SDL_EVENT_KEY_DOWN&&!event.key.repeat){capture_mouse(false);I_Render3DSettingsKey(scan,0);}
                continue;
            }
            else if(accel&&scan==SDL_SCANCODE_F7&&(menuactive||gamestate==GS_DEMOSCREEN)&&!I_Render3DSettingsOpen()){
                if(event.type==SDL_EVENT_KEY_DOWN&&!event.key.repeat){capture_mouse(false);I_Render3DSettingsKey(scan,0);}
                continue;
            }
            else if (accel && (scan == SDL_SCANCODE_F4 || scan == SDL_SCANCODE_F7))
            {
                if (event.type == SDL_EVENT_KEY_DOWN)
                {
                    if (scan == SDL_SCANCODE_F7) I_Render3DScreenshot();
                    else
                    {
                        fprintf(stderr,"F4 settings input: opening panel.\n");fflush(stderr);
                        capture_mouse(false);
                        for (int i = 0; i < SDL_SCANCODE_COUNT; ++i)
                            if (keys[i]) { post(ev_keyup, keys[i], 0, 0); keys[i] = 0; }
                        buttons = 0; post(ev_mouse, 0, 0, 0);
                        I_Render3DSettings();
                        fprintf(stderr,"F4 settings input: panel open returned.\n");fflush(stderr);
                    }
                }
                continue;
            }
#endif
            int key = translate(scan);
#ifdef DOOM_RENDER3D
            if(accel&&I_GraffitiEquipped()&&key==key_fire){I_GraffitiFire(2,event.type==SDL_EVENT_KEY_DOWN);continue;}
            if(accel&&I_GraffitiEquipped()&&event.type==SDL_EVENT_KEY_DOWN&&G_WeaponKey(key)>=0)I_GraffitiPutAway();
#endif
#ifdef DOOM_RENDER3D
            if(accel&&(key==key_use||(key_use_alt&&key==key_use_alt))&&gamestate==GS_LEVEL&&!menuactive&&!paused){
                int wasFullscreen=I_VideoFullscreen();
                int changed=event.type==SDL_EVENT_KEY_DOWN&&I_VideoUseTap(SDL_GetTicks());
                if(wasFullscreen||changed){if(keys[scan])post(ev_keyup,keys[scan],0,0);keys[scan]=0;continue;}
            }
#endif
            if (key)
            {
                keys[scan] = event.type == SDL_EVENT_KEY_DOWN ? key : 0;
                post(event.type == SDL_EVENT_KEY_DOWN ? ev_keydown : ev_keyup, key, 0, 0);
            }
        }
        else if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST)
        {
#ifdef DOOM_RENDER3D
            if(accel){TimeKeyCancel(&flashlightKey);I_VideoResetUseTaps();I_GraffitiRelease();P_TinyRelease();if(I_Render3DSettingsOpen())I_Render3DSettingsMouse(-1,-1,-1);}
#endif
            focused=false;
            releaseGamepadButtons();controllerLastInput=0;G_SetControllerActive(false);
#ifdef DOOM_RENDER3D
            if(accel)I_Render3DWheelKey(-1);
            if(accel)I_Render3DPeekReset();
#endif
            for (int i = 0; i < SDL_SCANCODE_COUNT; ++i)
                if (keys[i]) { post(ev_keyup, keys[i], 0, 0); keys[i] = 0; }
            buttons = 0;
            capture_mouse(false);
            post(ev_mouse, 0, 0, 0);
        }
        else if (event.type == SDL_EVENT_MOUSE_MOTION && captured)
        {
            controllerLastInput=0;G_SetControllerActive(false);
#ifdef DOOM_RENDER3D
            if(accel&&I_Render3DWheelOpen()){I_Render3DWheelMove(event.motion.xrel,event.motion.yrel);continue;}
#endif
            dx += (int)event.motion.xrel;
#ifdef DOOM_RENDER3D
            if (accel) I_Render3DLook(event.motion.yrel);
#endif
        }
#ifdef DOOM_RENDER3D
        else if (accel && I_Render3DSettingsOpen() && event.type == SDL_EVENT_MOUSE_MOTION)
            I_Render3DSettingsMouse(event.motion.x, event.motion.y, 0);
        else if (accel && I_Render3DSettingsOpen() &&
                 (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP))
        {
            if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN)
                I_Render3DSettingsMouse(event.button.x, event.button.y,
                                        event.button.button == SDL_BUTTON_RIGHT ? 3 : 1);
            else if(event.button.button==SDL_BUTTON_LEFT)
                I_Render3DSettingsMouse(event.button.x,event.button.y,-1);
        }
        else if (accel && I_Render3DSettingsOpen() && event.type == SDL_EVENT_MOUSE_WHEEL)
        {
            if (event.wheel.y != 0) {
                float x,y;SDL_GetMouseState(&x,&y);
                I_Render3DSettingsMouse(x,y,event.wheel.y>0?4:5);
            }
        }
#endif
        else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP)
        {
            controllerLastInput=0;G_SetControllerActive(false);
#ifdef DOOM_RENDER3D
            if(accel&&I_Render3DWheelOpen()){
                if(event.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&event.button.button==SDL_BUTTON_LEFT)I_Render3DWheelKey(0);
                buttons=0;post(ev_mouse,0,0,0);continue;
            }
#endif
#ifdef DOOM_RENDER3D
            if(accel&&I_GraffitiEquipped()&&gamestate==GS_LEVEL&&!menuactive&&!paused){
                if(event.button.button==SDL_BUTTON_LEFT){I_GraffitiFire(1,event.type==SDL_EVENT_MOUSE_BUTTON_DOWN);buttons&=~1;post(ev_mouse,buttons,0,0);continue;}
                if(event.button.button==SDL_BUTTON_RIGHT){if(event.type==SDL_EVENT_MOUSE_BUTTON_DOWN)I_GraffitiPutAway();buttons&=~2;post(ev_mouse,buttons,0,0);continue;}
            }
#endif
            int mask = event.button.button == SDL_BUTTON_LEFT ? 1
                     : event.button.button == SDL_BUTTON_RIGHT ? 2
                     : event.button.button == SDL_BUTTON_MIDDLE ? 4 : 0;
            if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) buttons |= mask;
            else buttons &= ~mask;
            post(ev_mouse, buttons, 0, 0);
        }
    }
#if defined(DOOM_RENDER3D) && defined(_WIN32) && !defined(DOOM_TEST_DRIVER)
    /* Some Windows keyboard/overlay paths omit ordinary F1 SDL events while
     * Alt+F1 still arrives. Read only the foreground game's physical F1 key;
     * never register a global hotkey or react while another app has focus. */
    if(accel){
        int down=SDL_GetKeyboardFocus()==window&&(GetAsyncKeyState(VK_F1)&0x8000)!=0;
        if(down&&!guideKeyHeld)dx=0;
        guideKeySample(down);
    }
#endif
    if(closeRequested) {
        uint64_t now=SDL_GetTicksNS();
        if(!f4Pressed&&(!lastF4Input||now<lastF4Input||now-lastF4Input>750000000ULL))I_Quit();
        fprintf(stderr,"SDL close request ignored alongside F4 settings input.\n");
        lastF4Input=0;
    }
#ifdef DOOM_RENDER3D
    if(accel) {
        int flashlightFocused=focused;
#ifdef DOOM_TEST_DRIVER
        flashlightFocused|=guideTestKeyboardActive;
#endif
        if(flashlightKeyLevel!=r_levelserial){TimeKeyCancel(&flashlightKey);flashlightKeyLevel=r_levelserial;}
        flashlightKeyAction(TimeKeyPoll(&flashlightKey,SDL_GetTicks(),timeKeyAllowed(flashlightFocused)));
        if(!timeKeyAllowed(focused))P_RewindKey(0);
        if(gamestate!=GS_LEVEL) P_BulletTimeReset();
    }
#endif
    sampleGamepad(focused);
    if (dx)
        post(ev_mouse, buttons, dx * 4, 0);
}

void I_SetPalette(byte *data)
{
    for (int i = 0; i < 256; ++i)
        palette[i] = UINT32_C(0xff000000)
                   | (uint32_t)gammatable[usegamma][data[3*i]] << 16
                   | (uint32_t)gammatable[usegamma][data[3*i+1]] << 8
                   | gammatable[usegamma][data[3*i+2]];
}
void I_FinishUpdate(void)
{
#ifdef DOOM_TEST_DRIVER
    extern void I_TestFrame(void);
    I_TestFrame();
#endif
    for (int i = 0; i < SCREENWIDTH * SCREENHEIGHT; ++i)
        pixels[i] = palette[screens[0][i]];
#ifdef DOOM_RENDER3D
    if(gamestate==GS_INTERMISSION){extern void HL_Color(unsigned*);HL_Color(pixels);}
#endif
    if(pickerPage)meltPicker(pixels);
#ifdef DOOM_RENDER3D
    if (accel) { I_Render3DPresent(pixels, palette); return; }
#endif
    SDL_UpdateTexture(texture, NULL, pixels, SCREENWIDTH * sizeof(uint32_t));
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, texture, NULL, NULL);
    SDL_RenderPresent(renderer);
#ifdef DOOM_TEST_REAL_STARTUP
    if(SDL_getenv("TUIN_TEST_SAFE")&&gamestate==GS_LEVEL&&leveltime>=(SDL_getenv("TUIN_TEST_SAFE_PLAY")?420:70)){
        const char *capture=SDL_getenv("TUIN_TEST_SAFE_CAPTURE");
        if(capture){
            SDL_Surface *frame=SDL_CreateSurfaceFrom(SCREENWIDTH,SCREENHEIGHT,SDL_PIXELFORMAT_ARGB8888,pixels,SCREENWIDTH*4);
            if(!frame||!SDL_SavePNG(frame,capture))I_Error("Safe Mode capture failed");
            SDL_DestroySurface(frame);
        }
        if(SDL_strcmp(SDL_GetRendererName(renderer),"software")||(SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN))
            I_Error("Expected windowed software rendering");
        fprintf(stderr,"PASS Safe Mode rendered a level in software\n");
        I_Quit();
    }
#endif
}
void I_ReadScreen(byte *screen)
{
    memcpy(screen, screens[0], SCREENWIDTH * SCREENHEIGHT);
}

#ifndef DOOM_RENDER3D
/* Vertical controller presentation has no software-renderer camera. */
void I_Render3DControllerAimPitch(float pitch,int active){(void)pitch;(void)active;}
/* Camera placement is unavailable without the 3D renderer. */
static float director_pitch;
float I_DirectorPitch(void) { return director_pitch; }
void I_DirectorSetPitch(float pitch) { director_pitch = pitch; }
int I_DirectorPlace(float *out) { (void)out; return 0; }
int I_TestDirectorClosePlacement(void) { return 0; }
int I_TestDirectorNoBob(void) { return 0; }
#endif
