#pragma once
#include <algorithm>
#include <set>
#include <string>
#include <vector>

// Editorial summaries, never fabricated first-person speech. Stable IDs are
// persisted separately from savegames and rewind snapshots. See ROMERO-NOTES.md.
namespace romeroNotes {
struct Source {const char *label,*url;};
inline constexpr Source sources[]={
    {"33RD BIRTHDAY", "https://www.youtube.com/watch?v=_FYp_Gka8uQ"},
    {"SHACKNEWS 2020", "https://www.shacknews.com/article/99662/stairway-to-badass-the-making-and-remaking-of-doom?page=6"},
    {"PC GAMER 2019", "https://www.pcgamer.com/the-story-of-doom-and-how-it-changed-everythingas-told-by-co-creator-john-romero/"},
    {"SHACKNEWS 2023", "https://www.shacknews.com/article/136450/becoming-doomguy-john-romero-on-his-memoir-and-a-life-in-games"},
    {"E1 WEEK 2001", "https://www.ggmania.com/?smsid=john-romero-interview-8954"}
};
struct Note {const char *id;int map;bool specific;int source;const char *time,*text;};
inline constexpr Note notes[]={
    {"hangar-last",11,true,0,"09:01","Romero made E1M1 last, using the design language he had developed while building the other maps."},
    {"hangar-horseshoe",11,true,0,"12:16","E1M1's horseshoe layout lets you see other parts of the level without making a first map too complicated."},
    {"plant-stairs",12,true,1,"","E1M2's curving stairs and dark, tall room helped Romero break away from Wolfenstein-style design."},
    {"plant-maze",12,true,0,"57:04","The enormous secret maze was meant to show that a secret could be a major part of a level."},
    {"plant-testbed",12,true,0,"1:00:35","Romero used E1M2 as a testing ground for Doom's look and design, revising it more than most maps."},
    {"refinery-door",13,true,0,"1:31:09","E1M3 starts behind a closed door so the player chooses when to face the enemies on the other side."},
    {"refinery-dark",13,true,2,"","The blue-key ambush was Doom's first lights-out scare: grab the key, hear hissing, then face silhouetted Imps."},
    {"refinery-hint",13,true,0,"1:37:37","A triggered secret door gives you a hint that you passed something hidden. Romero wanted that clue to be noticed."},
    {"command-hall",14,true,0,"1:42:26","Romero points out Tom Hall's contribution to E1M4, including the unusually large spaces compared with his own style."},
    {"command-choices",14,true,0,"1:43:09","He highlights the opening room's many choices: several passages and things to notice above the player."},
    {"lab-slime",15,true,0,"1:56:38","E1M5 makes you cross slime before giving you several routes to choose from. Romero wanted each map's start to differ."},
    {"lab-trap",15,true,0,"2:01:52","In E1M5's trap, enemies open on both sides to stop the player simply escaping the encounter."},
    {"lab-favorite",15,true,4,"","Romero named E1M5 and E1M7 as his joint favorite Episode 1 maps because of their layouts and complexity."},
    {"processing-symmetry",16,true,0,"2:14:25","Romero called E1M6 his second-least-favorite of his Episode 1 maps: it has too much symmetry for his taste."},
    {"processing-ambush",16,true,0,"2:17:16","Here he explains the ambush flag: some monsters wait until they see you, even after hearing your shots."},
    {"station-views",17,true,0,"2:39:25","E1M7 lets you glimpse places you will reach later. Romero emphasizes how those views connect the level."},
    {"station-glimpse",17,true,0,"2:42:11","Romero later reused E1M7's barely visible upper-room idea in SIGIL: a tiny glimpse invites exploration."},
    {"station-photo",17,true,0,"2:53:26","The familiar photo of Romero turning from his DoomEd workstation shows him working on E1M7."},
    {"anomaly-sandy",18,true,0,"2:56:19","Romero asked Sandy Petersen to make Episode 1's boss level because he had too much other work to finish."},
    {"anomaly-brothers",18,true,0,"2:57:15","The two Barons were known as the Bruiser Brothers during development. One frightening boss was not enough!"},
    {"anomaly-opens",18,true,0,"2:58:13","Romero likes how the walls open after the fight, letting you see the place you explored from new angles."},
    {"base-favorite",19,true,0,"2:14:25","While discussing E1M6, Romero corrected himself: E1M9, Military Base, was his least-favorite of his own Episode 1 maps."},
    {"deimos-abstract",21,false,2,"","Romero says Doom's architecture needed to be fun and visually interesting, rather than faithful to real buildings."},
    {"containment-hall",22,true,0,"1:14:34","Romero singles out E2M2's crate maze as a classic, crediting Tom Hall's original work as Sandy Petersen's foundation."},
    {"refinery-pacing",23,false,0,"1:15:32","Romero builds for the way he wants to play: fighting should alternate with exploration and a chance to breathe."},
    {"deimos-lab-darkness",24,false,2,"","Romero identifies darkness as an important tool for making Doom feel tense and suspenseful."},
    {"command-puzzles",25,false,3,"","Romero values puzzles alongside combat. Secrets give players reasons to explore again after reaching an exit."},
    {"halls-palette",26,false,0,"1:36:21","Romero explains that Doom's 256-color palette also had to provide the shades used to darken distant surfaces."},
    {"vats-early-engine",27,false,1,"","Romero recalls Doom's engine running in January 1993, before the team had worked out its level-design style."},
    {"babel-reveal",28,true,3,"","Romero praises E2M8's reveal: a mutilated Baron suggests danger before the Cyberdemon's heavy footsteps explain what happened."},
    {"babel-fear",28,true,3,"","He remembers the anticipation of going outside to meet the Cyberdemon as terrifying."},
    {"fortress-pistol",29,false,1,"","Romero says Doom's levels were balanced to be beatable from a pistol start, because dying reset your weapons."},
    {"keep-memory",31,false,2,"","Romero recalls Doom as id's first game to cross the one-megabyte boundary, breaking free of earlier memory limits."},
    {"slough-distribution",32,false,0,"1:16:25","Earlier id projects divided levels between designers. Romero says that habit continued into Doom, rather than shared map editing."},
    {"pandemonium-secrets",33,false,1,"","Romero often marked discoverable secrets with a texture that looked different, while leaving some extra-hidden secrets unmarked."},
    {"pain-multiplayer",34,false,1,"","Romero says multiplayer arrived late: the maps were first built for single player, then adapted for co-op and deathmatch."},
    {"cathedral-doors",35,false,3,"","Romero dislikes switches opening unknown doors. His preference is for the player to have already seen the door."},
    {"erebus-names",36,false,1,"","Romero credits Sandy Petersen with naming the Episode 2 and 3 maps, including Mt. Erebus."},
    {"limbo-next",37,false,2,"","Romero says NeXTSTEP workstations transformed development: their graphics and programming tools felt far ahead of DOS PCs."},
    {"dis-difficulties",38,false,0,"08:36","Even Romero says he cannot get past Doom's third map on Nightmare. Knowing the design does not make it easy!"},
    {"warrens-code",39,false,0,"43:52","Romero says he wrote the code for level actions such as doors, lifts and switches as the designers needed them."}
};
inline std::vector<std::string> wrap(const std::string &text,size_t columns=40){
    std::vector<std::string> lines;std::string line,word;
    auto add=[&](){if(word.empty())return;if(!line.empty()&&line.size()+word.size()+1>columns){lines.push_back(line);line.clear();}if(!line.empty())line+=' ';line+=word;word.clear();};
    for(char c:text){if(c==' ')add();else word+=c;}add();if(!line.empty())lines.push_back(line);return lines;
}
struct State {
    std::set<std::string> seen;
    unsigned serial=~0u;
    int map=0,active=-1;
    double wait=12,age=0;
    // Called with active-play time only; no clock or RNG enters game state.
    bool advance(double seconds,int nextMap,unsigned nextSerial,bool enabled,bool running){
        if(nextMap!=map||nextSerial!=serial){map=nextMap;serial=nextSerial;active=-1;age=0;wait=12;}
        if(!enabled){active=-1;wait=12;return false;}
        if(!running||map==0)return false;
        seconds=std::clamp(seconds,0.0,0.25);
        if(active>=0){
            age+=seconds;
            if(age>duration()){seen.insert(notes[active].id);active=-1;wait=65;return true;}
            return false;
        }
        wait-=seconds;if(wait>0)return false;
        for(size_t i=0;i<sizeof(notes)/sizeof(notes[0]);++i)if(notes[i].map==map&&!seen.count(notes[i].id)){
            active=int(i);age=0;return false;
        }
        return false;
    }
    size_t revealed()const{return active<0?0:std::min(std::string(notes[active].text).size(),size_t(age*32));}
    double duration()const{return active<0?0:std::string(notes[active].text).size()/32.0+10;}
};
}
