#ifndef DOOM_MENU_BIRTHDAYS_H
#define DOOM_MENU_BIRTHDAYS_H

/* Original public releases, with separate shareware/full anniversaries for ROTT.
   Duke: 3D Realms' "Duke Nukem 3D Turns Five!", January 29, 2001.
   ROTT: https://joesiegler.blog/2020/11/my-story-of-3d-realms-apogee-part-iii/ */
typedef struct {
    int year,month,day;
    const char *name,*second,*cheer,*cheer_second,*edition;
} menu_birthday_t;
static const menu_birthday_t menu_birthdays[]={
    {1993,12,10,"DOOM","","STILL","RIPPING!",""},
    {1994,9,30,"DOOM II","","HELL ON","EARTH!",""},
    {1996,1,29,"DUKE NUKEM","3D","HAIL TO","THE KING!",""},
    {1994,12,21,"RISE OF","THE TRIAD","LUDICROUS","FOREVER!","SHAREWARE"},
    {1995,2,17,"RISE OF","THE TRIAD","LUDICROUS","FOREVER!","FULL GAME"}
};
static int MenuBirthday_Find(int year,int month,int day) {
    for(int i=0;i<(int)(sizeof(menu_birthdays)/sizeof(menu_birthdays[0]));++i)
        if(year>menu_birthdays[i].year&&month==menu_birthdays[i].month&&day==menu_birthdays[i].day)return i;
    return -1;
}
static int MenuChristmas_IsActive(int month,int day) {
    return month==12&&day>=24&&day<=26;
}
enum {HOL_NEWYEAR,HOL_VALENTINE,HOL_FOOLS,HOL_EASTER,HOL_KINGS,
      HOL_LIBERATION,HOL_HALLOWEEN,HOL_SINTERKLAAS,HOL_CHRISTMAS,HOL_NEWYEARSEVE};
typedef struct {int month,day,color;const char *lines[6];} menu_holiday_t;
static const menu_holiday_t menu_holidays[]={
    {1,1,2,{"HAPPY","NEW YEAR!","NEW YEAR.","SAME","DEMONS!","RIP & TEAR"}},
    {2,14,6,{"HAPPY","VALENTINE","LOVE AT","FIRST","FIGHT!","<3"}},
    {4,1,5,{"PATCH","99.9","ALL DEMONS","REMOVED!","APRIL","FOOLS!"}},
    {0,0,3,{"HAPPY","EASTER!","HUNT EGGS.","THEN HUNT","DEMONS!","HOP TO IT!"}},
    {4,27,1,{"HAPPY","KING'S DAY","ORANGE","EVERYWHERE","LONG LIVE","THE KING!"}},
    {5,5,0,{"HAPPY","LIBERATION","DAY!","CELEBRATE","FREEDOM","TOGETHER"}},
    {10,31,1,{"HAPPY","HALLOWEEN","TRICKS,","TREATS &","DEMONS!","BOO!"}},
    {12,5,0,{"HAPPY","SINTERKLAAS","GIFTS &","PEPERNOTEN","FOR THE","DOOMGUY!"}},
    {12,25,3,{"MERRY","CHRISTMAS!","PEACE ON","EARTH","HELL IN","DOOM!"}},
    {12,31,2,{"HAPPY","NEW YEAR'S","EVE!","PIXEL","FIREWORKS","AT MIDNIGHT"}}
};
static const char *const *MenuHoliday_Lines(int holiday,int day){
    static const char *const eve[]={"CHRISTMAS","EVE!","PEACE ON","EARTH","HELL IN","DOOM!"};
    return holiday==HOL_CHRISTMAS&&day==24?eve:menu_holidays[holiday].lines;
}
/* Gregorian Easter (Meeus/Jones/Butcher). Easter Monday is celebrated too. */
static void MenuHoliday_Easter(int year,int *month,int *day){
    int a=year%19,b=year/100,c=year%100,d=b/4,e=b%4,f=(b+8)/25;
    int g=(b-f+1)/3,h=(19*a+b-d-g+15)%30,i=c/4,k=c%4;
    int l=(32+2*e+2*i-h-k)%7,m=(a+11*h+22*l)/451;
    int value=h+l-7*m+114;*month=value/31;*day=value%31+1;
}
/* Sunday = 0. Calendar calculations never consult or change the system clock. */
static int MenuHoliday_Weekday(int year,int month,int day){
    static const int offsets[]={0,3,2,5,0,3,5,1,4,6,2,4};
    if(month<3)--year;
    return (year+year/4-year/100+year/400+offsets[month-1]+day)%7;
}
static int MenuHoliday_Find(int year,int month,int day,unsigned alternate){
    int found[10],count=0;
    if(year<1583||year>9999||month<1||month>12||day<1||day>31)return -1;
    for(int n=0;n<10;++n){
        int match=month==menu_holidays[n].month&&day==menu_holidays[n].day;
        if(n==HOL_EASTER){
            int m,d;MenuHoliday_Easter(year,&m,&d);
            match=month==m&&day==d;
            if(++d>(m==3?31:30)){d=1;++m;}
            match|=month==m&&day==d;
        }else if(n==HOL_KINGS){
            int observed=MenuHoliday_Weekday(year,4,27)==0?26:27;
            match=month==4&&day==observed;
        }else if(n==HOL_CHRISTMAS)match=MenuChristmas_IsActive(month,day);
        if(match)found[count++]=n;
    }
    return count?found[alternate%(unsigned)count]:-1;
}
#endif
