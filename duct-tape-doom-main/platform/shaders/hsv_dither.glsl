// Adapted from user-supplied HSV Dither 1.3 by Immorpher.
// Upstream credits and original source: assets/hsv-dither/.
vec3 hsvd_rgb2hsv(vec3 c)
{
    vec4 K = vec4(0.0, -1.0 / 3.0, 2.0 / 3.0, -1.0);
    vec4 p = mix(vec4(c.bg, K.wz), vec4(c.gb, K.xy), step(c.b, c.g));
    vec4 q = mix(vec4(p.xyw, c.r), vec4(c.r, p.yzx), step(p.x, c.r));
    float d = q.x - min(q.w, q.y);
    float e = 1.0e-10;
    return vec3(abs(q.z + (q.w - q.y) / (6.0 * d + e)), d / (q.x + e), q.x);
}
vec3 hsvd_hsv2rgb(vec3 c)
{
    vec4 K = vec4(1.0, 2.0 / 3.0, 1.0 / 3.0, 3.0);
    vec3 p = abs(fract(c.xxx + K.xyz) * 6.0 - K.www);
    return c.z * mix(K.xxx, clamp(p - K.xxx, 0.0, 1.0), c.y);
}
float hsvd_scanline(vec2 position) {
	int y = int(mod(position.y, 2.0));
	float hsvd_scanline[2] = float[2](0.333,0.666);
	return hsvd_scanline[y];
}
float hsvd_tate(vec2 position) {
	int x = int(mod(position.x, 2.0));
	float hsvd_tate[2] = float[2](0.333,0.666);
	return hsvd_tate[x];
}
float hsvd_checker(vec2 position) {
	int x = int(mod(position.x, 2.0));
	int y = int(mod(position.y, 2.0));
	int index = x + y * 2;
	float check[4] = float[4](0.333,0.666,0.666,0.333);
	return check[index];
}
float hsvd_grid2x2(vec2 position) {
	int x = int(mod(position.x, 2.0));
	int y = int(mod(position.y, 2.0));
	int index = x + y * 2;
	float grid[4] = float[4](0.75,0.5,0.5,0.25);
	return grid[index];
}
float hsvd_bayer2x2(vec2 position) {
	int x = int(mod(position.x, 2.0));
	int y = int(mod(position.y, 2.0));
	int index = x + y * 2;
	float bayer[4] = float[4](0.2,0.6,0.8,0.4);
	return bayer[index];
}
float hsvd_magic3x3(vec2 position) {
	int x = int(mod(position.x, 3.0));
	int y = int(mod(position.y, 3.0));
	int index = x + y * 3;
	float magic[9] = float[9](0.2,0.7,0.6,0.9,0.5,0.1,0.4,0.3,0.8);
	return magic[index];
}
float hsvd_zigzag(vec2 position) {
	int x = int(mod(position.x, 4.0));
	int y = int(mod(position.y, 4.0));
	int index = x + y * 4;
	float ziag[16] = float[16](0.75,0.5,0.25,0.5,0.5,0.75,0.5,0.75,0.25,0.5,0.75,0.5,0.5,0.25,0.5,0.25);
	return ziag[index];
}
float hsvd_bayer8x8(vec2 position) {
	int x = int(mod(position.x, 8.0));
	int y = int(mod(position.y, 8.0));
	int index = x + y * 8;
	float bayer[64] = float[64](0.01538461538,0.5076923077,0.1384615385,0.6307692308,0.04615384615,0.5384615385,0.1692307692,0.6615384615,0.7538461538,0.2615384615,0.8769230769,0.3846153846,0.7846153846,0.2923076923,0.9076923077,0.4153846154,0.2,0.6923076923,0.07692307692,0.5692307692,0.2307692308,0.7230769231,0.1076923077,0.6,0.9384615385,0.4461538462,0.8153846154,0.3230769231,0.9692307692,0.4769230769,0.8461538462,0.3538461538,0.06153846154,0.5538461538,0.1846153846,0.6769230769,0.03076923077,0.5230769231,0.1538461538,0.6461538462,0.8,0.3076923077,0.9230769231,0.4307692308,0.7692307692,0.2769230769,0.8923076923,0.4,0.2461538462,0.7384615385,0.1230769231,0.6153846154,0.2153846154,0.7076923077,0.09230769231,0.5846153846,0.9846153846,0.4923076923,0.8615384615,0.3692307692,0.9538461538,0.4615384615,0.8307692308,0.3384615385);
	return bayer[index];
}
float hsvd_ilgnoise(vec2 position) {
	vec2 wavenum = vec2(0.06711056,0.00583715);
	return fract(52.9829189*dot(wavenum,position));
}
float hsvd_diagonal(vec2 position) {
	vec2 wavenum = vec2(0.2501,-0.1999);
	return 2*abs(fract(dot(wavenum,position))-0.5);
}
float hsvd_staticnoise(vec2 position){
	vec2 wavenum = vec2(78.233,12.9898)+hsvd_ilgnoise(position);
	return fract(sin(dot(position,wavenum))*43758.5453);
}
float hsvd_motionnoise(vec2 position){
	vec2 wavenum = vec2(78.233,12.9898)+hsvd_ilgnoise(position);
	wavenum = wavenum + sin(fract(hsvPattern.y*0.000123456789)*vec2(3498.9854,5023.36357));
	return fract(sin(dot(position,wavenum))*43758.5453);
}
vec4 hsvd_colround(vec2 position, vec4 color){
    float brightness=hsvAdjust.y,saturation=hsvAdjust.z,curve=hsvAdjust.w;
    float blevels=hsvBands.x-1.0,clevels=hsvBands.z-1.0;
    int bdither=int(hsvBands.y),cdither=int(hsvBands.w);

	vec3 c = hsvd_rgb2hsv(color.rgb);
	vec3 ditherlimit = vec3(0,0,0);
	bvec3 compare = bvec3(0,0,0);
	if (saturation > 1) {
		saturation = saturation-1;
		c.y = atan(c.y*saturation)/atan(saturation);
	} else {
		c.y *= saturation;
	}
	if (brightness > 1) {
		brightness = brightness-1;
		c.z = atan(c.z*brightness)/atan(brightness);
	} else {
		c.z *= brightness;
	}
	c.z = atan(c.z*curve)/atan(curve);
	c *= vec3(clevels+1,clevels,blevels);
	vec3 cfloor = floor(c);
	vec3 cceil = ceil(c)-cfloor;
	switch (cdither) {
		case 0: ditherlimit.x = hsvd_bayer2x2(position); break;
		case 1: ditherlimit.x = hsvd_bayer8x8(position); break;
		case 2: ditherlimit.x = hsvd_staticnoise(position); break;
		case 3: ditherlimit.x = hsvd_motionnoise(position); break;
		case 4: ditherlimit.x = hsvd_scanline(position); break;
		case 5: ditherlimit.x = hsvd_checker(position); break;
		case 6: ditherlimit.x = hsvd_magic3x3(position); break;
		case 7: ditherlimit.x = hsvd_grid2x2(position); break;
		case 8: ditherlimit.x = hsvd_ilgnoise(position); break;
		case 9: ditherlimit.x = hsvd_tate(position); break;
		case 10: ditherlimit.x = hsvd_zigzag(position); break;
		case 11: ditherlimit.x = hsvd_diagonal(position); break;
		case 12: ditherlimit.x = 0.5; break;
	}
	ditherlimit.y = ditherlimit.x;
	switch (bdither) {
		case 0: ditherlimit.z = hsvd_bayer2x2(position); break;
		case 1: ditherlimit.z = hsvd_bayer8x8(position); break;
		case 2: ditherlimit.z = hsvd_staticnoise(position); break;
		case 3: ditherlimit.z = hsvd_motionnoise(position); break;
		case 4: ditherlimit.z = hsvd_scanline(position); break;
		case 5: ditherlimit.z = hsvd_checker(position); break;
		case 6: ditherlimit.z = hsvd_magic3x3(position); break;
		case 7: ditherlimit.z = hsvd_grid2x2(position); break;
		case 8: ditherlimit.z = hsvd_ilgnoise(position); break;
		case 9: ditherlimit.z = hsvd_tate(position); break;
		case 10: ditherlimit.z = hsvd_zigzag(position); break;
		case 11: ditherlimit.z = hsvd_diagonal(position); break;
		case 12: ditherlimit.z = 0.5; break;
	}
	compare = greaterThan(c-cfloor,ditherlimit);
	c = cfloor + cceil*vec3(float(compare.x),float(compare.y),float(compare.z));
	c /= vec3(clevels+1,clevels,blevels);
	c.z = tan(atan(curve)*c.z)/curve;
	c = hsvd_hsv2rgb(c);
	return vec4(c,color.w);
}
