#include <stdio.h>
#include "../linuxdoom-1.10/m_birthdays.h"
#define CHECK(x) do {if(!(x)){fprintf(stderr,"Birthday check failed: %s\n",#x);return 1;}}while(0)
int main(void){
    CHECK(MenuBirthday_Find(2026,12,10)==0);
    CHECK(2026-menu_birthdays[0].year==33);
    CHECK(MenuBirthday_Find(2027,12,10)==0);
    CHECK(2027-menu_birthdays[0].year==34);
    CHECK(MenuBirthday_Find(2026,9,30)==1);
    CHECK(2027-menu_birthdays[1].year==33);
    CHECK(MenuBirthday_Find(2026,1,29)==2);
    CHECK(2026-menu_birthdays[2].year==30);
    CHECK(MenuBirthday_Find(2026,12,21)==3);
    CHECK(2026-menu_birthdays[3].year==32);
    CHECK(MenuBirthday_Find(2026,12,9)==-1);
    CHECK(MenuBirthday_Find(2026,12,11)==-1);
    CHECK(MenuBirthday_Find(2026,9,29)==-1);
    CHECK(MenuBirthday_Find(2026,10,1)==-1);
    CHECK(MenuBirthday_Find(2026,4,19)==-1); /* Duke retail is not a second birthday. */
    CHECK(MenuBirthday_Find(2026,2,17)==-1); /* ROTT registered edition, likewise. */
    CHECK(MenuBirthday_Find(1992,12,10)==-1);
    CHECK(MenuBirthday_Find(1993,12,10)==-1);
    CHECK(MenuBirthday_Find(2026,0,10)==-1);
    CHECK(MenuBirthday_Find(2026,12,0)==-1);
    puts("PASS birthday dates, ages, year rollover and inactive dates");
    return 0;
}
