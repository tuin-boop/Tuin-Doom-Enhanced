#ifndef DOOM_MENU_BIRTHDAYS_H
#define DOOM_MENU_BIRTHDAYS_H

/* Original public releases (including shareware), not later retail editions.
   Duke: 3D Realms' "Duke Nukem 3D Turns Five!", January 29, 2001.
   ROTT: https://joesiegler.blog/2020/11/my-story-of-3d-realms-apogee-part-iii/ */
typedef struct {
    int year,month,day;
    const char *name,*second,*cheer,*cheer_second;
} menu_birthday_t;
static const menu_birthday_t menu_birthdays[]={
    {1993,12,10,"DOOM","","STILL","RIPPING!"},
    {1994,9,30,"DOOM II","","HELL ON","EARTH!"},
    {1996,1,29,"DUKE NUKEM","3D","HAIL TO","THE KING!"},
    {1994,12,21,"RISE OF","THE TRIAD","LUDICROUS","FOREVER!"}
};
static int MenuBirthday_Find(int year,int month,int day) {
    for(int i=0;i<(int)(sizeof(menu_birthdays)/sizeof(menu_birthdays[0]));++i)
        if(year>menu_birthdays[i].year&&month==menu_birthdays[i].month&&day==menu_birthdays[i].day)return i;
    return -1;
}
#endif
