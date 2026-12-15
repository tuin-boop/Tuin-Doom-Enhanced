// Generated from FluidWeapons.pk3 SHA256 de1fc6cdc1fa531a37b1e77ea7e2324bc714e53100d19657fd341ac239cff7dc. Do not edit.
int plasmaLabel(const std::string& name)const{
if(name=="PushingMuzzle")return 0;
if(name=="PushingMuzzleHold")return 11;
if(name=="PushedMuzzle")return 37;
if(name=="GunInsertMuzzle")return 113;
return -1;}
void plasmaAction(int state){switch(state){
case 0: {
interpolateMuzzle = 1;

				pivot(handId(), 1, 0);
				offset(handId(), 0, 70);
				scale(handId(), .9, .9);
}break;
case 1: {
offset(handId(), 2, -3, WOF_ADD);
				scale(handId(), -.025, -.025, WOF_ADD);
				flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
}break;
case 2: {
offset(handId(), 2, -3, WOF_ADD);
				scale(handId(), -.025, -.025, WOF_ADD);
				flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
}break;
case 3: {
move(bodyId(), 0, 0);
				ps(bodyId()).rotation *= .3;

				move(handId(), 110, 0, .75);
				ps(handId()).scale = Vec(.7,.7)+(ps(handId()).scale-Vec(.7,.7))*.7;
				ps(handId()).rotation = -40+(ps(handId()).rotation+40)*.8;
				flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
}break;
case 4: {
move(bodyId(), 0, 0);
				ps(bodyId()).rotation *= .3;

				move(handId(), 110, 0, .75);
				ps(handId()).scale = Vec(.7,.7)+(ps(handId()).scale-Vec(.7,.7))*.7;
				ps(handId()).rotation = -40+(ps(handId()).rotation+40)*.8;
				flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
}break;
case 5: {
move(bodyId(), 0, 0);
				ps(bodyId()).rotation *= .3;

				move(handId(), 110, 0, .75);
				ps(handId()).scale = Vec(.7,.7)+(ps(handId()).scale-Vec(.7,.7))*.7;
				ps(handId()).rotation = -40+(ps(handId()).rotation+40)*.8;
				flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
}break;
case 6: {
move(bodyId(), 0, 0);
				ps(bodyId()).rotation *= .3;

				move(handId(), 110, 0, .75);
				ps(handId()).scale = Vec(.7,.7)+(ps(handId()).scale-Vec(.7,.7))*.7;
				ps(handId()).rotation = -40+(ps(handId()).rotation+40)*.8;
				flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
}break;
case 7: {
move(bodyId(), 0, 0);
				ps(bodyId()).rotation *= .3;

				move(handId(), 110, 0, .75);
				ps(handId()).scale = Vec(.7,.7)+(ps(handId()).scale-Vec(.7,.7))*.7;
				ps(handId()).rotation = -40+(ps(handId()).rotation+40)*.8;
				flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
}break;
case 8: {
move(bodyId(), 0, 0);
				ps(bodyId()).rotation *= .3;

				move(handId(), 110, 0, .75);
				ps(handId()).scale = Vec(.7,.7)+(ps(handId()).scale-Vec(.7,.7))*.7;
				ps(handId()).rotation = -40+(ps(handId()).rotation+40)*.8;
				flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
}break;
case 9: {
move(bodyId(), 0, 0);
				ps(bodyId()).rotation *= .3;

				move(handId(), 110, 0, .75);
				ps(handId()).scale = Vec(.7,.7)+(ps(handId()).scale-Vec(.7,.7))*.7;
				ps(handId()).rotation = -40+(ps(handId()).rotation+40)*.8;
				flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
}break;
case 10: {
overlay(hand2(), "PushingMuzzleHold");
}break;
case 11: {
pivot(muzzleId(), .5, 1);

				offset(hand2(), ps(muzzleId()).x, ps(muzzleId()).y + 6);
				pivot(hand2(), 1, 0);
				scale(hand2(), .7, .7);
				rotate(hand2(), -25);
}break;
case 12: {
muzzle += random(0, 1);
}break;
case 13: {
muzzle *= 1.1;
				offset(hand2(), ps(muzzleId()).x + 1, ps(muzzleId()).y + 7, WOF_INTERPOLATE);
				flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
}break;
case 14: {
muzzle *= 1.1;
				offset(hand2(), ps(muzzleId()).x + 1, ps(muzzleId()).y + 7, WOF_INTERPOLATE);
				flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
}break;
case 15: {
offset(hand2(), ps(muzzleId()).x + 1, ps(muzzleId()).y + 7, WOF_INTERPOLATE);
				flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
}break;
case 16: {
offset(hand2(), ps(muzzleId()).x + 1, ps(muzzleId()).y + 7, WOF_INTERPOLATE);
				flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
}break;
case 17: {
offset(hand2(), ps(muzzleId()).x + 1, ps(muzzleId()).y + 7, WOF_INTERPOLATE);
				flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
}break;
case 18: {
muzzle = 6+(muzzle-6)*.8;
				offset(hand2(), ps(muzzleId()).x + 1, ps(muzzleId()).y + 7, WOF_INTERPOLATE);
				flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
}break;
case 19: {
muzzle = 6+(muzzle-6)*.8;
				offset(hand2(), ps(muzzleId()).x + 1, ps(muzzleId()).y + 7, WOF_INTERPOLATE);
				flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
}break;
case 20: {
muzzle = 6+(muzzle-6)*.8;
				offset(hand2(), ps(muzzleId()).x + 1, ps(muzzleId()).y + 7, WOF_INTERPOLATE);
				flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
}break;
case 21: {
misc = 0;
}break;
case 22: {
muzzle = 6+(muzzle-6)*.8;
				[&](){auto arg0=bodyId();auto arg1=random(-.3, .3);auto arg2=random(0, .4);auto arg3=WOF_INTERPOLATE;return offset(arg0,arg1,arg2,arg3);}();
				offset(hand2(), ps(muzzleId()).x + 1, ps(muzzleId()).y + 7, WOF_INTERPOLATE);
				flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);



				misc += .1;
				if(clock%int(6-misc*2)==0)[&](){auto arg0="Holding";auto arg1=random(.3, .8);auto arg2=(misc*.3+random(.1, .15))*1.0;return sound(arg0,arg1,arg2);}();
}break;
case 23: {
muzzle = 6+(muzzle-6)*.8;
				[&](){auto arg0=bodyId();auto arg1=random(-.3, .3);auto arg2=random(0, .4);auto arg3=WOF_INTERPOLATE;return offset(arg0,arg1,arg2,arg3);}();
				offset(hand2(), ps(muzzleId()).x + 1, ps(muzzleId()).y + 7, WOF_INTERPOLATE);
				flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);



				misc += .1;
				if(clock%int(6-misc*2)==0)[&](){auto arg0="Holding";auto arg1=random(.3, .8);auto arg2=(misc*.3+random(.1, .15))*1.0;return sound(arg0,arg1,arg2);}();
}break;
case 24: {
muzzle = 6+(muzzle-6)*.8;
				[&](){auto arg0=bodyId();auto arg1=random(-.3, .3);auto arg2=random(0, .4);auto arg3=WOF_INTERPOLATE;return offset(arg0,arg1,arg2,arg3);}();
				offset(hand2(), ps(muzzleId()).x + 1, ps(muzzleId()).y + 7, WOF_INTERPOLATE);
				flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);



				misc += .1;
				if(clock%int(6-misc*2)==0)[&](){auto arg0="Holding";auto arg1=random(.3, .8);auto arg2=(misc*.3+random(.1, .15))*1.0;return sound(arg0,arg1,arg2);}();
}break;
case 25: {
muzzle = 6+(muzzle-6)*.8;
				[&](){auto arg0=bodyId();auto arg1=random(-.3, .3);auto arg2=random(0, .4);auto arg3=WOF_INTERPOLATE;return offset(arg0,arg1,arg2,arg3);}();
				offset(hand2(), ps(muzzleId()).x + 1, ps(muzzleId()).y + 7, WOF_INTERPOLATE);
				flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);



				misc += .1;
				if(clock%int(6-misc*2)==0)[&](){auto arg0="Holding";auto arg1=random(.3, .8);auto arg2=(misc*.3+random(.1, .15))*1.0;return sound(arg0,arg1,arg2);}();
}break;
case 26: {
muzzle = 6+(muzzle-6)*.8;
				[&](){auto arg0=bodyId();auto arg1=random(-.3, .3);auto arg2=random(0, .4);auto arg3=WOF_INTERPOLATE;return offset(arg0,arg1,arg2,arg3);}();
				offset(hand2(), ps(muzzleId()).x + 1, ps(muzzleId()).y + 7, WOF_INTERPOLATE);
				flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);



				misc += .1;
				if(clock%int(6-misc*2)==0)[&](){auto arg0="Holding";auto arg1=random(.3, .8);auto arg2=(misc*.3+random(.1, .15))*1.0;return sound(arg0,arg1,arg2);}();
}break;
case 27: {
muzzle = 6+(muzzle-6)*.8;
				[&](){auto arg0=bodyId();auto arg1=random(-.3, .3);auto arg2=random(0, .4);auto arg3=WOF_INTERPOLATE;return offset(arg0,arg1,arg2,arg3);}();
				offset(hand2(), ps(muzzleId()).x + 1, ps(muzzleId()).y + 7, WOF_INTERPOLATE);
				flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);



				misc += .1;
				if(clock%int(6-misc*2)==0)[&](){auto arg0="Holding";auto arg1=random(.3, .8);auto arg2=(misc*.3+random(.1, .15))*1.0;return sound(arg0,arg1,arg2);}();
}break;
case 28: {
muzzle = 6+(muzzle-6)*.8;
				[&](){auto arg0=bodyId();auto arg1=random(-.3, .3);auto arg2=random(0, .4);auto arg3=WOF_INTERPOLATE;return offset(arg0,arg1,arg2,arg3);}();
				offset(hand2(), ps(muzzleId()).x + 1, ps(muzzleId()).y + 7, WOF_INTERPOLATE);
				flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);



				misc += .1;
				if(clock%int(6-misc*2)==0)[&](){auto arg0="Holding";auto arg1=random(.3, .8);auto arg2=(misc*.3+random(.1, .15))*1.0;return sound(arg0,arg1,arg2);}();
}break;
case 29: {
muzzle = 6+(muzzle-6)*.8;
				[&](){auto arg0=bodyId();auto arg1=random(-.3, .3);auto arg2=random(0, .4);auto arg3=WOF_INTERPOLATE;return offset(arg0,arg1,arg2,arg3);}();
				offset(hand2(), ps(muzzleId()).x + 1, ps(muzzleId()).y + 7, WOF_INTERPOLATE);
				flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);



				misc += .1;
				if(clock%int(6-misc*2)==0)[&](){auto arg0="Holding";auto arg1=random(.3, .8);auto arg2=(misc*.3+random(.1, .15))*1.0;return sound(arg0,arg1,arg2);}();
}break;
case 30: {

}break;
case 31: {
muzzle = 8;
				offset(bodyId(), 0, 3, WOF_ADD);
				offset(muzzleId(), 0, 3, WOF_ADD);
				offset(hand2(), ps(muzzleId()).x + 1, ps(muzzleId()).y + 7, WOF_INTERPOLATE);
				flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);

				misc += .1;
				[&](){auto arg0="Holding";auto arg1=random(0, .8);auto arg2=(misc*.3+random(.1, .15))*1.0;return sound(arg0,arg1,arg2);}();
}break;
case 32: {
muzzle = 8;
				offset(bodyId(), 0, 3, WOF_ADD);
				offset(muzzleId(), 0, 3, WOF_ADD);
				offset(hand2(), ps(muzzleId()).x + 1, ps(muzzleId()).y + 7, WOF_INTERPOLATE);
				flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);

				misc += .1;
				[&](){auto arg0="Holding";auto arg1=random(0, .8);auto arg2=(misc*.3+random(.1, .15))*1.0;return sound(arg0,arg1,arg2);}();
}break;
case 33: {
muzzle = 8;
				offset(hand2(), ps(muzzleId()).x + 1, ps(muzzleId()).y + 7, WOF_INTERPOLATE);
				flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
}break;
case 34: {
muzzle = 8;
				offset(hand2(), ps(muzzleId()).x + 1, ps(muzzleId()).y + 7, WOF_INTERPOLATE);
				flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
}break;
case 35: {
muzzle = 8;
				offset(hand2(), ps(muzzleId()).x + 1, ps(muzzleId()).y + 7, WOF_INTERPOLATE);
				flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
}break;
case 36: {
clear(hand2(), hand2());
				overlay(handId(), "PushedMuzzle");
}break;
case 37: {
pivot(handId(), 1, 0);
				offset(handId(), 90, 30);
				scale(handId(), .7, .7);
				rotate(handId(), -40);



				interpolateMuzzle = 2;
				offset(muzzleId(), 0, -12, WOF_ADD);
				scale(muzzleId(), -.05, -.05, WOF_ADD);

				offset(bodyId(), 0, -3, WOF_ADD);

				[&](){auto arg0="Threw";auto arg1=random(.5, .8);auto arg2=random(3.6, 4.1)*1.0;return sound(arg0,arg1,arg2);}();
}break;
case 38: {
offset(handId(), -8, -14, WOF_ADD);
				rotate(handId(), 2, WOF_ADD);
				flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);

				offset(muzzleId(), 0, -30, WOF_ADD);
				scale(muzzleId(), -.05, -.05, WOF_ADD);

				offset(bodyId(), 0, -7, WOF_ADD);
}break;
case 39: {
offset(handId(), -9, -6, WOF_ADD);
				rotate(handId(), 2, WOF_ADD);
				flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);

				offset(muzzleId(), 0, -14, WOF_ADD);
				scale(muzzleId(), -.1, -.1, WOF_ADD);

				offset(bodyId(), 0, -3.5, WOF_ADD);
}break;
case 40: {
offset(handId(), -7, -1, WOF_ADD);
				rotate(handId(), 2, WOF_ADD);
				flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);

				offset(muzzleId(), irandom(-2, 2), -4, WOF_ADD);
				scale(muzzleId(), -.075, -.075, WOF_ADD);
				rotate(muzzleId(), -ps(muzzleId()).x, WOF_INTERPOLATE);

				offset(bodyId(), 0, -1, WOF_ADD);
}break;
case 41: {
offset(handId(), -7, 4, WOF_ADD);
				rotate(handId(), 4, WOF_ADD);
				flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);

				offset(muzzleId(), ps(muzzleId()).x*.5, 1, WOF_ADD);
				scale(muzzleId(), -.05, -.05, WOF_ADD);
				rotate(muzzleId(), -ps(muzzleId()).x, WOF_INTERPOLATE);

				offset(bodyId(), 0, 2, WOF_ADD);
}break;
case 42: {
offset(handId(), -9, 6, WOF_ADD);
				rotate(handId(), 6, WOF_ADD);
				flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);

				offset(muzzleId(), ps(muzzleId()).x*.25, 2, WOF_ADD);
				scale(muzzleId(), -.05, -.05, WOF_ADD);
				rotate(muzzleId(), -ps(muzzleId()).x, WOF_INTERPOLATE);

				ps(bodyId()).y *= .7;
}break;
case 43: {
offset(handId(), -13, 17, WOF_ADD);
				rotate(handId(), 12, WOF_ADD);
				scale(handId(), .025, .025, WOF_ADD);
				flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);

				offset(muzzleId(), ps(muzzleId()).x*.25, 3, WOF_ADD);
				scale(muzzleId(), -.05, -.05, WOF_ADD);
				rotate(muzzleId(), -ps(muzzleId()).x, WOF_INTERPOLATE);


				ps(bodyId()).y *= .7;
}break;
case 44: {
offset(handId(), -13, 17, WOF_ADD);
				rotate(handId(), 12, WOF_ADD);
				scale(handId(), .025, .025, WOF_ADD);
				flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);

				offset(muzzleId(), ps(muzzleId()).x*.25, 3, WOF_ADD);
				scale(muzzleId(), -.05, -.05, WOF_ADD);
				rotate(muzzleId(), -ps(muzzleId()).x, WOF_INTERPOLATE);


				ps(bodyId()).y *= .7;
}break;
case 45: {
offset(handId(), -13, 17, WOF_ADD);
				rotate(handId(), 12, WOF_ADD);
				scale(handId(), .025, .025, WOF_ADD);
				flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);

				offset(muzzleId(), ps(muzzleId()).x*.25, 6, WOF_ADD);
				scale(muzzleId(), -.05, -.05, WOF_ADD);
				rotate(muzzleId(), -ps(muzzleId()).x, WOF_INTERPOLATE);


				ps(bodyId()).y *= .7;
}break;
case 46: {
offset(handId(), -13, 17, WOF_ADD);
				rotate(handId(), 12, WOF_ADD);
				scale(handId(), .025, .025, WOF_ADD);
				flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);

				offset(muzzleId(), ps(muzzleId()).x*.25, 6, WOF_ADD);
				scale(muzzleId(), -.05, -.05, WOF_ADD);
				rotate(muzzleId(), -ps(muzzleId()).x, WOF_INTERPOLATE);


				ps(bodyId()).y *= .7;
}break;
case 47: {
set(bodyId(), label("GunInsertMuzzle"));
}break;
case 48: {
offset(handId(), -13, 17, WOF_ADD);
				rotate(handId(), 12, WOF_ADD);
				scale(handId(), .025, .025, WOF_ADD);
				flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);

				offset(muzzleId(), ps(muzzleId()).x*.25, 10, WOF_ADD);
				scale(muzzleId(), -.1, -.1, WOF_ADD);
				rotate(muzzleId(), -ps(muzzleId()).x, WOF_INTERPOLATE);


				ps(bodyId()).y *= .7;
}break;
case 49: {
offset(handId(), -13, 17, WOF_ADD);
				rotate(handId(), 12, WOF_ADD);
				scale(handId(), .025, .025, WOF_ADD);
				flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);

				offset(muzzleId(), ps(muzzleId()).x*.25, 10, WOF_ADD);
				scale(muzzleId(), -.1, -.1, WOF_ADD);
				rotate(muzzleId(), -ps(muzzleId()).x, WOF_INTERPOLATE);


				ps(bodyId()).y *= .7;
}break;
case 50: {
offset(handId(), -13, 17, WOF_ADD);
				rotate(handId(), 12, WOF_ADD);
				scale(handId(), .025, .025, WOF_ADD);
				flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);

				offset(muzzleId(), ps(muzzleId()).x*.25, 10, WOF_ADD);
				scale(muzzleId(), -.1, -.1, WOF_ADD);
				rotate(muzzleId(), -ps(muzzleId()).x, WOF_INTERPOLATE);


				ps(bodyId()).y *= .7;
}break;
case 51: {
offset(handId(), -13, 17, WOF_ADD);
				rotate(handId(), 12, WOF_ADD);
				scale(handId(), .025, .025, WOF_ADD);
				flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);

				offset(muzzleId(), ps(muzzleId()).x*.25, 10, WOF_ADD);
				scale(muzzleId(), -.1, -.1, WOF_ADD);
				rotate(muzzleId(), -ps(muzzleId()).x, WOF_INTERPOLATE);


				ps(bodyId()).y *= .7;
}break;
case 52: {
offset(handId(), -13, 17, WOF_ADD);
				rotate(handId(), 12, WOF_ADD);
				scale(handId(), .025, .025, WOF_ADD);
				flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);

				offset(muzzleId(), ps(muzzleId()).x*.25, 10, WOF_ADD);
				scale(muzzleId(), -.1, -.1, WOF_ADD);
				rotate(muzzleId(), -ps(muzzleId()).x, WOF_INTERPOLATE);


				ps(bodyId()).y *= .7;
}break;
case 53: {

}break;
case 54: {
pivot(handId(), .65, .1);
				pivot(muzzleId(), .5, .5);

				scale(handId(), .7, .7);
				scale(muzzleId(), 1, 1);

				offset(handId(), 40, 90);
				rotate(handId(), -50);
				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
				flags(muzzleId(), PSPF_INTERPOLATE, false);
}break;
case 55: {
offset(handId(), 2, -11, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
				flags(muzzleId(), PSPF_INTERPOLATE, !ps(muzzleId()).firstTic);
}break;
case 56: {
offset(handId(), 2, -11, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
				flags(muzzleId(), PSPF_INTERPOLATE, !ps(muzzleId()).firstTic);
}break;
case 57: {
offset(handId(), 2, -11, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
				flags(muzzleId(), PSPF_INTERPOLATE, !ps(muzzleId()).firstTic);
}break;
case 58: {
offset(handId(), 2, -11, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
				flags(muzzleId(), PSPF_INTERPOLATE, !ps(muzzleId()).firstTic);
}break;
case 59: {
offset(handId(), 2, -11, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
				flags(muzzleId(), PSPF_INTERPOLATE, !ps(muzzleId()).firstTic);
}break;
case 60: {
offset(handId(), 2, -11, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
				flags(muzzleId(), PSPF_INTERPOLATE, !ps(muzzleId()).firstTic);
}break;
case 61: {
rotate(handId(), 2, WOF_ADD);
				offset(handId(), 2, -6, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
}break;
case 62: {
rotate(handId(), 2, WOF_ADD);
				offset(handId(), 2, -6, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
}break;
case 63: {
rotate(handId(), 2, WOF_ADD);
				offset(handId(), -1, -2, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
}break;
case 64: {
rotate(handId(), 2, WOF_ADD);
				offset(handId(), -1, -2, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
}break;
case 65: {
rotate(handId(), 1, WOF_ADD);
				offset(handId(), -1, 0, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
}break;
case 66: {
rotate(handId(), 2, WOF_ADD);
				offset(handId(), -2, 5, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
}break;
case 67: {
rotate(handId(), 2, WOF_ADD);
				offset(handId(), -3, 10, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
}break;
case 68: {
rotate(handId(), 2, WOF_ADD);
				offset(handId(), -3, 10, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
}break;
case 69: {
offset(handId(), -3, 6, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
}break;
case 70: {
offset(handId(), -2, 3, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
}break;
case 71: {
offset(handId(), -1, 1, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
}break;
case 72: {
offset(handId(), 1, -1, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
}break;
case 73: {
offset(handId(), 1, -4, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
}break;
case 74: {
offset(handId(), 1, -2, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
}break;
case 75: {

}break;
case 76: {
offset(handId(), 2, -2, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
}break;
case 77: {
offset(handId(), 4, -4, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
}break;
case 78: {
offset(handId(), 4, -4, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
}break;
case 79: {
offset(handId(), 4, -4, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
}break;
case 80: {
offset(handId(), 4, -4, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
}break;
case 81: {
offset(handId(), 4, -4, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
}break;
case 82: {
offset(handId(), 4, -4, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
}break;
case 83: {
rotate(handId(), 0, WOF_ADD);
				offset(handId(), 4, -2, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
}break;
case 84: {
rotate(handId(), 0, WOF_ADD);
				offset(handId(), 4, -2, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
}break;
case 85: {
rotate(handId(), -1, WOF_ADD);
				offset(handId(), 4, 0, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
}break;
case 86: {
rotate(handId(), -1, WOF_ADD);
				offset(handId(), 4, 0, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
}break;
case 87: {
rotate(handId(), -2, WOF_ADD);
				offset(handId(), 4, 3, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
}break;
case 88: {
rotate(handId(), -2, WOF_ADD);
				offset(handId(), 2, 4, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
}break;
case 89: {
rotate(handId(), -2, WOF_ADD);
				offset(handId(), 2, 4, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
}break;
case 90: {
rotate(handId(), -2, WOF_ADD);
				offset(handId(), 2, 4, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
}break;
case 91: {
[&](){auto arg0="Insert";auto arg1=random(.1, 1);auto arg2=random(1.1, 1.3)*1.0;return sound(arg0,arg1,arg2);}();

				[&](){auto arg0=bodyId();auto arg1=1*random(0, 1);auto arg2=2*random(.5, 1);auto arg3=WOF_ADD;return offset(arg0,arg1,arg2,arg3);}();
				rotate(handId(), -1, WOF_ADD);
				offset(handId(), 0, 1, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);



				duration(irandom(0, 4));
}break;
case 92: {
rotate(handId(), 1, WOF_ADD);

				rotate(muzzleId(), ps(handId()).rotation +60);

				duration(irandom(0, 1));
}break;
case 93: {
rotate(handId(), 1, WOF_ADD);

				rotate(muzzleId(), ps(handId()).rotation +60);

				duration(irandom(0, 1));
}break;
case 94: {
duration(irandom(0, 2));
}break;
case 95: {
offset(handId(), 1, 1, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);

				duration(irandom(0, 1)*4);
}break;
case 96: {
rotate(handId(), -2, WOF_ADD);

				rotate(muzzleId(), ps(handId()).rotation +60);

				duration(irandom(0, 1));
}break;
case 97: {
rotate(handId(), -2, WOF_ADD);

				rotate(muzzleId(), ps(handId()).rotation +60);

				duration(irandom(0, 1));
}break;
case 98: {
duration(irandom(0, 2));
}break;
case 99: {
offset(handId(), 0, 2, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);

				duration(irandom(0, 1));
}break;
case 100: {
offset(handId(), 0, 2, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);

				duration(irandom(0, 1));
}break;
case 101: {
set(bodyId(), ps(bodyId()).pc+1);
				[&](){auto arg0="Insert";auto arg1=random(0, .6);auto arg2=random(.3, .5)*1.0;return sound(arg0,arg1,arg2);}();
}break;
case 102: {
offset(handId(), 1, 2, WOF_ADD);
				ps(handId()).rotation = (ps(bodyId()).rotation-60)+(ps(handId()).rotation-(ps(bodyId()).rotation-60))*.5;

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);

				duration(irandom(0, 1));
				if(ps(current).tics<1){
					set(bodyId(), ps(bodyId()).pc+1);
				}
}break;
case 103: {
offset(handId(), 1, 2, WOF_ADD);
				ps(handId()).rotation = (ps(bodyId()).rotation-60)+(ps(handId()).rotation-(ps(bodyId()).rotation-60))*.5;

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);

				duration(irandom(0, 1));
				if(ps(current).tics<1){
					set(bodyId(), ps(bodyId()).pc+1);
				}
}break;
case 104: {
sound("Pushing",1,random(1.2, 1.4)*1.0);
}break;
case 105: {
offset(handId(), 2, 4, WOF_ADD);
				ps(handId()).rotation = (ps(bodyId()).rotation-60)+(ps(handId()).rotation-(ps(bodyId()).rotation-60))*.5;

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
}break;
case 106: {
offset(handId(), 2, 4, WOF_ADD);
				ps(handId()).rotation = (ps(bodyId()).rotation-60)+(ps(handId()).rotation-(ps(bodyId()).rotation-60))*.5;

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
				rotate(muzzleId(), ps(handId()).rotation +60);
}break;
case 107: {
offset(handId(), 2, 8, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
}break;
case 108: {
offset(handId(), 2, 8, WOF_ADD);

				offset(muzzleId(), ps(handId()).x - 115, ps(handId()).y - 20);
}break;
case 109: {

}break;
case 110: {
offset(handId(), -5, 10, WOF_ADD);
}break;
case 111: {
offset(handId(), -5, 10, WOF_ADD);
}break;
case 112: {
offset(handId(), -5, 10, WOF_ADD);
}break;
case 113: {
rotate(bodyId(), .25, WOF_ADD);
				offset(bodyId(), -.5, 1, WOF_ADD);
}break;
case 114: {
rotate(bodyId(), .5, WOF_ADD);
				offset(bodyId(), -1, 1, WOF_ADD);
}break;
case 115: {
rotate(bodyId(), .5, WOF_ADD);
				offset(bodyId(), -2, 1, WOF_ADD);
}break;
case 116: {
rotate(bodyId(), .5, WOF_ADD);
				offset(bodyId(), -2, 1, WOF_ADD);
}break;
case 117: {
rotate(bodyId(), 1, WOF_ADD);
				offset(bodyId(), -2, 2, WOF_ADD);
}break;
case 118: {
rotate(bodyId(), 1, WOF_ADD);
				offset(bodyId(), -2, 2, WOF_ADD);
}break;
case 119: {
rotate(bodyId(), 1, WOF_ADD);
				offset(bodyId(), -2, 2, WOF_ADD);
}break;
case 120: {
rotate(bodyId(), 1, WOF_ADD);
				offset(bodyId(), -1, 2, WOF_ADD);
}break;
case 121: {
rotate(bodyId(), 1, WOF_ADD);
				offset(bodyId(), -1, 2, WOF_ADD);
}break;
case 122: {
rotate(bodyId(), 1, WOF_ADD);
				offset(bodyId(), 1, 2, WOF_ADD);
}break;
case 123: {
rotate(bodyId(), 1, WOF_ADD);
				offset(bodyId(), 3, 4, WOF_ADD);
}break;
case 124: {
move(bodyId(), 6, 33, .9);
				ps(bodyId()).rotation = 13+(ps(bodyId()).rotation-13)*.9;
}break;
case 125: {
[&](){auto arg0=bodyId();auto arg1=5+random(-1, 1);auto arg2=30+random(-1, 1);auto arg3=.8;return move(arg0,arg1,arg2,arg3);}();
}break;
case 126: {
[&](){auto arg0=bodyId();auto arg1=5+random(-1, 1);auto arg2=30+random(-1, 1);auto arg3=.8;return move(arg0,arg1,arg2,arg3);}();
}break;
case 127: {
[&](){auto arg0=bodyId();auto arg1=5+random(-1, 1);auto arg2=30+random(-1, 1);auto arg3=.8;return move(arg0,arg1,arg2,arg3);}();
}break;
case 128: {
[&](){auto arg0=bodyId();auto arg1=5+random(-1, 1);auto arg2=30+random(-1, 1);auto arg3=.8;return move(arg0,arg1,arg2,arg3);}();
}break;
case 129: {
[&](){auto arg0=bodyId();auto arg1=5+random(-1, 1);auto arg2=30+random(-1, 1);auto arg3=.8;return move(arg0,arg1,arg2,arg3);}();
}break;
case 130: {
[&](){auto arg0=bodyId();auto arg1=5+random(-1, 1);auto arg2=30+random(-1, 1);auto arg3=.8;return move(arg0,arg1,arg2,arg3);}();
}break;
case 131: {
offset(bodyId(), 9, 36, WOF_INTERPOLATE);
				offset(muzzleId(), 5, 8, WOF_ADD);
				sound("Pushed",1,random(2.1, 2.4)*1.0);
}break;
case 132: {
offset(bodyId(), .5, 1, WOF_ADD);
				offset(muzzleId(), .5, 1, WOF_ADD);
}break;
case 133: {
offset(bodyId(), -1, -1, WOF_ADD);
				offset(muzzleId(), -1, -3, WOF_ADD);
}break;
case 134: {
offset(bodyId(), -.5, -.5, WOF_ADD);
				offset(muzzleId(), -.5, -3, WOF_ADD);
}break;
case 135: {
offset(bodyId(), -2, -4, WOF_ADD);
				rotate(bodyId(), -2, WOF_ADD);

				offset(muzzleId(), 0, -4, WOF_ADD);
				rotate(muzzleId(), -2, WOF_ADD);
}break;
case 136: {
offset(bodyId(), -2, -4, WOF_ADD);
				rotate(bodyId(), -2, WOF_ADD);

				offset(muzzleId(), 0, -6, WOF_ADD);
				rotate(muzzleId(), -2, WOF_ADD);
}break;
case 137: {
offset(bodyId(), -1, -4, WOF_ADD);
				ps(bodyId()).rotation *= .6;

				offset(muzzleId(), 2, -4, WOF_ADD);
				rotate(muzzleId(), ps(bodyId()).rotation, WOF_INTERPOLATE);
}break;
case 138: {
offset(bodyId(), -1, -4, WOF_ADD);
				ps(bodyId()).rotation *= .6;

				offset(muzzleId(), 2, -4, WOF_ADD);
				rotate(muzzleId(), ps(bodyId()).rotation, WOF_INTERPOLATE);
}break;
case 139: {
offset(bodyId(), -1, -4, WOF_ADD);
				ps(bodyId()).rotation *= .6;

				offset(muzzleId(), 0, -4, WOF_ADD);
				rotate(muzzleId(), ps(bodyId()).rotation, WOF_INTERPOLATE);
}break;
case 140: {
offset(bodyId(), -1, -4, WOF_ADD);
				ps(bodyId()).rotation *= .6;

				offset(muzzleId(), 0, -4, WOF_ADD);
				rotate(muzzleId(), ps(bodyId()).rotation, WOF_INTERPOLATE);
}break;
case 141: {
offset(bodyId(), -1, -4, WOF_ADD);
				ps(bodyId()).rotation *= .6;

				offset(muzzleId(), 0, -4, WOF_ADD);
				rotate(muzzleId(), ps(bodyId()).rotation, WOF_INTERPOLATE);
}break;
case 142: {
move(bodyId(), 0, 0, .8);

				offset(muzzleId(), ps(bodyId()).x, ps(bodyId()).y, WOF_INTERPOLATE);

				ps(bodyId()).rotation = ps(muzzleId()).rotation = 0;

				pivot(bodyId(), .5, 1);
				pivot(muzzleId(), .5, 1);
}break;
case 143: {
move(bodyId(), 0, 0, .8);

				offset(muzzleId(), ps(bodyId()).x, ps(bodyId()).y, WOF_INTERPOLATE);

				ps(bodyId()).rotation = ps(muzzleId()).rotation = 0;

				pivot(bodyId(), .5, 1);
				pivot(muzzleId(), .5, 1);
}break;
case 144: {
move(bodyId(), 0, 0, .8);

				offset(muzzleId(), ps(bodyId()).x, ps(bodyId()).y, WOF_INTERPOLATE);

				ps(bodyId()).rotation = ps(muzzleId()).rotation = 0;

				pivot(bodyId(), .5, 1);
				pivot(muzzleId(), .5, 1);
}break;
case 145: {
move(bodyId(), 0, 0, .8);

				offset(muzzleId(), ps(bodyId()).x, ps(bodyId()).y, WOF_INTERPOLATE);

				ps(bodyId()).rotation = ps(muzzleId()).rotation = 0;

				pivot(bodyId(), .5, 1);
				pivot(muzzleId(), .5, 1);
}break;
case 146: {
move(bodyId(), 0, 0, .8);

				offset(muzzleId(), ps(bodyId()).x, ps(bodyId()).y, WOF_INTERPOLATE);

				ps(bodyId()).rotation = ps(muzzleId()).rotation = 0;

				pivot(bodyId(), .5, 1);
				pivot(muzzleId(), .5, 1);
}break;
case 147: {
move(bodyId(), 0, 0, .8);

				offset(muzzleId(), ps(bodyId()).x, ps(bodyId()).y, WOF_INTERPOLATE);

				ps(bodyId()).rotation = ps(muzzleId()).rotation = 0;

				pivot(bodyId(), .5, 1);
				pivot(muzzleId(), .5, 1);
}break;
case 148: {
move(bodyId(), 0, 0, .8);

				offset(muzzleId(), ps(bodyId()).x, ps(bodyId()).y, WOF_INTERPOLATE);

				ps(bodyId()).rotation = ps(muzzleId()).rotation = 0;

				pivot(bodyId(), .5, 1);
				pivot(muzzleId(), .5, 1);
}break;
case 149: {
move(bodyId(), 0, 0, .8);

				offset(muzzleId(), ps(bodyId()).x, ps(bodyId()).y, WOF_INTERPOLATE);

				ps(bodyId()).rotation = ps(muzzleId()).rotation = 0;

				pivot(bodyId(), .5, 1);
				pivot(muzzleId(), .5, 1);
}break;
case 150: {
move(bodyId(), 0, 0, .8);

				offset(muzzleId(), ps(bodyId()).x, ps(bodyId()).y, WOF_INTERPOLATE);

				ps(bodyId()).rotation = ps(muzzleId()).rotation = 0;

				pivot(bodyId(), .5, 1);
				pivot(muzzleId(), .5, 1);
}break;
case 151: {
move(bodyId(), 0, 0, .8);

				offset(muzzleId(), ps(bodyId()).x, ps(bodyId()).y, WOF_INTERPOLATE);

				ps(bodyId()).rotation = ps(muzzleId()).rotation = 0;

				pivot(bodyId(), .5, 1);
				pivot(muzzleId(), .5, 1);
}break;
case 152: {
muzzle = 0;
				interpolateMuzzle = 1;
				offset(bodyId(), 0, 0, WOF_INTERPOLATE);
				offset(muzzleId(), 0, 0, WOF_INTERPOLATE);
}break;
default:break;}}
static const Node* plasmaNodes(){static const Node nodes[]={
{"MRD1",'G',1,1,false},
{"####",'#',1,2,false},
{"####",'#',1,3,false},
{"####",'#',1,4,false},
{"####",'#',1,5,false},
{"####",'#',1,6,false},
{"####",'#',1,7,false},
{"####",'#',1,8,false},
{"####",'#',1,9,false},
{"####",'#',1,10,false},
{"####",'#',0,-1,false},
{"P1SH",'E',1,12,false},
{"####",'#',0,13,false},
{"####",'#',1,14,false},
{"####",'#',1,15,false},
{"####",'#',1,16,false},
{"####",'#',1,17,false},
{"####",'#',1,18,false},
{"####",'#',1,19,false},
{"####",'#',1,20,false},
{"####",'#',1,21,false},
{"####",'#',0,22,false},
{"####",'#',1,23,false},
{"####",'#',1,24,false},
{"####",'#',1,25,false},
{"####",'#',1,26,false},
{"####",'#',1,27,false},
{"####",'#',1,28,false},
{"####",'#',1,29,false},
{"####",'#',1,30,false},
{"####",'#',0,31,false},
{"####",'#',1,32,false},
{"####",'#',1,33,false},
{"####",'#',1,34,false},
{"####",'#',1,35,false},
{"####",'#',1,36,false},
{"####",'#',1,-1,false},
{"MRD1",'G',1,38,false},
{"####",'#',1,39,false},
{"####",'#',1,40,false},
{"####",'#',1,41,false},
{"####",'#',1,42,false},
{"####",'#',1,43,false},
{"####",'#',1,44,false},
{"####",'#',1,45,false},
{"####",'#',1,46,false},
{"####",'#',1,47,false},
{"####",'#',0,48,false},
{"####",'#',1,49,false},
{"####",'#',1,50,false},
{"####",'#',1,51,false},
{"####",'#',1,52,false},
{"####",'#',1,53,false},
{"TNT1",'A',7,54,false},
{"MRD1",'G',1,55,false},
{"####",'#',1,56,false},
{"####",'#',1,57,false},
{"####",'#',1,58,false},
{"####",'#',1,59,false},
{"####",'#',1,60,false},
{"####",'#',1,61,false},
{"####",'#',1,62,false},
{"####",'#',1,63,false},
{"####",'#',1,64,false},
{"####",'#',1,65,false},
{"####",'#',1,66,false},
{"####",'#',1,67,false},
{"####",'#',1,68,false},
{"####",'#',1,69,false},
{"####",'#',1,70,false},
{"####",'#',1,71,false},
{"####",'#',1,72,false},
{"####",'#',1,73,false},
{"####",'#',1,74,false},
{"####",'#',1,75,false},
{"####",'#',2,76,false},
{"####",'#',1,77,false},
{"####",'#',1,78,false},
{"####",'#',1,79,false},
{"####",'#',1,80,false},
{"####",'#',1,81,false},
{"####",'#',1,82,false},
{"####",'#',1,83,false},
{"####",'#',1,84,false},
{"####",'#',1,85,false},
{"####",'#',1,86,false},
{"####",'#',1,87,false},
{"####",'#',1,88,false},
{"####",'#',1,89,false},
{"####",'#',1,90,false},
{"####",'#',1,91,false},
{"####",'#',3,92,false},
{"####",'#',1,93,false},
{"####",'#',1,94,false},
{"####",'#',1,95,false},
{"####",'#',4,96,false},
{"####",'#',1,97,false},
{"####",'#',1,98,false},
{"####",'#',1,99,false},
{"####",'#',1,100,false},
{"####",'#',1,101,false},
{"####",'#',1,102,false},
{"####",'#',1,103,false},
{"####",'#',1,104,false},
{"####",'#',0,105,false},
{"####",'#',1,106,false},
{"####",'#',1,107,false},
{"####",'#',1,108,false},
{"####",'#',1,109,false},
{"####",'#',0,110,false},
{"####",'#',1,111,false},
{"####",'#',1,112,false},
{"####",'#',1,-1,false},
{"####",'#',1,114,false},
{"####",'#',1,115,false},
{"####",'#',1,116,false},
{"####",'#',1,117,false},
{"####",'#',1,118,false},
{"####",'#',1,119,false},
{"####",'#',1,120,false},
{"####",'#',1,121,false},
{"####",'#',1,122,false},
{"####",'#',1,123,false},
{"####",'#',1,124,false},
{"####",'#',1,124,false},
{"####",'#',1,126,false},
{"####",'#',1,127,false},
{"####",'#',1,128,false},
{"####",'#',1,129,false},
{"####",'#',1,130,false},
{"####",'#',1,131,false},
{"####",'#',1,132,false},
{"####",'#',1,133,false},
{"####",'#',1,134,false},
{"####",'#',1,135,false},
{"####",'#',1,136,false},
{"####",'#',1,137,false},
{"####",'#',1,138,false},
{"####",'#',1,139,false},
{"####",'#',1,140,false},
{"####",'#',1,141,false},
{"####",'#',1,142,false},
{"####",'#',1,143,false},
{"####",'#',1,144,false},
{"####",'#',1,145,false},
{"####",'#',1,146,false},
{"####",'#',1,147,false},
{"####",'#',1,148,false},
{"####",'#',1,149,false},
{"####",'#',1,150,false},
{"####",'#',1,151,false},
{"####",'#',1,152,false},
{"####",'#',1,-1,false},
};return nodes;}
int bfgLabel(const std::string& name)const{
if(name=="HandHitTheGun")return 0;
if(name=="HandHitTheGun2")return 30;
if(name=="LEDsAnim")return 58;
if(name=="SingleLED")return 67;
if(name=="GunLEDs")return 69;
if(name=="GunLEDsFlare")return 70;
return -1;}
void bfgAction(int state){switch(state){
case 0: {
jumpIf(irandom(0, 1), "HandHitTheGun2");
}break;
case 1: {
pivot(hand2(), .5, .5);
				[&](){auto arg0=hand2();auto arg1=50+irandom(0, 10);auto arg2=90+irandom(0, 10);return offset(arg0,arg1,arg2);}();
				rotate(hand2(), -40+irandom(-5, 5));
				scale(hand2(), 1, 1);
}break;
case 2: {
flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
				offset(hand2(), -16, -13, WOF_ADD);
				rotate(hand2(), 6, WOF_ADD);
}break;
case 3: {
flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
				offset(hand2(), -16, -13, WOF_ADD);
				rotate(hand2(), 6, WOF_ADD);
}break;
case 4: {
flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
				offset(hand2(), -16, -13, WOF_ADD);
				rotate(hand2(), 6, WOF_ADD);
}break;
case 5: {
flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
				offset(hand2(), -16, -13, WOF_ADD);
				rotate(hand2(), 6, WOF_ADD);
}break;
case 6: {
flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
				offset(hand2(), -16, -13, WOF_ADD);
				rotate(hand2(), 6, WOF_ADD);
}break;
case 7: {
flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
				offset(hand2(), -16, -13, WOF_ADD);
				rotate(hand2(), 6, WOF_ADD);
}break;
case 8: {
flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
				offset(hand2(), -16, -13, WOF_ADD);
				rotate(hand2(), 6, WOF_ADD);
}break;
case 9: {
offset(hand2(), -8, 1, WOF_ADD);
				scale(hand2(), .05, .05, WOF_ADD);
				rotate(hand2(), 1, WOF_ADD);
}break;
case 10: {
offset(hand2(), -8, 1, WOF_ADD);
				scale(hand2(), .05, .05, WOF_ADD);
				rotate(hand2(), 1, WOF_ADD);
}break;
case 11: {
offset(hand2(), -8, 1, WOF_ADD);
				scale(hand2(), .05, .05, WOF_ADD);
				rotate(hand2(), 1, WOF_ADD);
}break;
case 12: {
offset(hand2(), -3, 0, WOF_ADD);
				scale(hand2(), .025, .025, WOF_ADD);
}break;
case 13: {
scale(hand2(), -.25, -.25, WOF_ADD);
				offset(hand2(), 9, 4, WOF_ADD);
				rotate(hand2(), -5, WOF_ADD);
}break;
case 14: {
duration(irandom(0, 1));
				scale(hand2(), -.25, -.25, WOF_ADD);
				offset(hand2(), 9, 4, WOF_ADD);
				rotate(hand2(), -5, WOF_ADD);
}break;
case 15: {
[&](){auto arg0=bodyId();auto arg1=1*random(0, 1);auto arg2=2*random(0, 1);auto arg3=WOF_ADD;return offset(arg0,arg1,arg2,arg3);}();
				overlay(IdleAnimLay, "LEDsAnim");

				offset(hand2(), -3, -3, WOF_ADD);
				scale(hand2(), .05, .05, WOF_ADD);
}break;
case 16: {
move(bodyId(), 0, 0, .7);

				offset(hand2(), -.5, -.5, WOF_ADD);
				scale(hand2(), .015, .015, WOF_ADD);
}break;
case 17: {
move(bodyId(), 0, 0, .7);

				offset(hand2(), -.5, -.5, WOF_ADD);
				scale(hand2(), .015, .015, WOF_ADD);
}break;
case 18: {
move(bodyId(), 0, 0, .7);

				offset(hand2(), -.5, -.5, WOF_ADD);
				scale(hand2(), .015, .015, WOF_ADD);
}break;
case 19: {
if(irandom(0, 1)){
					duration(0);
					return;
				}
				move(bodyId(), 0, 0, .7);

				offset(hand2(), -.5, -.5, WOF_ADD);
				scale(hand2(), .015, .015, WOF_ADD);
}break;
case 20: {
if(irandom(0, 1)){
					duration(0);
					return;
				}
				move(bodyId(), 0, 0, .7);

				offset(hand2(), -.5, -.5, WOF_ADD);
				scale(hand2(), .015, .015, WOF_ADD);
}break;
case 21: {
if(irandom(0, 1)){
					duration(0);
					return;
				}
				move(bodyId(), 0, 0, .7);

				offset(hand2(), -.5, -.5, WOF_ADD);
				scale(hand2(), .015, .015, WOF_ADD);
}break;
case 22: {
if(irandom(0, 1)){
					duration(0);
					return;
				}
				move(bodyId(), 0, 0, .7);

				offset(hand2(), -.5, -.5, WOF_ADD);
				scale(hand2(), .015, .015, WOF_ADD);
}break;
case 23: {
move(bodyId(), 0, 0, .7);

				rotate(hand2(), -3, WOF_ADD);
				offset(hand2(), 7, 10, WOF_ADD);
}break;
case 24: {
move(bodyId(), 0, 0, .7);

				rotate(hand2(), -3, WOF_ADD);
				offset(hand2(), 7, 10, WOF_ADD);
}break;
case 25: {
move(bodyId(), 0, 0, .7);

				rotate(hand2(), -3, WOF_ADD);
				offset(hand2(), 7, 10, WOF_ADD);
}break;
case 26: {
move(bodyId(), 0, 0, .7);

				rotate(hand2(), -3, WOF_ADD);
				offset(hand2(), 7, 10, WOF_ADD);
}break;
case 27: {
move(bodyId(), 0, 0, .7);

				rotate(hand2(), -3, WOF_ADD);
				offset(hand2(), 7, 10, WOF_ADD);
}break;
case 28: {
move(bodyId(), 0, 0, .7);

				rotate(hand2(), -3, WOF_ADD);
				offset(hand2(), 7, 10, WOF_ADD);
}break;
case 29: {
move(bodyId(), 0, 0, .7);

				rotate(hand2(), -3, WOF_ADD);
				offset(hand2(), 7, 10, WOF_ADD);
}break;
case 30: {
pivot(hand2(), 0, 0);
				[&](){auto arg0=hand2();auto arg1=50+irandom(0, 10);auto arg2=60+irandom(0, 10);return offset(arg0,arg1,arg2);}();
				rotate(hand2(), -20+irandom(-5, 5));
				scale(hand2(), 1, 1);
}break;
case 31: {
flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
				offset(hand2(), 5, -13, WOF_ADD);
				rotate(hand2(), 3, WOF_ADD);
				scale(hand2(), -.025, -.025, WOF_ADD);
}break;
case 32: {
flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
				offset(hand2(), 5, -13, WOF_ADD);
				rotate(hand2(), 3, WOF_ADD);
				scale(hand2(), -.025, -.025, WOF_ADD);
}break;
case 33: {
flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
				offset(hand2(), 5, -13, WOF_ADD);
				rotate(hand2(), 3, WOF_ADD);
				scale(hand2(), -.025, -.025, WOF_ADD);
}break;
case 34: {
flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
				offset(hand2(), 5, -13, WOF_ADD);
				rotate(hand2(), 3, WOF_ADD);
				scale(hand2(), -.025, -.025, WOF_ADD);
}break;
case 35: {
flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
				offset(hand2(), 5, -13, WOF_ADD);
				rotate(hand2(), 3, WOF_ADD);
				scale(hand2(), -.025, -.025, WOF_ADD);
}break;
case 36: {
flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
				offset(hand2(), 5, -13, WOF_ADD);
				rotate(hand2(), 3, WOF_ADD);
				scale(hand2(), -.025, -.025, WOF_ADD);
}break;
case 37: {
flags(hand2(), PSPF_INTERPOLATE, !ps(hand2()).firstTic);
				offset(hand2(), 5, -13, WOF_ADD);
				rotate(hand2(), 3, WOF_ADD);
				scale(hand2(), -.025, -.025, WOF_ADD);
}break;
case 38: {
offset(hand2(), 1, -1, WOF_ADD);
				scale(hand2(), .01, .01, WOF_ADD);
}break;
case 39: {
scale(hand2(), -.05, -.05, WOF_ADD);
				offset(hand2(), -60, 20, WOF_ADD);
				rotate(hand2(), 10, WOF_ADD);
}break;
case 40: {
[&](){auto arg0=bodyId();auto arg1=-1*random(1, 4);auto arg2=2*random(1, 4);auto arg3=WOF_ADD;return offset(arg0,arg1,arg2,arg3);}();
				overlay(IdleAnimLay, "LEDsAnim");

				offset(hand2(), ps(bodyId()).x+35, ps(bodyId()).y-10, WOF_INTERPOLATE);
				rotate(hand2(), .5, WOF_ADD);
}break;
case 41: {
move(bodyId(), 0, 0, .7);

				offset(hand2(), ps(bodyId()).x+35, ps(bodyId()).y-10, WOF_INTERPOLATE);
}break;
case 42: {
move(bodyId(), 0, 0, .7);

				offset(hand2(), ps(bodyId()).x+35, ps(bodyId()).y-10, WOF_INTERPOLATE);
}break;
case 43: {
move(bodyId(), 0, 0, .7);

				offset(hand2(), ps(bodyId()).x+35, ps(bodyId()).y-10, WOF_INTERPOLATE);
}break;
case 44: {
move(bodyId(), 0, 0, .7);

				offset(hand2(), ps(bodyId()).x+35, ps(bodyId()).y-10, WOF_INTERPOLATE);
}break;
case 45: {
move(bodyId(), 0, 0, .7);

				offset(hand2(), ps(bodyId()).x+35, ps(bodyId()).y-10, WOF_INTERPOLATE);
}break;
case 46: {
move(bodyId(), 0, 0, .7);

				offset(hand2(), ps(bodyId()).x+35, ps(bodyId()).y-10, WOF_INTERPOLATE);
}break;
case 47: {
move(bodyId(), 0, 0, .7);

				offset(hand2(), 2, -2, WOF_ADD);
				rotate(hand2(), -1, WOF_ADD);
}break;
case 48: {
move(bodyId(), 0, 0, .7);

				offset(hand2(), 2, -2, WOF_ADD);
				rotate(hand2(), -1, WOF_ADD);
}break;
case 49: {
move(bodyId(), 0, 0, .7);

				offset(hand2(), 5, 3, WOF_ADD);
				rotate(hand2(), -3, WOF_ADD);
}break;
case 50: {
move(bodyId(), 0, 0, .7);

				offset(hand2(), 5, 3, WOF_ADD);
				rotate(hand2(), -3, WOF_ADD);
}break;
case 51: {
move(bodyId(), 0, 0, .7);

				rotate(hand2(), -8, WOF_ADD);
				offset(hand2(), 20, 16, WOF_ADD);
}break;
case 52: {
move(bodyId(), 0, 0, .7);

				rotate(hand2(), -8, WOF_ADD);
				offset(hand2(), 20, 16, WOF_ADD);
}break;
case 53: {
move(bodyId(), 0, 0, .7);

				rotate(hand2(), -8, WOF_ADD);
				offset(hand2(), 20, 16, WOF_ADD);
}break;
case 54: {
move(bodyId(), 0, 0, .7);

				rotate(hand2(), -8, WOF_ADD);
				offset(hand2(), 20, 16, WOF_ADD);
}break;
case 55: {
move(bodyId(), 0, 0, .7);

				rotate(hand2(), -8, WOF_ADD);
				offset(hand2(), 20, 16, WOF_ADD);
}break;
case 56: {
move(bodyId(), 0, 0, .7);

				rotate(hand2(), -8, WOF_ADD);
				offset(hand2(), 20, 16, WOF_ADD);
}break;
case 57: {
move(bodyId(), 0, 0, .7);

				rotate(hand2(), -8, WOF_ADD);
				offset(hand2(), 20, 16, WOF_ADD);
}break;
case 58: {
if(true)sound("Hit",1, random(.7, .8)*1.0);
				ledPower = 2.4;
				overlay(Lay3, "GunLEDs");

				flags(Lay3, PSPF_FORCESTYLE|PSPF_FORCEALPHA|PSPF_RENDERSTYLE|PSPF_ALPHA, true);
				if(false)
					style(Lay3, STYLE_None);
				else {
					style(Lay3, STYLE_ADD);

					for(int i=0;i<ledPositions.size();i++){
						overlay(LED1+i, "GunLEDsFlare");
						flags(LED1+i, PSPF_RENDERSTYLE|PSPF_ALPHA, true);
						style(LED1+i, STYLE_ADD);
						pivot(LED1+i, .5, .5);
						ps(LED1+i).x = ps(bodyId()).x + ledPositions[i].x;
						ps(LED1+i).y = ps(bodyId()).y + ledPositions[i].y;
						scale(LED1+i, ledScales[i].x, ledScales[i].y);
						translation(LED1+i, "MRIntWParRed");
					}
				}

				pivot(bodyId(), .5, 0);
				pivot(muzzleId(), .5, 0);
				pivot(Lay3, .5, 0);

				offset(Lay3, ps(bodyId()).x, ps(bodyId()).y, WOF_INTERPOLATE);
}break;
case 59: {
offset(Lay3, ps(bodyId()).x, ps(bodyId()).y, WOF_INTERPOLATE);
				for(int i=0;i<ledPositions.size();i++){
					ps(LED1+i).x = ps(bodyId()).x + ledPositions[i].x;
					ps(LED1+i).y = ps(bodyId()).y + ledPositions[i].y;
				}

				ledPower -= .4;
}break;
case 60: {
offset(Lay3, ps(bodyId()).x, ps(bodyId()).y, WOF_INTERPOLATE);
				for(int i=0;i<ledPositions.size();i++){
					ps(LED1+i).x = ps(bodyId()).x + ledPositions[i].x;
					ps(LED1+i).y = ps(bodyId()).y + ledPositions[i].y;
				}

				ledPower -= .4;
}break;
case 61: {
offset(Lay3, ps(bodyId()).x, ps(bodyId()).y, WOF_INTERPOLATE);
				for(int i=0;i<ledPositions.size();i++){
					ps(LED1+i).x = ps(bodyId()).x + ledPositions[i].x;
					ps(LED1+i).y = ps(bodyId()).y + ledPositions[i].y;
				}

				ledPower -= .4;
}break;
case 62: {
offset(Lay3, ps(bodyId()).x, ps(bodyId()).y, WOF_INTERPOLATE);
				for(int i=0;i<ledPositions.size();i++){
					ps(LED1+i).x = ps(bodyId()).x + ledPositions[i].x;
					ps(LED1+i).y = ps(bodyId()).y + ledPositions[i].y;
				}

				ledPower -= .4;
}break;
case 63: {
offset(Lay3, ps(bodyId()).x, ps(bodyId()).y, WOF_INTERPOLATE);
				for(int i=0;i<ledPositions.size();i++){
					ps(LED1+i).x = ps(bodyId()).x + ledPositions[i].x;
					ps(LED1+i).y = ps(bodyId()).y + ledPositions[i].y;
				}

				ledPower -= .4;
}break;
case 64: {
if(true)clear(Lay5, Lay5);
				ledPower = 0;
				clear(Lay3, LED1+6);

				ledSequence.clear();

				for(int i1=irandom(0, 1);i1<3;i1++){
					std::vector<int> Frames;

					for(int i=0;i<6;i++)Frames.push_back(i+1);

					for(int i=0;i<6;i++){
						int Num = irandom(0, Frames.size()-1);
						ledSequence.push_back(Frames[Num]);
						Frames.erase(Frames.begin()+Num);
					}
				}
}break;
case 65: {
duration(irandom(1, 4));
				int LEDNum = ledSequence[ledSequence.size()-1];

				overlay(Lay3+LEDNum, "SingleLED");
				flags(Lay3+LEDNum, PSPF_FORCESTYLE|PSPF_FORCEALPHA|PSPF_RENDERSTYLE|PSPF_ALPHA, true);
				if(false)
					style(Lay3+LEDNum, STYLE_None);
				else {
					style(Lay3+LEDNum, STYLE_ADD);

					overlay(LED1+LEDNum, "GunLEDsFlare");
					flags(LED1+LEDNum, PSPF_RENDERSTYLE|PSPF_ALPHA, true);
					style(LED1+LEDNum, STYLE_ADD);
					pivot(LED1+LEDNum, .5, .5);
					ps(LED1+LEDNum).x = ps(bodyId()).x + ledPositions[LEDNum-1].x;
					ps(LED1+LEDNum).y = ps(bodyId()).y + ledPositions[LEDNum-1].y;
					scale(LED1+LEDNum, ledScales[LEDNum-1].x, ledScales[LEDNum-1].y);
					translation(LED1+LEDNum, "MRIntWParRed");
				}

				ledSequence.pop_back();

				if(ledSequence.size()<1)set(current, ps(current).pc+1);
}break;
case 66: {

}break;
case 67: {
int Lay = current;
				offset(Lay, ps(bodyId()).x, ps(bodyId()).y, WOF_INTERPOLATE);

				offset(LED1+Lay-Lay3, ps(bodyId()).x+ledPositions[Lay-Lay3-1].x, ps(bodyId()).y+ledPositions[Lay-Lay3-1].y, WOF_INTERPOLATE);
				ps(Lay).frame = Lay-Lay3;
				ps(Lay).alpha -= .2;
				if(ps(Lay).alpha <= 0){
					set(Lay, ps(Lay).pc+1);

					clear(LED1+Lay-Lay3, LED1+Lay-Lay3);
				}
				else ps(LED1+Lay-Lay3).alpha = ps(Lay).alpha;
}break;
case 68: {

}break;
case 69: {
ps(Lay3).alpha = Min(.8, ledPower*.5);
}break;
case 70: {
if(exists(Lay3) && ps(Lay3).pc){
					double Alph = Min(.6, (ledPower-.2)*.3);
					if(ledPower>2)Alph -= (ledPower-2)/.6;
					alpha(current, Alph);
				}
}break;
default:break;}}
static const Node* bfgNodes(){static const Node nodes[]={
{"####",'#',0,1,false},
{"SAW1",'Y',1,2,false},
{"####",'#',1,3,false},
{"####",'#',1,4,false},
{"####",'#',1,5,false},
{"####",'#',1,6,false},
{"####",'#',1,7,false},
{"####",'#',1,8,false},
{"####",'#',1,9,false},
{"####",'#',1,10,false},
{"####",'#',1,11,false},
{"####",'#',1,12,false},
{"####",'#',1,13,false},
{"####",'#',1,14,false},
{"####",'#',1,15,false},
{"####",'#',1,16,false},
{"####",'#',1,17,false},
{"####",'#',1,18,false},
{"####",'#',1,19,false},
{"####",'#',1,20,false},
{"####",'#',1,21,false},
{"####",'#',1,22,false},
{"####",'#',1,23,false},
{"####",'#',1,24,false},
{"####",'#',1,25,false},
{"####",'#',1,26,false},
{"####",'#',1,27,false},
{"####",'#',1,28,false},
{"####",'#',1,29,false},
{"####",'#',1,-1,false},
{"MRD1",'C',1,31,false},
{"####",'#',1,32,false},
{"####",'#',1,33,false},
{"####",'#',1,34,false},
{"####",'#',1,35,false},
{"####",'#',1,36,false},
{"####",'#',1,37,false},
{"####",'#',1,38,false},
{"####",'#',1,39,false},
{"####",'#',1,40,false},
{"####",'#',1,41,false},
{"####",'D',1,42,false},
{"####",'#',1,43,false},
{"####",'#',1,44,false},
{"####",'#',1,45,false},
{"####",'#',1,46,false},
{"####",'#',1,47,false},
{"####",'#',1,48,false},
{"####",'#',1,49,false},
{"####",'#',1,50,false},
{"####",'#',1,51,false},
{"####",'#',1,52,false},
{"####",'#',1,53,false},
{"####",'#',1,54,false},
{"####",'#',1,55,false},
{"####",'#',1,56,false},
{"####",'#',1,57,false},
{"####",'#',1,-1,false},
{"TNT1",'A',1,59,false},
{"TNT1",'A',1,60,false},
{"TNT1",'A',1,61,false},
{"TNT1",'A',1,62,false},
{"TNT1",'A',1,63,false},
{"TNT1",'A',1,64,false},
{"TNT1",'A',1,65,false},
{"TNT1",'A',2,65,false},
{"TNT1",'A',0,-1,false},
{"BFGO",'B',1,67,true},
{"TNT1",'A',0,-1,false},
{"BFGO",'A',1,69,true},
{"NSHS",'B',1,70,true},
};return nodes;}
int rocketLabel(const std::string& name)const{
if(name=="ShowingRocket")return 0;
if(name=="FlexRocket")return 29;
if(name=="LowerRocket")return 53;
if(name=="DroppedRocket")return 64;
if(name=="Rocket")return 75;
if(name=="ShowRocketOver")return 76;
if(name=="RocketJump")return 78;
if(name=="NotShowingRocket")return 103;
return -1;}
void rocketAction(int state){switch(state){
case 0: {
jumpIf(rocketAmmo<2, "NotShowingRocket");
}break;
case 1: {
overlay(LayRocket, "Rocket");
				overlay(OverlayHand, "ShowRocketOver");
				pivot(handId(), .5, .13);
				pivot(LayRocket, .5, .5);

				scale(handId(), .8, .8);
				scale(LayRocket, 2, 2);

				offset(handId(), 40, 90);
				rotate(handId(), -50);
				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140);
				rotate(LayRocket, ps(handId()).rotation +48);
}break;
case 2: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				flags(LayRocket, PSPF_INTERPOLATE, !ps(LayRocket).firstTic);

				move(handId(), -17, -14, .8);
				ps(handId()).rotation = -18+(ps(handId()).rotation+18)*.8;
				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 3: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				flags(LayRocket, PSPF_INTERPOLATE, !ps(LayRocket).firstTic);

				move(handId(), -17, -14, .8);
				ps(handId()).rotation = -18+(ps(handId()).rotation+18)*.8;
				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 4: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				flags(LayRocket, PSPF_INTERPOLATE, !ps(LayRocket).firstTic);

				move(handId(), -17, -14, .8);
				ps(handId()).rotation = -18+(ps(handId()).rotation+18)*.8;
				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 5: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				flags(LayRocket, PSPF_INTERPOLATE, !ps(LayRocket).firstTic);

				move(handId(), -17, -14, .8);
				ps(handId()).rotation = -18+(ps(handId()).rotation+18)*.8;
				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 6: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				flags(LayRocket, PSPF_INTERPOLATE, !ps(LayRocket).firstTic);

				move(handId(), -17, -14, .8);
				ps(handId()).rotation = -18+(ps(handId()).rotation+18)*.8;
				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 7: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				flags(LayRocket, PSPF_INTERPOLATE, !ps(LayRocket).firstTic);

				move(handId(), -17, -14, .8);
				ps(handId()).rotation = -18+(ps(handId()).rotation+18)*.8;
				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 8: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				flags(LayRocket, PSPF_INTERPOLATE, !ps(LayRocket).firstTic);

				move(handId(), -17, -14, .8);
				ps(handId()).rotation = -18+(ps(handId()).rotation+18)*.8;
				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 9: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				flags(LayRocket, PSPF_INTERPOLATE, !ps(LayRocket).firstTic);

				move(handId(), -17, -14, .8);
				ps(handId()).rotation = -18+(ps(handId()).rotation+18)*.8;
				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 10: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				flags(LayRocket, PSPF_INTERPOLATE, !ps(LayRocket).firstTic);

				move(handId(), -17, -14, .8);
				ps(handId()).rotation = -18+(ps(handId()).rotation+18)*.8;
				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 11: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				flags(LayRocket, PSPF_INTERPOLATE, !ps(LayRocket).firstTic);

				move(handId(), -17, -14, .8);
				ps(handId()).rotation = -18+(ps(handId()).rotation+18)*.8;
				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 12: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				flags(LayRocket, PSPF_INTERPOLATE, !ps(LayRocket).firstTic);

				move(handId(), -17, -14, .8);
				ps(handId()).rotation = -18+(ps(handId()).rotation+18)*.8;
				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 13: {
move(handId(), -10, 0, .6);
				ps(handId()).rotation = -20+(ps(handId()).rotation+20)*.6;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 14: {
move(handId(), -10, 0, .6);
				ps(handId()).rotation = -20+(ps(handId()).rotation+20)*.6;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 15: {
move(handId(), -10, 0, .6);
				ps(handId()).rotation = -20+(ps(handId()).rotation+20)*.6;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 16: {
move(handId(), -10, 0, .6);
				ps(handId()).rotation = -20+(ps(handId()).rotation+20)*.6;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 17: {
move(handId(), -10, 0, .6);
				ps(handId()).rotation = -20+(ps(handId()).rotation+20)*.6;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 18: {
move(handId(), -10, 0, .6);
				ps(handId()).rotation = -20+(ps(handId()).rotation+20)*.6;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 19: {
move(handId(), -10, 0, .6);
				ps(handId()).rotation = -20+(ps(handId()).rotation+20)*.6;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 20: {
move(handId(), -10, 0, .6);
				ps(handId()).rotation = -20+(ps(handId()).rotation+20)*.6;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 21: {
move(handId(), -10, 0, .6);
				ps(handId()).rotation = -20+(ps(handId()).rotation+20)*.6;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 22: {
move(handId(), -10, 0, .6);
				ps(handId()).rotation = -20+(ps(handId()).rotation+20)*.6;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 23: {
move(handId(), -10, 0, .6);
				ps(handId()).rotation = -20+(ps(handId()).rotation+20)*.6;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 24: {
move(handId(), -10, 0, .6);
				ps(handId()).rotation = -20+(ps(handId()).rotation+20)*.6;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 25: {
move(handId(), -10, 0, .6);
				ps(handId()).rotation = -20+(ps(handId()).rotation+20)*.6;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 26: {
move(handId(), -10, 0, .6);
				ps(handId()).rotation = -20+(ps(handId()).rotation+20)*.6;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 27: {
move(handId(), -10, 0, .6);
				ps(handId()).rotation = -20+(ps(handId()).rotation+20)*.6;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 28: {
move(handId(), -10, 0, .6);
				ps(handId()).rotation = -20+(ps(handId()).rotation+20)*.6;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 29: {
move(handId(), -17, 20, .7);
				ps(handId()).rotation = -14+(ps(handId()).rotation+14)*.7;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 30: {
move(handId(), -17, 20, .7);
				ps(handId()).rotation = -14+(ps(handId()).rotation+14)*.7;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 31: {
move(handId(), -17, 20, .7);
				ps(handId()).rotation = -14+(ps(handId()).rotation+14)*.7;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 32: {
move(handId(), -17, 20, .7);
				ps(handId()).rotation = -14+(ps(handId()).rotation+14)*.7;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 33: {
move(handId(), -17, 20, .7);
				ps(handId()).rotation = -14+(ps(handId()).rotation+14)*.7;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 34: {
offset(handId(), 2, -10, WOF_ADD);

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
}break;
case 35: {
overlay(current-1, "RocketJump");
				flags(OverlayHand, PSPF_ALPHA|PSPF_RENDERSTYLE, true);
				style(OverlayHand, STYLE_Translucent);
				alpha(OverlayHand, .01);
}break;
case 36: {
move(handId(), -8, -15, .5);
}break;
case 37: {
move(handId(), -8, -15, .5);
}break;
case 38: {
move(handId(), -8, -15, .5);
}break;
case 39: {
move(handId(), -8, -15, .5);
}break;
case 40: {
move(handId(), -10, -7, .9);
}break;
case 41: {
miscVec = [&](){auto arg0=irandom(-7, -2);auto arg1=irandom(8, 17);return Vec(arg0,arg1);}();
				misc = -2-(miscVec.y-8)*.5;
				misc = -20 + misc*pick(-1, 1);

				move(handId(), miscVec.x, miscVec.y, .5);
				ps(handId()).rotation = misc+(ps(handId()).rotation-misc)*.5;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);

				if(irandom(0, 1)){
					ps(handId()).frame = 11;
					alpha(OverlayHand, 1);
				}
}break;
case 42: {
alpha(OverlayHand, 1);
				move(handId(), miscVec.x, miscVec.y, .5);
				ps(handId()).rotation = misc+(ps(handId()).rotation-misc)*.5;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 43: {
alpha(OverlayHand, 1);
				move(handId(), miscVec.x, miscVec.y, .5);
				ps(handId()).rotation = misc+(ps(handId()).rotation-misc)*.5;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 44: {
alpha(OverlayHand, 1);
				move(handId(), miscVec.x, miscVec.y, .5);
				ps(handId()).rotation = misc+(ps(handId()).rotation-misc)*.5;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 45: {
jumpIf(rocketAmmo<2 || (buttons&BT_RELOAD && !(buttons&BT_USE)), "LowerRocket");
}break;
case 46: {
move(handId(), -10, 0, .9);

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);

				if(rocketAmmo<2 || (buttons&BT_RELOAD && !(buttons&BT_USE)))set(handId(), label("LowerRocket"));
}break;
case 47: {
move(handId(), -10, 0, .9);

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);

				if(rocketAmmo<2 || (buttons&BT_RELOAD && !(buttons&BT_USE)))set(handId(), label("LowerRocket"));
}break;
case 48: {
move(handId(), -10, 0, .9);

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);

				if(rocketAmmo<2 || (buttons&BT_RELOAD && !(buttons&BT_USE)))set(handId(), label("LowerRocket"));
}break;
case 49: {
move(handId(), -10, 0, .9);

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);

				if(rocketAmmo<2 || (buttons&BT_RELOAD && !(buttons&BT_USE)))set(handId(), label("LowerRocket"));
}break;
case 50: {
move(handId(), -10, 0, .9);

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);

				if(rocketAmmo<2 || (buttons&BT_RELOAD && !(buttons&BT_USE)))set(handId(), label("LowerRocket"));
}break;
case 51: {
move(handId(), -10, 0, .9);

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);

				if(rocketAmmo<2 || (buttons&BT_RELOAD && !(buttons&BT_USE)))set(handId(), label("LowerRocket"));
}break;
case 52: {
move(handId(), -10, 0, .9);
				ps(handId()).rotation = -20+(ps(handId()).rotation+20)*.9;

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);

				if(irandom(0, 50)==0)set(handId(), label("FlexRocket"));
				else if(rocketAmmo<2 || (buttons&BT_RELOAD && !(buttons&BT_USE)))set(handId(), label("LowerRocket"));
}break;
case 53: {
offset(handId(), 3, 5, WOF_ADD);
				rotate(handId(), -3, WOF_ADD);

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 54: {
offset(handId(), 1, 7, WOF_ADD);
				rotate(handId(), -4, WOF_ADD);

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 55: {
offset(handId(), -1, 9, WOF_ADD);
				rotate(handId(), -3, WOF_ADD);

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 56: {
offset(handId(), -3, 12, WOF_ADD);
				rotate(handId(), -3, WOF_ADD);

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 57: {
offset(handId(), -3, 12, WOF_ADD);
				rotate(handId(), -3, WOF_ADD);

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 58: {
offset(handId(), -3, 12, WOF_ADD);
				rotate(handId(), -3, WOF_ADD);

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 59: {
offset(handId(), -3, 12, WOF_ADD);
				rotate(handId(), -3, WOF_ADD);

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 60: {
offset(handId(), -3, 12, WOF_ADD);
				rotate(handId(), -3, WOF_ADD);

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 61: {
offset(handId(), -3, 12, WOF_ADD);
				rotate(handId(), -3, WOF_ADD);

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 62: {
offset(handId(), -3, 12, WOF_ADD);
				rotate(handId(), -3, WOF_ADD);

				offset(LayRocket, ps(handId()).x + 73, ps(handId()).y + 140, WOF_INTERPOLATE);
				rotate(LayRocket, ps(handId()).rotation +48, WOF_INTERPOLATE);
}break;
case 63: {
clear(handId(), OverlayHand);
}break;
case 64: {
move(handId(), -12, -20, .6);
}break;
case 65: {
move(handId(), -12, -20, .6);
}break;
case 66: {
offset(handId(), 3, 9, WOF_ADD);
				rotate(handId(), -4, WOF_ADD);
}break;
case 67: {
offset(handId(), 3, 9, WOF_ADD);
				rotate(handId(), -4, WOF_ADD);
}break;
case 68: {
offset(handId(), 3, 20, WOF_ADD);
				rotate(handId(), -6, WOF_ADD);
}break;
case 69: {
offset(handId(), 3, 20, WOF_ADD);
				rotate(handId(), -6, WOF_ADD);
}break;
case 70: {
offset(handId(), 3, 20, WOF_ADD);
				rotate(handId(), -6, WOF_ADD);
}break;
case 71: {
offset(handId(), 3, 20, WOF_ADD);
				rotate(handId(), -6, WOF_ADD);
}break;
case 72: {
offset(handId(), 3, 20, WOF_ADD);
				rotate(handId(), -6, WOF_ADD);
}break;
case 73: {
offset(handId(), 3, 20, WOF_ADD);
				rotate(handId(), -6, WOF_ADD);
}break;
case 74: {
offset(handId(), 3, 20, WOF_ADD);
				rotate(handId(), -6, WOF_ADD);
}break;
case 75: {

}break;
case 76: {
offset(OverlayHand, 40, 90);
}break;
case 77: {
ps(OverlayHand).pivot = ps(handId()).pivot;
				offset(OverlayHand, ps(handId()).x, ps(handId()).y, WOF_INTERPOLATE);
				ps(OverlayHand).scale = ps(handId()).scale;
				rotate(OverlayHand, ps(handId()).rotation, WOF_INTERPOLATE);
				ps(OverlayHand).interpolate = !ps(OverlayHand).firstTic && ps(handId()).interpolate;
}break;
case 78: {
sound("Throw",1,random(.9, 1.1));
				misc = random(-1, 1);
				offset(LayRocket, -1, -10, WOF_ADD);
				rotate(LayRocket, 8*misc, WOF_ADD);
}break;
case 79: {
offset(LayRocket, -.5, -20, WOF_ADD);
				rotate(LayRocket, 6*misc, WOF_ADD);
}break;
case 80: {
offset(LayRocket, -.5, -20, WOF_ADD);
				rotate(LayRocket, 6*misc, WOF_ADD);
}break;
case 81: {
offset(LayRocket, 0, -30, WOF_ADD);
				rotate(LayRocket, 2*misc, WOF_ADD);
}break;
case 82: {
offset(LayRocket, 0, -15, WOF_ADD);
				duration(irandom(0, 1));
}break;
case 83: {
offset(LayRocket, 0, -10, WOF_ADD);
				rotate(LayRocket, -1*misc, WOF_ADD);
}break;
case 84: {
offset(LayRocket, 0, 1, WOF_ADD);
}break;
case 85: {
offset(LayRocket, .5, 5, WOF_ADD);
				rotate(LayRocket, -3*misc, WOF_ADD);
}break;
case 86: {
offset(LayRocket, 1, 10, WOF_ADD);
				rotate(LayRocket, -6*misc, WOF_ADD);
}break;
case 87: {
jumpIf(irandom(0, 50)==0, 4);
}break;
case 88: {
offset(LayRocket, 0, 20, WOF_ADD);
				rotate(LayRocket, -3*misc, WOF_ADD);
}break;
case 89: {
sound("Catch",1,random(1, 1.2));

				offset(LayRocket, 0, 30, WOF_ADD);
				rotate(LayRocket, -3*misc, WOF_ADD);
}break;
case 90: {
set(handId(), ps(handId()).pc+1);
}break;
case 91: {
sound("CatchFail",1,random(1.2, 1.3));
				set(handId(), label("DroppedRocket"));
				clear(OverlayHand, OverlayHand);
				offset(LayRocket, 0, 20, WOF_ADD);
				rotate(LayRocket, -3*misc, WOF_ADD);
}break;
case 92: {
offset(LayRocket, 0, 30, WOF_ADD);
				rotate(LayRocket, -3*misc, WOF_ADD);
}break;
case 93: {
offset(LayRocket, ps(handId()).x + 80, ps(handId()).y + 145, WOF_INTERPOLATE);
}break;
case 94: {
offset(LayRocket, 20, 5, WOF_ADD);
				rotate(LayRocket, -20, WOF_ADD);
}break;
case 95: {
offset(LayRocket, 10, 20, WOF_ADD);
				rotate(LayRocket, -40, WOF_ADD);
}break;
case 96: {
offset(LayRocket, 10, 40, WOF_ADD);
				rotate(LayRocket, -70, WOF_ADD);
}break;
case 97: {
offset(LayRocket, 10, 40, WOF_ADD);
				rotate(LayRocket, -70, WOF_ADD);
}break;
case 98: {
offset(LayRocket, 10, 40, WOF_ADD);
				rotate(LayRocket, -70, WOF_ADD);
}break;
case 99: {
offset(LayRocket, 10, 40, WOF_ADD);
				rotate(LayRocket, -70, WOF_ADD);
}break;
case 100: {
offset(LayRocket, 10, 40, WOF_ADD);
				rotate(LayRocket, -70, WOF_ADD);
}break;
case 101: {
offset(LayRocket, 10, 40, WOF_ADD);
				rotate(LayRocket, -70, WOF_ADD);
}break;
case 102: {
clear(LayRocket, LayRocket);
}break;
case 103: {
pivot(handId(), .5, 1);
				offset(handId(), -10, 40);
				rotate(handId(), -30);
				scale(handId(), .85, .85);
}break;
case 104: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -20, -24, .8);
				ps(handId()).rotation = 3+(ps(handId()).rotation-3)*.8;
}break;
case 105: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -20, -24, .8);
				ps(handId()).rotation = 3+(ps(handId()).rotation-3)*.8;
}break;
case 106: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -20, -24, .8);
				ps(handId()).rotation = 3+(ps(handId()).rotation-3)*.8;
}break;
case 107: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -20, -24, .8);
				ps(handId()).rotation = 3+(ps(handId()).rotation-3)*.8;
}break;
case 108: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -20, -24, .8);
				ps(handId()).rotation = 3+(ps(handId()).rotation-3)*.8;
}break;
case 109: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -20, -24, .8);
				ps(handId()).rotation = 3+(ps(handId()).rotation-3)*.8;
}break;
case 110: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -20, -24, .8);
				ps(handId()).rotation = 3+(ps(handId()).rotation-3)*.8;
}break;
case 111: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -20, -24, .8);
				ps(handId()).rotation = 3+(ps(handId()).rotation-3)*.8;
}break;
case 112: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -20, -24, .8);
				ps(handId()).rotation = 3+(ps(handId()).rotation-3)*.8;
}break;
case 113: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -20, -24, .8);
				ps(handId()).rotation = 3+(ps(handId()).rotation-3)*.8;
}break;
case 114: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -20, -24, .8);
				ps(handId()).rotation = 3+(ps(handId()).rotation-3)*.8;
}break;
case 115: {
offset(handId(), 1, 1, WOF_ADD);
				rotate(handId(), -.5, WOF_ADD);
}break;
case 116: {
move(handId(), -16, -21, .8);
				ps(handId()).rotation = -2+(ps(handId()).rotation+2)*.8;
}break;
case 117: {
move(handId(), -16, -21, .8);
				ps(handId()).rotation = -2+(ps(handId()).rotation+2)*.8;
}break;
case 118: {
move(handId(), -16, -21, .8);
				ps(handId()).rotation = -2+(ps(handId()).rotation+2)*.8;
}break;
case 119: {
move(handId(), -16, -21, .8);
				ps(handId()).rotation = -2+(ps(handId()).rotation+2)*.8;
}break;
case 120: {
flags(handId(), PSPF_INTERPOLATE, false);
				move(handId(), -19, -13, .8);
				ps(handId()).rotation = -5+(ps(handId()).rotation+5)*.9;
}break;
case 121: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -19, -13, .7);
				ps(handId()).rotation = -5+(ps(handId()).rotation+5)*.9;
}break;
case 122: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -19, -13, .7);
				ps(handId()).rotation = -5+(ps(handId()).rotation+5)*.9;
}break;
case 123: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -19, -13, .7);
				ps(handId()).rotation = -5+(ps(handId()).rotation+5)*.9;
}break;
case 124: {
flags(handId(), PSPF_INTERPOLATE, false);
				move(handId(), -17, -16, .8);
				ps(handId()).rotation = -5+(ps(handId()).rotation+5)*.9;
}break;
case 125: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -17, -16, .8);
				ps(handId()).rotation = -5+(ps(handId()).rotation+5)*.9;
}break;
case 126: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -17, -16, .8);
				ps(handId()).rotation = -5+(ps(handId()).rotation+5)*.9;
}break;
case 127: {
flags(handId(), PSPF_INTERPOLATE, false);
				move(handId(), -19, -13, .8);
				ps(handId()).rotation = -5+(ps(handId()).rotation+5)*.9;
}break;
case 128: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -19, -13, .7);
				ps(handId()).rotation = -5+(ps(handId()).rotation+5)*.9;
}break;
case 129: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -19, -13, .7);
				ps(handId()).rotation = -5+(ps(handId()).rotation+5)*.9;
}break;
case 130: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -19, -13, .7);
				ps(handId()).rotation = -5+(ps(handId()).rotation+5)*.9;
}break;
case 131: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -19, -13, .7);
				ps(handId()).rotation = -5+(ps(handId()).rotation+5)*.9;
}break;
case 132: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -19, -13, .7);
				ps(handId()).rotation = -5+(ps(handId()).rotation+5)*.9;
}break;
case 133: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -19, -13, .7);
				ps(handId()).rotation = -5+(ps(handId()).rotation+5)*.9;
}break;
case 134: {
flags(handId(), PSPF_INTERPOLATE, false);
				move(handId(), -17, -16, .8);
				ps(handId()).rotation = -5+(ps(handId()).rotation+5)*.9;
}break;
case 135: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -17, -16, .8);
				ps(handId()).rotation = -5+(ps(handId()).rotation+5)*.9;
}break;
case 136: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -17, -16, .8);
				ps(handId()).rotation = -5+(ps(handId()).rotation+5)*.9;
}break;
case 137: {
flags(handId(), PSPF_INTERPOLATE, !ps(handId()).firstTic);
				move(handId(), -17, -16, .8);
				ps(handId()).rotation = -5+(ps(handId()).rotation+5)*.9;
}break;
case 138: {
offset(handId(), 2, 6, WOF_ADD);
				rotate(handId(), -1, WOF_ADD);
}break;
case 139: {
offset(handId(), 2, 6, WOF_ADD);
				rotate(handId(), -1, WOF_ADD);
}break;
case 140: {
offset(handId(), 2, 12, WOF_ADD);
				rotate(handId(), -3, WOF_ADD);
}break;
case 141: {
offset(handId(), 2, 12, WOF_ADD);
				rotate(handId(), -3, WOF_ADD);
}break;
case 142: {
offset(handId(), 2, 12, WOF_ADD);
				rotate(handId(), -3, WOF_ADD);
}break;
case 143: {
offset(handId(), 2, 12, WOF_ADD);
				rotate(handId(), -3, WOF_ADD);
}break;
case 144: {
offset(handId(), 2, 12, WOF_ADD);
				rotate(handId(), -3, WOF_ADD);
}break;
case 145: {
offset(handId(), 2, 12, WOF_ADD);
				rotate(handId(), -3, WOF_ADD);
}break;
case 146: {
offset(handId(), 2, 12, WOF_ADD);
				rotate(handId(), -3, WOF_ADD);
}break;
case 147: {
offset(handId(), 2, 12, WOF_ADD);
				rotate(handId(), -3, WOF_ADD);
}break;
default:break;}}
static const Node* rocketNodes(){static const Node nodes[]={
{"####",'#',0,1,false},
{"MRD1",'L',1,2,false},
{"####",'#',1,3,false},
{"####",'#',1,4,false},
{"####",'#',1,5,false},
{"####",'#',1,6,false},
{"####",'#',1,7,false},
{"####",'#',1,8,false},
{"####",'#',1,9,false},
{"####",'#',1,10,false},
{"####",'#',1,11,false},
{"####",'#',1,12,false},
{"####",'#',1,13,false},
{"####",'#',1,14,false},
{"####",'#',1,15,false},
{"####",'#',1,16,false},
{"####",'#',1,17,false},
{"####",'#',1,18,false},
{"####",'#',1,19,false},
{"####",'#',1,20,false},
{"####",'#',1,21,false},
{"####",'#',1,22,false},
{"####",'#',1,23,false},
{"####",'#',1,24,false},
{"####",'#',1,25,false},
{"####",'#',1,26,false},
{"####",'#',1,27,false},
{"####",'#',1,28,false},
{"####",'#',1,29,false},
{"####",'#',1,30,false},
{"####",'#',1,31,false},
{"####",'#',1,32,false},
{"####",'#',1,33,false},
{"####",'#',1,34,false},
{"####",'#',1,35,false},
{"####",'H',0,36,false},
{"####",'#',1,37,false},
{"####",'#',1,38,false},
{"####",'#',1,39,false},
{"####",'#',1,40,false},
{"####",'#',1,40,false},
{"####",'#',1,42,false},
{"####",'L',1,43,false},
{"####",'L',1,44,false},
{"####",'L',1,45,false},
{"####",'#',0,46,false},
{"####",'#',1,47,false},
{"####",'#',1,48,false},
{"####",'#',1,49,false},
{"####",'#',1,50,false},
{"####",'#',1,51,false},
{"####",'#',1,52,false},
{"####",'#',1,52,false},
{"####",'#',1,54,false},
{"####",'#',1,55,false},
{"####",'#',1,56,false},
{"####",'#',1,57,false},
{"####",'#',1,58,false},
{"####",'#',1,59,false},
{"####",'#',1,60,false},
{"####",'#',1,61,false},
{"####",'#',1,62,false},
{"####",'#',1,63,false},
{"####",'#',0,-1,false},
{"####",'#',1,65,false},
{"####",'#',1,66,false},
{"####",'#',1,67,false},
{"####",'#',1,68,false},
{"####",'#',1,69,false},
{"####",'#',1,70,false},
{"####",'#',1,71,false},
{"####",'#',1,72,false},
{"####",'#',1,73,false},
{"####",'#',1,74,false},
{"####",'#',1,-1,false},
{"ROCK",'A',1,75,false},
{"MRD1",'M',1,77,false},
{"MRD1",'M',1,77,false},
{"TNT1",'A',1,79,false},
{"####",'#',1,80,false},
{"####",'#',1,81,false},
{"####",'#',1,82,false},
{"####",'#',1,83,false},
{"####",'#',1,84,false},
{"####",'#',1,85,false},
{"####",'#',1,86,false},
{"####",'#',1,87,false},
{"####",'#',0,88,false},
{"####",'#',1,89,false},
{"####",'#',1,90,false},
{"####",'#',0,-1,false},
{"####",'#',1,92,false},
{"####",'#',1,93,false},
{"####",'#',1,94,false},
{"####",'#',1,95,false},
{"####",'#',1,96,false},
{"####",'#',1,97,false},
{"####",'#',1,98,false},
{"####",'#',1,99,false},
{"####",'#',1,100,false},
{"####",'#',1,101,false},
{"####",'#',1,102,false},
{"####",'#',0,-1,false},
{"MRD1",'H',1,104,false},
{"####",'#',1,105,false},
{"####",'#',1,106,false},
{"####",'#',1,107,false},
{"####",'#',1,108,false},
{"####",'#',1,109,false},
{"####",'#',1,110,false},
{"####",'#',1,111,false},
{"####",'#',1,112,false},
{"####",'#',1,113,false},
{"####",'#',1,114,false},
{"####",'#',1,115,false},
{"####",'#',1,116,false},
{"####",'#',1,117,false},
{"####",'#',1,118,false},
{"####",'#',1,119,false},
{"####",'#',1,120,false},
{"####",'L',1,121,false},
{"####",'#',1,122,false},
{"####",'#',1,123,false},
{"####",'#',1,124,false},
{"####",'H',1,125,false},
{"####",'#',1,126,false},
{"####",'#',1,127,false},
{"####",'L',1,128,false},
{"####",'#',1,129,false},
{"####",'#',1,130,false},
{"####",'#',1,131,false},
{"####",'#',1,132,false},
{"####",'#',1,133,false},
{"####",'#',1,134,false},
{"####",'H',1,135,false},
{"####",'#',1,136,false},
{"####",'#',1,137,false},
{"####",'#',1,138,false},
{"####",'#',1,139,false},
{"####",'#',1,140,false},
{"####",'#',1,141,false},
{"####",'#',1,142,false},
{"####",'#',1,143,false},
{"####",'#',1,144,false},
{"####",'#',1,145,false},
{"####",'#',1,146,false},
{"####",'#',1,147,false},
{"####",'#',1,-1,false},
};return nodes;}
int chainLabel(const std::string& name)const{
if(name=="HandIdle2")return 0;
if(name=="HandIdle2Hold")return 11;
if(name=="HandIdle2Back")return 22;
if(name=="HandIdle3")return 32;
if(name=="HandIdle3a")return 49;
if(name=="HandIdle3b")return 69;
if(name=="HandIdle3bAltEnd")return 90;
if(name=="ManualRotateAnim")return 102;
if(name=="ManualRotateAnimA")return 104;
if(name=="ManualRotateAnimB")return 106;
if(name=="ManualRotateRecover")return 108;
if(name=="HandBackoff")return 129;
return -1;}
void chainAction(int state){switch(state){
case 0: {
lastRotation = -1;
				handPos = 1;

				pivot(Hand1, 1, 0);
				offset(Hand1, 0, 70);
				scale(Hand1, .9, .9);
}break;
case 1: {
offset(Hand1, 2, -3, WOF_ADD);
				scale(Hand1, -.025, -.025, WOF_ADD);
				flags(Hand1, PSPF_INTERPOLATE, (true && !ps(Hand1).firstTic));
}break;
case 2: {
offset(Hand1, 2, -3, WOF_ADD);
				scale(Hand1, -.025, -.025, WOF_ADD);
				flags(Hand1, PSPF_INTERPOLATE, (true && !ps(Hand1).firstTic));
}break;
case 3: {
move(Hand1, 90, 24, .75);
				ps(Hand1).scale = Vec(.7,.7)+(ps(Hand1).scale-Vec(.7,.7))*.7;
				ps(Hand1).rotation = -40+(ps(Hand1).rotation+40)*.8;
				flags(Hand1, PSPF_INTERPOLATE, (true && !ps(Hand1).firstTic));
}break;
case 4: {
move(Hand1, 90, 24, .75);
				ps(Hand1).scale = Vec(.7,.7)+(ps(Hand1).scale-Vec(.7,.7))*.7;
				ps(Hand1).rotation = -40+(ps(Hand1).rotation+40)*.8;
				flags(Hand1, PSPF_INTERPOLATE, (true && !ps(Hand1).firstTic));
}break;
case 5: {
move(Hand1, 90, 24, .75);
				ps(Hand1).scale = Vec(.7,.7)+(ps(Hand1).scale-Vec(.7,.7))*.7;
				ps(Hand1).rotation = -40+(ps(Hand1).rotation+40)*.8;
				flags(Hand1, PSPF_INTERPOLATE, (true && !ps(Hand1).firstTic));
}break;
case 6: {
move(Hand1, 90, 24, .75);
				ps(Hand1).scale = Vec(.7,.7)+(ps(Hand1).scale-Vec(.7,.7))*.7;
				ps(Hand1).rotation = -40+(ps(Hand1).rotation+40)*.8;
				flags(Hand1, PSPF_INTERPOLATE, (true && !ps(Hand1).firstTic));
}break;
case 7: {
move(Hand1, 90, 24, .75);
				ps(Hand1).scale = Vec(.7,.7)+(ps(Hand1).scale-Vec(.7,.7))*.7;
				ps(Hand1).rotation = -40+(ps(Hand1).rotation+40)*.8;
				flags(Hand1, PSPF_INTERPOLATE, (true && !ps(Hand1).firstTic));
}break;
case 8: {
move(Hand1, 90, 24, .75);
				ps(Hand1).scale = Vec(.7,.7)+(ps(Hand1).scale-Vec(.7,.7))*.7;
				ps(Hand1).rotation = -40+(ps(Hand1).rotation+40)*.8;
				flags(Hand1, PSPF_INTERPOLATE, (true && !ps(Hand1).firstTic));
}break;
case 9: {
move(Hand1, 90, 24, .75);
				ps(Hand1).scale = Vec(.7,.7)+(ps(Hand1).scale-Vec(.7,.7))*.7;
				ps(Hand1).rotation = -40+(ps(Hand1).rotation+40)*.8;
				flags(Hand1, PSPF_INTERPOLATE, (true && !ps(Hand1).firstTic));
}break;
case 10: {
overlay(Hand, "HandIdle2Hold");
}break;
case 11: {
offset(Hand, ps(bodyId()).x -10, ps(bodyId()).y + 29);
				pivot(Hand, 1, 0);
				scale(Hand, .8, .8);
				rotate(Hand, -29);



				barrelSpeed *= .2;
				misc = random(0, .3);
				offset(bodyId(), 0, misc, WOF_ADD);
}break;
case 12: {
if(misc>0){
					if(misc<3){
						misc += 1;
						if(misc<3)offset(bodyId(), 0, std::fmod(misc,1.), WOF_ADD);
						else offset(bodyId(), 0, (std::fmod(misc,1.))*.5, WOF_ADD);
					}
					else {
						double Move = Min(misc-3, .05);
						offset(bodyId(), 0, -Move*2.5, WOF_ADD);
						misc -= Move;
						if(misc-3==0)misc = 0;
					}
				}
				else if(!manualHand){
					misc--;
				}
				barrelSpeed *= .1;
				offset(Hand, ps(bodyId()).x -10, ps(bodyId()).y + 30, WOF_INTERPOLATE);
				dontSpin = true;
				flags(Hand, PSPF_INTERPOLATE, (true && !ps(Hand).firstTic));
				if(!(oldButtons&BT_RELOAD) && manualHand)set(Hand, ps(Hand).pc+1);
				if(buttons&BT_USE || (!manualHand && misc<-7)){
					offset(Hand, -2, -2, WOF_ADD);
					clear(Hand, Hand);
					overlay(Hand1, "HandIdle2Back");
				}
}break;
case 13: {
barrelSpeed = 1;
				offset(Hand, ps(bodyId()).x -10, ps(bodyId()).y + 30, WOF_INTERPOLATE);
				dontSpin = true;
				flags(Hand, PSPF_INTERPOLATE, (true && !ps(Hand).firstTic));
}break;
case 14: {
barrelSpeed = 1;
				offset(Hand, .75, -.75, WOF_ADD);
				rotate(Hand, -.5, WOF_ADD);
				dontSpin = true;
}break;
case 15: {
barrelSpeed = 1;
				offset(Hand, .75, -.75, WOF_ADD);
				rotate(Hand, -.5, WOF_ADD);
				dontSpin = true;
}break;
case 16: {
barrelSpeed = 1;
				offset(Hand, .75, -.75, WOF_ADD);
				rotate(Hand, -.5, WOF_ADD);
				dontSpin = true;
}break;
case 17: {
barrelSpeed = 0;
				offset(Hand, ps(bodyId()).x -7, ps(bodyId()).y + 27, WOF_INTERPOLATE);
				dontSpin = true;
}break;
case 18: {
dontSpin = dontStop = false;
				offset(Hand, -30, 20, WOF_ADD);
				rotate(Hand, 20, WOF_ADD);
				barrelSpeed -= (counterClock?-10:10);
}break;
case 19: {
offset(Hand, -50, 80, WOF_INTERPOLATE);
				rotate(Hand, 5, WOF_ADD);
				barrelSpeed -= (counterClock?-20:20)*random(1, 2);
				duration(irandom(2, 4));
}break;
case 20: {
jumpIf(buttons&BT_RELOAD && !(buttons&BT_USE), "HandIdle3");
}break;
case 21: {
jumpIf(buttons&BT_RELOAD && !(buttons&BT_USE), "HandIdle3");
}break;
case 22: {
pivot(Hand1, 1, 0);
				offset(Hand1, 90, 34);
				scale(Hand1, .72, .72);
				rotate(Hand1, -40);
}break;
case 23: {
move(Hand1, 0, 100, .9);
				ps(Hand1).scale = Vec(.9,.9)+(ps(Hand1).scale-Vec(.9,.9))*.9;
				ps(Hand1).rotation *= .9;
				flags(Hand1, PSPF_INTERPOLATE, (true && !ps(Hand1).firstTic));
}break;
case 24: {
move(Hand1, 0, 100, .9);
				ps(Hand1).scale = Vec(.9,.9)+(ps(Hand1).scale-Vec(.9,.9))*.9;
				ps(Hand1).rotation *= .9;
				flags(Hand1, PSPF_INTERPOLATE, (true && !ps(Hand1).firstTic));
}break;
case 25: {
move(Hand1, 0, 100, .9);
				ps(Hand1).scale = Vec(.9,.9)+(ps(Hand1).scale-Vec(.9,.9))*.9;
				ps(Hand1).rotation *= .9;
				flags(Hand1, PSPF_INTERPOLATE, (true && !ps(Hand1).firstTic));
}break;
case 26: {
move(Hand1, 0, 100, .9);
				ps(Hand1).scale = Vec(.9,.9)+(ps(Hand1).scale-Vec(.9,.9))*.9;
				ps(Hand1).rotation *= .9;
				flags(Hand1, PSPF_INTERPOLATE, (true && !ps(Hand1).firstTic));
}break;
case 27: {
move(Hand1, 0, 100, .9);
				ps(Hand1).scale = Vec(.9,.9)+(ps(Hand1).scale-Vec(.9,.9))*.9;
				ps(Hand1).rotation *= .9;
				flags(Hand1, PSPF_INTERPOLATE, (true && !ps(Hand1).firstTic));
}break;
case 28: {
move(Hand1, 0, 100, .9);
				ps(Hand1).scale = Vec(.9,.9)+(ps(Hand1).scale-Vec(.9,.9))*.9;
				ps(Hand1).rotation *= .9;
				flags(Hand1, PSPF_INTERPOLATE, (true && !ps(Hand1).firstTic));
}break;
case 29: {
move(Hand1, 0, 100, .9);
				ps(Hand1).scale = Vec(.9,.9)+(ps(Hand1).scale-Vec(.9,.9))*.9;
				ps(Hand1).rotation *= .9;
				flags(Hand1, PSPF_INTERPOLATE, (true && !ps(Hand1).firstTic));
}break;
case 30: {
if(!(buttons&BT_RELOAD))set(Hand1, ps(Hand1).pc+1);
}break;
case 31: {

}break;
case 32: {
handPos = 1;

				pivot(Hand, .5, .5);
				offset(Hand, -120+irandom(-10, 5), 50);
				flags(Hand, PSPF_FLIP, true);
				scale(Hand, .9, .9);
				rotate(Hand, -50);
}break;
case 33: {
switch(irandom(-1, 1)){
					case 0:
						{set(current,label("HandIdle3a"));return;}
					case 1:
						{set(current,label("HandIdle3b"));return;}
				}
				return;
}break;
case 34: {
offset(Hand, 5, -10, WOF_ADD);
				rotate(Hand, 5, WOF_ADD);
}break;
case 35: {
offset(Hand, 5, -10, WOF_ADD);
				rotate(Hand, 5, WOF_ADD);
}break;
case 36: {
move(Hand, -70, -50, .7);
				ps(Hand).rotation = -10+(ps(Hand).rotation+10)*.6;
				if(lastRotation==0)duration(irandom(0, 1));
}break;
case 37: {
move(Hand, -70, -50, .7);
				ps(Hand).rotation = -10+(ps(Hand).rotation+10)*.6;
				if(lastRotation==0)duration(irandom(0, 1));
}break;
case 38: {
move(Hand, -70, -50, .7);
				ps(Hand).rotation = -10+(ps(Hand).rotation+10)*.6;
				if(lastRotation==0)duration(irandom(0, 1));
}break;
case 39: {
move(Hand, -70, -50, .7);
				ps(Hand).rotation = -10+(ps(Hand).rotation+10)*.6;
				if(lastRotation==0)duration(irandom(0, 1));
}break;
case 40: {
move(Hand, -70, -50, .7);
				ps(Hand).rotation = -10+(ps(Hand).rotation+10)*.6;
				if(lastRotation==0)duration(irandom(0, 1));
}break;
case 41: {
move(Hand, -70, -50, .7);
				ps(Hand).rotation = -10+(ps(Hand).rotation+10)*.6;
				if(lastRotation==0)duration(irandom(0, 1));
}break;
case 42: {
move(Hand, -70, -50, .7);
				ps(Hand).rotation = -10+(ps(Hand).rotation+10)*.6;
				if(lastRotation==0)duration(irandom(0, 1));
}break;
case 43: {
move(Hand, -70, -50, .7);
				ps(Hand).rotation = -10+(ps(Hand).rotation+10)*.6;
				if(lastRotation==0)duration(irandom(0, 1));
}break;
case 44: {
move(Hand, -70, -50, .7);
				ps(Hand).rotation = -10+(ps(Hand).rotation+10)*.6;
				if(lastRotation==0)duration(irandom(0, 1));
}break;
case 45: {
lastRotation = 0;
				offset(Hand, -115, -10, WOF_INTERPOLATE);
				rotate(Hand, -5, WOF_ADD);



				if(!(exists(AnimLay) && firing))overlay(AnimLay, "ManualRotateAnim");
}break;
case 46: {
barrelSpeed -= (counterClock?-30:30)*random(1, 3);
				barrelSpeed = clamp(barrelSpeed, -40, 40);
				offset(Hand, -10, 40, WOF_ADD);
				rotate(Hand, -10, WOF_ADD);
				dontStop = true;
}break;
case 47: {
offset(Hand, -5, 50, WOF_ADD);
				rotate(Hand, -10, WOF_ADD);
				duration(irandom(1, 3));
				dontStop = true;
}break;
case 48: {
jumpIf(buttons&BT_RELOAD && !(buttons&BT_USE), "HandIdle3");
}break;
case 49: {
rotate(Hand, 0);
}break;
case 50: {
offset(Hand, 20, -30, WOF_ADD);
				rotate(Hand, 5, WOF_ADD);
}break;
case 51: {
offset(Hand, 20, -30, WOF_ADD);
				rotate(Hand, 5, WOF_ADD);
}break;
case 52: {
move(Hand, -50, -50, .6);
				ps(Hand).rotation = 10+(ps(Hand).rotation-10)*.6;
				if(lastRotation==1)duration(irandom(0, 1));
}break;
case 53: {
move(Hand, -50, -50, .6);
				ps(Hand).rotation = 10+(ps(Hand).rotation-10)*.6;
				if(lastRotation==1)duration(irandom(0, 1));
}break;
case 54: {
move(Hand, -50, -50, .6);
				ps(Hand).rotation = 10+(ps(Hand).rotation-10)*.6;
				if(lastRotation==1)duration(irandom(0, 1));
}break;
case 55: {
move(Hand, -50, -50, .6);
				ps(Hand).rotation = 10+(ps(Hand).rotation-10)*.6;
				if(lastRotation==1)duration(irandom(0, 1));
}break;
case 56: {
move(Hand, -50, -50, .6);
				ps(Hand).rotation = 10+(ps(Hand).rotation-10)*.6;
				if(lastRotation==1)duration(irandom(0, 1));
}break;
case 57: {
move(Hand, -50, -50, .6);
				ps(Hand).rotation = 10+(ps(Hand).rotation-10)*.6;
				if(lastRotation==1)duration(irandom(0, 1));
}break;
case 58: {
move(Hand, -50, -50, .6);
				ps(Hand).rotation = 10+(ps(Hand).rotation-10)*.6;
				if(lastRotation==1)duration(irandom(0, 1));
}break;
case 59: {
move(Hand, -50, -50, .6);
				ps(Hand).rotation = 10+(ps(Hand).rotation-10)*.6;
				if(lastRotation==1)duration(irandom(0, 1));
}break;
case 60: {
move(Hand, -50, -50, .6);
				ps(Hand).rotation = 10+(ps(Hand).rotation-10)*.6;
				if(lastRotation==1)duration(irandom(0, 1));
}break;
case 61: {
move(Hand, -50, -50, .6);
				ps(Hand).rotation = 10+(ps(Hand).rotation-10)*.6;
				if(lastRotation==1)duration(irandom(0, 1));
}break;
case 62: {
lastRotation = 1;
				offset(Hand, -40, 10, WOF_ADD);
				rotate(Hand, -2, WOF_ADD);
}break;
case 63: {
barrelSpeed -= (counterClock?-30:30)*random(1, 3);
				barrelSpeed = clamp(barrelSpeed, -40, 40);
				offset(Hand, -50, 30, WOF_ADD);
				rotate(Hand, -5, WOF_ADD);
				dontStop = true;
}break;
case 64: {
offset(Hand, -40, 30, WOF_ADD);
				rotate(Hand, -10, WOF_ADD);
				dontStop = true;
}break;
case 65: {
offset(Hand, -40, 30, WOF_ADD);
				rotate(Hand, -10, WOF_ADD);
				dontStop = true;
}break;
case 66: {
offset(Hand, -40, 30, WOF_ADD);
				rotate(Hand, -10, WOF_ADD);
				dontStop = true;
}break;
case 67: {
duration(irandom(0, 3));
}break;
case 68: {
jumpIf(buttons&BT_RELOAD && !(buttons&BT_USE), "HandIdle3");
}break;
case 69: {
rotate(Hand, 0);
				offset(Hand, -170, 30);
}break;
case 70: {
offset(Hand, 10, -20, WOF_ADD);
				rotate(Hand, 8, WOF_ADD);
}break;
case 71: {
offset(Hand, 10, -20, WOF_ADD);
				rotate(Hand, 8, WOF_ADD);
}break;
case 72: {
offset(Hand, 10, -20, WOF_ADD);
				rotate(Hand, 8, WOF_ADD);
}break;
case 73: {
move(Hand, -50, -30, .6);
				ps(Hand).rotation = 40+(ps(Hand).rotation-40)*.7;
				if(lastRotation==2)duration(irandom(0, 1));
}break;
case 74: {
move(Hand, -50, -30, .6);
				ps(Hand).rotation = 40+(ps(Hand).rotation-40)*.7;
				if(lastRotation==2)duration(irandom(0, 1));
}break;
case 75: {
move(Hand, -50, -30, .6);
				ps(Hand).rotation = 40+(ps(Hand).rotation-40)*.7;
				if(lastRotation==2)duration(irandom(0, 1));
}break;
case 76: {
move(Hand, -50, -30, .6);
				ps(Hand).rotation = 40+(ps(Hand).rotation-40)*.7;
				if(lastRotation==2)duration(irandom(0, 1));
}break;
case 77: {
move(Hand, -50, -30, .6);
				ps(Hand).rotation = 40+(ps(Hand).rotation-40)*.7;
				if(lastRotation==2)duration(irandom(0, 1));
}break;
case 78: {
move(Hand, -50, -30, .6);
				ps(Hand).rotation = 40+(ps(Hand).rotation-40)*.7;
				if(lastRotation==2)duration(irandom(0, 1));
}break;
case 79: {
move(Hand, -50, -30, .6);
				ps(Hand).rotation = 40+(ps(Hand).rotation-40)*.7;
				if(lastRotation==2)duration(irandom(0, 1));
}break;
case 80: {
move(Hand, -50, -30, .6);
				ps(Hand).rotation = 40+(ps(Hand).rotation-40)*.7;
				if(lastRotation==2)duration(irandom(0, 1));
}break;
case 81: {
move(Hand, -50, -30, .6);
				ps(Hand).rotation = 40+(ps(Hand).rotation-40)*.7;
				if(lastRotation==2)duration(irandom(0, 1));
}break;
case 82: {
lastRotation = 2;
				offset(Hand, -40, -10, WOF_ADD);
				rotate(Hand, -5, WOF_ADD);
}break;
case 83: {
barrelSpeed -= (counterClock?-30:30)*random(1, 3);
				barrelSpeed = clamp(barrelSpeed, -40, 40);
				offset(Hand, -50, 5, WOF_ADD);
				rotate(Hand, -15, WOF_ADD);
				dontStop = true;
}break;
case 84: {
jumpIf(buttons&BT_RELOAD && irandom(0, 1), "HandIdle3bAltEnd");
}break;
case 85: {
offset(Hand, -30, 40, WOF_ADD);
				rotate(Hand, -10, WOF_ADD);
				dontStop = true;
}break;
case 86: {
offset(Hand, -30, 40, WOF_ADD);
				rotate(Hand, -10, WOF_ADD);
				dontStop = true;
}break;
case 87: {
offset(Hand, -30, 40, WOF_ADD);
				rotate(Hand, -10, WOF_ADD);
				dontStop = true;
}break;
case 88: {
duration(irandom(0, 3));
}break;
case 89: {
jumpIf(buttons&BT_RELOAD && !(buttons&BT_USE), "HandIdle3");
}break;
case 90: {
offset(Hand, -30, 10, WOF_ADD);
				rotate(Hand, -5, WOF_ADD);
				dontStop = true;
}break;
case 91: {
offset(Hand, -30, 10, WOF_ADD);
				rotate(Hand, -5, WOF_ADD);
				dontStop = true;
}break;
case 92: {
offset(Hand, -30, 10, WOF_ADD);
				rotate(Hand, -5, WOF_ADD);
				dontStop = true;
}break;
case 93: {
offset(Hand, -10, 5, WOF_ADD);
				rotate(Hand, -2, WOF_ADD);

				duration(irandom(0, 1));
}break;
case 94: {
offset(Hand, -5, 2, WOF_ADD);
				rotate(Hand, -.5, WOF_ADD);
}break;
case 95: {
offset(Hand, -2, 1, WOF_ADD);
}break;
case 96: {
if(!(buttons&BT_RELOAD))return;

				switch(irandom(0, 2)){
					case 0:
						set(current, label("HandIdle3")+4);
						return;
					case 1:
						set(current, label("HandIdle3a")+3);
						return;
					case 2:
						set(current, label("HandIdle3b")+3);
						return;
				}
}break;
case 97: {
offset(Hand, 2, 3, WOF_ADD);
				rotate(Hand, -1, WOF_ADD);
}break;
case 98: {
offset(Hand, 4, 7, WOF_ADD);
				rotate(Hand, -4, WOF_ADD);
}break;
case 99: {
offset(Hand, 10, 15, WOF_ADD);
				rotate(Hand, -8, WOF_ADD);
}break;
case 100: {
offset(Hand, 10, 15, WOF_ADD);
				rotate(Hand, -8, WOF_ADD);
}break;
case 101: {
offset(Hand, 10, 15, WOF_ADD);
				rotate(Hand, -8, WOF_ADD);
}break;
case 102: {
[&](){auto arg0=bodyId();auto arg1=-irandom(2, 4);auto arg2=irandom(3, 4);auto arg3=WOF_ADD;return offset(arg0,arg1,arg2,arg3);}();
}break;
case 103: {
[&](){auto arg0=bodyId();auto arg1=-random(.5, 1);auto arg2=random(.5, 1.5);auto arg3=WOF_ADD;return offset(arg0,arg1,arg2,arg3);}();
}break;
case 104: {
[&](){auto arg0=bodyId();auto arg1=-irandom(3, 4);auto arg2=irandom(2, 3);auto arg3=WOF_ADD;return offset(arg0,arg1,arg2,arg3);}();
}break;
case 105: {
[&](){auto arg0=bodyId();auto arg1=-random(.5, 1.5);auto arg2=random(.5, 1);auto arg3=WOF_ADD;return offset(arg0,arg1,arg2,arg3);}();
}break;
case 106: {
[&](){auto arg0=bodyId();auto arg1=-irandom(3, 4);auto arg2=irandom(.5, 1);auto arg3=WOF_ADD;return offset(arg0,arg1,arg2,arg3);}();
}break;
case 107: {
[&](){auto arg0=bodyId();auto arg1=-random(.5, 1.5);auto arg2=random(0, .25);auto arg3=WOF_ADD;return offset(arg0,arg1,arg2,arg3);}();
}break;
case 108: {
move(bodyId(), 0, 0, .99);
}break;
case 109: {
move(bodyId(), 0, 0, .99);
}break;
case 110: {
move(bodyId(), 0, 0, .95);
}break;
case 111: {
move(bodyId(), 0, 0, .9);
}break;
case 112: {
move(bodyId(), 0, 0, .8);
}break;
case 113: {
move(bodyId(), 0, 0, .8);
}break;
case 114: {
move(bodyId(), 0, 0, .8);
}break;
case 115: {
move(bodyId(), 0, 0, .8);
}break;
case 116: {
move(bodyId(), 0, 0, .8);
}break;
case 117: {
move(bodyId(), 0, 0, .8);
}break;
case 118: {
move(bodyId(), 0, 0, .8);
}break;
case 119: {
move(bodyId(), 0, 0, .8);
}break;
case 120: {
move(bodyId(), 0, 0, .8);
}break;
case 121: {
move(bodyId(), 0, 0, .8);
}break;
case 122: {
move(bodyId(), 0, 0, .8);
}break;
case 123: {
move(bodyId(), 0, 0, .8);
}break;
case 124: {
move(bodyId(), 0, 0, .8);
}break;
case 125: {
move(bodyId(), 0, 0, .8);
}break;
case 126: {
move(bodyId(), 0, 0, .8);
}break;
case 127: {
move(bodyId(), 0, 0, .8);
}break;
case 128: {
move(bodyId(), 0, 0, .8);
}break;
case 129: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 130: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 131: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 132: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 133: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 134: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 135: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 136: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 137: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 138: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 139: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 140: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 141: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 142: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 143: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 144: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 145: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 146: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 147: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 148: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 149: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 150: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 151: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 152: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 153: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 154: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 155: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 156: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 157: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 158: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 159: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 160: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
case 161: {
if(buttons&BT_ATTACK){
					ps(Hand).rotation -= (ps(Hand).y+9)*.3;
					offset(Hand, -(ps(Hand).y+9), (ps(Hand).y+9), WOF_ADD);
				}
				else {
					ps(Hand).rotation -= (ps(Hand).y+9)*.1;
					offset(Hand, -(ps(Hand).y+9)*.1, (ps(Hand).y+9)*.2, WOF_ADD);
				}
}break;
default:break;}}
static const Node* chainNodes(){static const Node nodes[]={
{"MRD1",'G',1,1,false},
{"####",'#',1,2,false},
{"####",'#',1,3,false},
{"####",'#',1,4,false},
{"####",'#',1,5,false},
{"####",'#',1,6,false},
{"####",'#',1,7,false},
{"####",'#',1,8,false},
{"####",'#',1,9,false},
{"####",'#',1,10,false},
{"####",'#',0,-1,false},
{"P1SH",'E',1,12,false},
{"####",'#',1,12,false},
{"####",'#',1,14,false},
{"####",'#',1,15,false},
{"####",'#',1,16,false},
{"####",'#',1,17,false},
{"####",'#',1,18,false},
{"####",'#',1,19,false},
{"####",'#',3,20,false},
{"####",'#',1,21,false},
{"####",'#',1,-1,false},
{"MRD1",'G',1,23,false},
{"####",'#',1,24,false},
{"####",'#',1,25,false},
{"####",'#',1,26,false},
{"####",'#',1,27,false},
{"####",'#',1,28,false},
{"####",'#',1,29,false},
{"####",'#',1,30,false},
{"TNT1",'A',1,30,false},
{"####",'#',0,-1,false},
{"MRD1",'C',1,33,false},
{"####",'#',0,34,false},
{"####",'D',1,35,false},
{"####",'D',1,36,false},
{"####",'#',1,37,false},
{"####",'#',1,38,false},
{"####",'#',1,39,false},
{"####",'#',1,40,false},
{"####",'#',1,41,false},
{"####",'#',1,42,false},
{"####",'#',1,43,false},
{"####",'#',1,44,false},
{"####",'#',1,45,false},
{"####",'#',1,46,false},
{"####",'#',1,47,false},
{"####",'#',1,48,false},
{"####",'#',1,-1,false},
{"####",'#',0,50,false},
{"####",'#',1,51,false},
{"####",'#',1,52,false},
{"####",'#',1,53,false},
{"####",'#',1,54,false},
{"####",'#',1,55,false},
{"####",'#',1,56,false},
{"####",'#',1,57,false},
{"####",'#',1,58,false},
{"####",'#',1,59,false},
{"####",'#',1,60,false},
{"####",'#',1,61,false},
{"####",'#',1,62,false},
{"####",'#',1,63,false},
{"####",'D',1,64,false},
{"####",'#',1,65,false},
{"####",'#',1,66,false},
{"####",'#',1,67,false},
{"####",'#',1,68,false},
{"####",'#',1,-1,false},
{"####",'#',0,70,false},
{"####",'#',1,71,false},
{"####",'#',1,72,false},
{"####",'#',1,73,false},
{"####",'#',1,74,false},
{"####",'#',1,75,false},
{"####",'#',1,76,false},
{"####",'#',1,77,false},
{"####",'#',1,78,false},
{"####",'#',1,79,false},
{"####",'#',1,80,false},
{"####",'#',1,81,false},
{"####",'#',1,82,false},
{"####",'#',1,83,false},
{"####",'D',1,84,false},
{"####",'#',0,85,false},
{"####",'#',1,86,false},
{"####",'#',1,87,false},
{"####",'#',1,88,false},
{"####",'#',1,89,false},
{"####",'#',1,-1,false},
{"####",'#',1,91,false},
{"####",'#',1,92,false},
{"####",'#',1,93,false},
{"####",'#',1,94,false},
{"####",'C',1,95,false},
{"####",'#',1,96,false},
{"####",'#',1,97,false},
{"####",'#',1,98,false},
{"####",'#',1,99,false},
{"####",'#',1,100,false},
{"####",'#',1,101,false},
{"####",'#',1,-1,false},
{"TNT1",'A',1,103,false},
{"TNT1",'A',1,108,false},
{"TNT1",'A',1,105,false},
{"TNT1",'A',1,108,false},
{"TNT1",'A',1,107,false},
{"TNT1",'A',1,108,false},
{"TNT1",'A',1,109,false},
{"TNT1",'A',1,110,false},
{"TNT1",'A',1,111,false},
{"TNT1",'A',1,112,false},
{"TNT1",'A',1,113,false},
{"TNT1",'A',1,114,false},
{"TNT1",'A',1,115,false},
{"TNT1",'A',1,116,false},
{"TNT1",'A',1,117,false},
{"TNT1",'A',1,118,false},
{"TNT1",'A',1,119,false},
{"TNT1",'A',1,120,false},
{"TNT1",'A',1,121,false},
{"TNT1",'A',1,122,false},
{"TNT1",'A',1,123,false},
{"TNT1",'A',1,124,false},
{"TNT1",'A',1,125,false},
{"TNT1",'A',1,126,false},
{"TNT1",'A',1,127,false},
{"TNT1",'A',1,128,false},
{"TNT1",'A',1,-1,false},
{"####",'#',1,130,false},
{"####",'#',1,131,false},
{"####",'#',1,132,false},
{"####",'#',1,133,false},
{"####",'#',1,134,false},
{"####",'#',1,135,false},
{"####",'#',1,136,false},
{"####",'#',1,137,false},
{"####",'#',1,138,false},
{"####",'#',1,139,false},
{"####",'#',1,140,false},
{"####",'#',1,141,false},
{"####",'#',1,142,false},
{"####",'#',1,143,false},
{"####",'#',1,144,false},
{"####",'#',1,145,false},
{"####",'#',1,146,false},
{"####",'#',1,147,false},
{"####",'#',1,148,false},
{"####",'#',1,149,false},
{"####",'#',1,150,false},
{"####",'#',1,151,false},
{"####",'#',1,152,false},
{"####",'#',1,153,false},
{"####",'#',1,154,false},
{"####",'#',1,155,false},
{"####",'#',1,156,false},
{"####",'#',1,157,false},
{"####",'#',1,158,false},
{"####",'#',1,159,false},
{"####",'#',1,160,false},
{"####",'#',1,161,false},
{"####",'#',1,-1,false},
};return nodes;}
