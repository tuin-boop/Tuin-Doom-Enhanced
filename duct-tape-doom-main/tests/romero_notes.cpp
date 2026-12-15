#include "../platform/romero_notes.h"
#include <cstdio>
#include <cstdlib>
static void require(bool yes,const char *why){if(!yes){fprintf(stderr,"FAIL %s\n",why);exit(1);}}
int main(){
    using namespace romeroNotes;
    std::set<std::string> ids,texts;std::set<int> maps;
    for(const auto &n:notes){
        require(ids.insert(n.id).second,"duplicate note ID");require(texts.insert(n.text).second,"duplicate text");maps.insert(n.map);
        require(n.source>=0&&n.source<int(sizeof(sources)/sizeof(sources[0])),"missing source");
        auto lines=wrap(n.text);require(lines.size()<=5,"note exceeds panel");
        for(const auto &line:lines)require(line.size()<=40,"line exceeds panel");
        require(std::string(n.text).find('"')==std::string::npos,"summaries must not be presented as quotes");
    }
    require(maps.size()==27,"missing original map coverage");
    State s;
    for(int i=0;i<80;++i)s.advance(.25,11,1,true,false);
    require(s.active<0&&s.seen.empty(),"paused/menu time consumed note");
    for(int i=0;i<49;++i)s.advance(.25,11,1,true,true);
    require(s.active==0&&s.seen.empty(),"first map note not scheduled or marked seen too early");
    size_t initial=s.revealed();s.advance(.25,11,1,true,true);require(s.revealed()>initial,"typewriter not revealing");
    double age=s.age;s.advance(.25,11,1,true,false);require(s.age==age,"rewind advanced commentary");
    s.advance(.25,12,2,true,true);require(s.active<0&&s.seen.empty(),"interrupted note counted as read");
    s.advance(.25,11,3,true,true);for(int i=0;i<49;++i)s.advance(.25,11,3,true,true);
    require(s.active==0,"save reload lost an interrupted note");
    bool saved=false;while(s.active>=0)saved=s.advance(.25,11,3,true,true)||saved;
    require(saved&&s.seen.size()==1,"completed note was not persisted");
    s.advance(.25,12,4,true,true);s.advance(.25,11,5,true,true);
    for(int i=0;i<49;++i)s.advance(.25,11,5,true,true);
    require(s.active==1,"save reload repeated a completed note");
    while(s.active>=0)s.advance(.25,11,5,true,true);
    s.advance(.25,11,3,false,true);require(s.active<0,"disabled notes stayed visible");
    State restored;restored.seen=s.seen;
    for(int i=0;i<100;++i)restored.advance(.25,11,4,true,true);
    require(restored.active<0,"restored profile repeated exhausted notes");
    State periodic;for(int i=0;i<480;++i)periodic.advance(.25,12,5,true,true);
    require(periodic.seen.size()==2,"periodic second note did not appear");
    puts("PASS Romero notes: all 27 maps, sources, wrapping, timing, typewriter, pauses, reload/rewind deduplication and preference");
}
