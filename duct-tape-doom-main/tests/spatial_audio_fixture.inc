void Reverb_SetEars(reverb_t *r,int on) { (void)r;(void)on; }
void Hrtf_Start(hrtf_voice_t *v,int head,float a,float e,float p)
{ (void)v;(void)head;(void)a;(void)e;(void)p;CHECK(0 && "Speaker fixture must not start HRTF"); }
void Hrtf_Aim(hrtf_voice_t *v,float a,float e,float p)
{ (void)v;(void)a;(void)e;(void)p;CHECK(0 && "Speaker fixture must not aim HRTF"); }
void Hrtf_Process(hrtf_voice_t *v,const float *mono,float *stereo,int count)
{ (void)v;(void)mono;(void)stereo;(void)count;CHECK(0 && "Speaker fixture must not process HRTF"); }
void RoomGrid_Stop(void) {}
void RoomRecords_Follow(void) {}
int RoomRecords_KeyAt(float x,float y) { (void)x;(void)y;return -1; }
const room_record_t *RoomRecords_Get(int key) { (void)key;return NULL; }
void RoomRecords_Glass(int line) { (void)line; }
void RoomTails_Init(int rate) { (void)rate; }
void RoomTails_Set(int on) { (void)on; }
void RoomTails_Follow(void) {}
void RoomTails_Stop(void) {}
int RoomTails_Listen(int key,float facing) { (void)key;(void)facing;return 0; }
void RoomTails_Process(const float *send,float *stereo,int frames,float amount)
{ (void)send;(void)stereo;(void)frames;(void)amount; }
void RoomTails_Glass(int line,int whole) { (void)line;(void)whole; }
void RoomTails_Clear(void) {}
void RoomTails_SetEars(int on) { (void)on; }
void RoomTails_Forget(void) {}
int RoomTails_Beyond(int key,int separation) { (void)key;(void)separation;return 0; }
void RoomTails_ProcessBeyond(const float *send,float *stereo,int frames,float amount)
{ (void)send;(void)stereo;(void)frames;(void)amount; }
void RoomReverbs_Init(int rate) { (void)rate; }
void RoomReverbs_SetEars(int on) { (void)on; }
void RoomReverbs_Clear(void) {}
int RoomReverbs_Claim(int key,const room_record_t *record) { (void)key;(void)record;return -1; }
void RoomReverbs_Expire(void) {}
void RoomReverbs_SetPath(int slot,float gain,float cutoff,int separation)
{ (void)slot;(void)gain;(void)cutoff;(void)separation; }
void RoomReverbs_Path(const room_record_t *record,float *gain,float *cutoff,float *x,float *y)
{ (void)record;*gain=0;*cutoff=OCCLUSION_OPEN_HZ;*x=*y=0; }
void RoomReverbs_SetCount(int count) { (void)count; }
void RoomReverbs_Begin(int count) { (void)count; }
float *RoomReverbs_Send(int slot) { (void)slot;return NULL; }
void RoomReverbs_Mix(float *stereo,int count,float amount) { (void)stereo;(void)count;(void)amount; }
