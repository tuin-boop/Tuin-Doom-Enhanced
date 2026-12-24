#include <stdio.h>
#include <string.h>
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
    CHECK(MenuBirthday_Find(2026,2,17)==4);
    CHECK(2026-menu_birthdays[4].year==31);
    CHECK(MenuBirthday_Find(2027,2,17)==4);
    CHECK(2027-menu_birthdays[4].year==32);
    CHECK(!strcmp(menu_birthdays[3].edition,"SHAREWARE"));
    CHECK(!strcmp(menu_birthdays[4].edition,"FULL GAME"));
    CHECK(MenuBirthday_Find(2026,2,16)==-1);
    CHECK(MenuBirthday_Find(2026,2,18)==-1);
    CHECK(MenuBirthday_Find(1995,2,17)==-1);
    CHECK(MenuBirthday_Find(1992,12,10)==-1);
    CHECK(MenuBirthday_Find(1993,12,10)==-1);
    CHECK(MenuBirthday_Find(2026,0,10)==-1);
    CHECK(MenuBirthday_Find(2026,12,0)==-1);
    CHECK(MenuChristmas_IsActive(12,24));
    CHECK(!strcmp(MenuHoliday_Lines(HOL_CHRISTMAS,24)[0],"CHRISTMAS"));
    CHECK(!strcmp(MenuHoliday_Lines(HOL_CHRISTMAS,24)[1],"EVE!"));
    CHECK(!strcmp(MenuHoliday_Lines(HOL_CHRISTMAS,25)[0],"MERRY"));
    CHECK(!strcmp(MenuHoliday_Lines(HOL_CHRISTMAS,26)[1],"CHRISTMAS!"));
    CHECK(MenuChristmas_IsActive(12,25));
    CHECK(MenuChristmas_IsActive(12,26));
    CHECK(!MenuChristmas_IsActive(12,23));
    CHECK(!MenuChristmas_IsActive(12,27));
    CHECK(!MenuChristmas_IsActive(11,25));
    CHECK(MenuHoliday_Find(2027,1,1,0)==HOL_NEWYEAR);
    CHECK(MenuHoliday_Find(2027,2,14,0)==HOL_VALENTINE);
    CHECK(MenuHoliday_Find(2027,4,1,0)==HOL_FOOLS);
    CHECK(MenuHoliday_Find(2026,4,5,0)==HOL_EASTER);
    CHECK(MenuHoliday_Find(2026,4,6,0)==HOL_EASTER);
    CHECK(MenuHoliday_Find(2027,3,28,0)==HOL_EASTER);
    CHECK(MenuHoliday_Find(2027,3,29,0)==HOL_EASTER);
    CHECK(MenuHoliday_Find(2028,4,16,0)==HOL_EASTER);
    CHECK(MenuHoliday_Find(1818,3,22,0)==HOL_EASTER);
    CHECK(MenuHoliday_Find(2038,4,25,0)==HOL_EASTER);
    CHECK(MenuHoliday_Find(2024,4,1,0)==HOL_FOOLS);
    CHECK(MenuHoliday_Find(2024,4,1,1)==HOL_EASTER);
    CHECK(MenuHoliday_Find(2025,4,26,0)==HOL_KINGS);
    CHECK(MenuHoliday_Find(2025,4,27,0)==-1);
    CHECK(MenuHoliday_Find(2026,4,27,0)==HOL_KINGS);
    CHECK(MenuHoliday_Find(2026,4,26,0)==-1);
    CHECK(MenuHoliday_Find(2027,5,5,0)==HOL_LIBERATION);
    CHECK(MenuHoliday_Find(2027,10,31,0)==HOL_HALLOWEEN);
    CHECK(MenuHoliday_Find(2027,12,5,0)==HOL_SINTERKLAAS);
    CHECK(MenuHoliday_Find(2027,12,24,0)==HOL_CHRISTMAS);
    CHECK(MenuHoliday_Find(2027,12,25,0)==HOL_CHRISTMAS);
    CHECK(MenuHoliday_Find(2027,12,26,0)==HOL_CHRISTMAS);
    CHECK(MenuHoliday_Find(2027,12,31,0)==HOL_NEWYEARSEVE);
    CHECK(MenuHoliday_Find(2027,12,23,0)==-1);
    CHECK(MenuHoliday_Find(2027,12,27,0)==-1);
    CHECK(MenuHoliday_Find(2027,0,1,0)==-1);
    CHECK(MenuHoliday_Find(2027,1,0,0)==-1);
    CHECK(MenuHoliday_Find(0,1,1,0)==-1);
    puts("PASS birthday ages, all ten holidays, Easter/Monday, King's Day exception, overlapping dates and inactive dates");
    return 0;
}
