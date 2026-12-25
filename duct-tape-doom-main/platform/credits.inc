// Offline credits and full licence documents. Original notices are also in TUIN-NOTICES.zip.
#include "../assets/credits/embedded.h"
static bool creditsOpen=false,creditsWasPaused=false;
static int creditsDocument=0,creditsScroll=0;
static std::vector<std::string> creditsRows;
static std::vector<bool> tuinCredit;
static constexpr int creditsVisible=14;
static int creditsCount(){return int(sizeof(creditsDocuments)/sizeof(creditsDocuments[0]));}
static void prepareCredits(){
    if(!creditsRows.empty())return;
    std::string source=creditsDocuments[creditsDocument].text,line;
    auto flush=[&](){creditsRows.push_back(line);line.clear();};
    // Preserve every character and blank line; long URLs can wrap mid-word.
    for(char c:source){
        if(c=='\n'){flush();continue;}
        if(c=='\r')continue;
        while(!line.empty()&&textWidth(line+std::string(1,c))>552){
            size_t space=line.rfind(' ');
            if(space!=std::string::npos&&space>0){creditsRows.push_back(line.substr(0,space+1));line=line.substr(space+1);}
            else flush();
        }
        line+=c;
    }
    if(!line.empty())flush();
    if(creditsRows.empty())creditsRows.emplace_back();
    tuinCredit.assign(creditsRows.size(),false);
    if(creditsDocument==0){
        bool own=false;
        for(size_t i=0;i<creditsRows.size();++i){
            const auto &row=creditsRows[i];
            if(row.empty())own=false;
            if(row.rfind("# Tuin ",0)==0||row.rfind("- Tuin / ",0)==0||row.rfind("Tuin / ",0)==0||
               row.rfind("- Barrel explosions ",0)==0||row.rfind("- Controller support ",0)==0)own=true;
            else if(row.rfind("- ",0)==0||row.rfind("# ",0)==0)own=false;
            tuinCredit[i]=own;
        }
    }
}
static void closeCredits(){creditsOpen=false;paused=creditsWasPaused;}
static void creditsKey(int key){
    if(key==SDL_SCANCODE_ESCAPE||key==SDL_SCANCODE_F7){closeCredits();return;}
    if(key==SDL_SCANCODE_LEFT||key==SDL_SCANCODE_RIGHT||key==SDL_SCANCODE_TAB){
        creditsDocument=(creditsDocument+(key==SDL_SCANCODE_LEFT?-1:1)+creditsCount())%creditsCount();
        creditsRows.clear();creditsScroll=0;
    }
    prepareCredits();int end=std::max(0,int(creditsRows.size())-creditsVisible);
    switch(key){
    case SDL_SCANCODE_UP:--creditsScroll;break;
    case SDL_SCANCODE_DOWN:++creditsScroll;break;
    case SDL_SCANCODE_PAGEUP:creditsScroll-=creditsVisible;break;
    case SDL_SCANCODE_PAGEDOWN:case SDL_SCANCODE_SPACE:creditsScroll+=creditsVisible;break;
    case SDL_SCANCODE_HOME:creditsScroll=0;break;
    case SDL_SCANCODE_END:creditsScroll=end;break;
    }
    creditsScroll=std::clamp(creditsScroll,0,end);
}
static void creditsClick(int x,int y,int button){
    if(button==4)for(int i=0;i<3;++i)creditsKey(SDL_SCANCODE_UP);
    else if(button==5)for(int i=0;i<3;++i)creditsKey(SDL_SCANCODE_DOWN);
    else if(button==3||(button==1&&y>=370))closeCredits();
    else if(button==1&&y<90)creditsKey(x<width/2?SDL_SCANCODE_LEFT:SDL_SCANCODE_RIGHT);
}
static void drawCredits(unsigned *pixels){
    image=pixels;loadFont();prepareCredits();fill(0,0,width,height,0xf008080b);
    doomHomeText("CREDITS & LICENCES",40,22,3,0xffff5438);
    std::string title=creditsDocuments[creditsDocument].title;
    while(!title.empty()&&textWidth(title)>500)title.pop_back();
    doomHomeText("<",40,65,1,0xffffa070);doomHomeText(title,58,65,1,0xffd5bd98);doomHomeText(">",590,65,1,0xffffa070);
    fill(40,84,560,1,0xff6a2424);
    for(int row=0;row<creditsVisible;++row){int at=creditsScroll+row;if(at>=int(creditsRows.size()))break;
        bool heading=creditsRows[at].rfind("# ",0)==0;
        doomHomeText(heading?creditsRows[at].substr(2):creditsRows[at],40,100+row*16,1,tuinCredit[at]?tuinColor:heading?0xffff7560:0xffe6e1d8);
    }
    fill(40,329,560,1,0xff6a2424);
    doomHomeText("LEFT / RIGHT / TAB: DOCUMENT",40,340,1,0xffc7ba9b);
    doomHomeText("ARROWS / PGUP / PGDN / WHEEL: SCROLL",40,358,1,0xffc7ba9b);
    doomHomeText("ESC / F7: BACK",40,379,1,0xffffa070);
    char page[64];snprintf(page,sizeof(page),"DOC %d/%d  LINE %d/%d",creditsDocument+1,creditsCount(),creditsScroll+1,int(creditsRows.size()));
    doomHomeText(page,600-textWidth(page),379,1,0xffc7ba9b);
}
