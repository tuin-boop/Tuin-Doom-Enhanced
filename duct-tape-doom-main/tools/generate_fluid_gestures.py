"""Compile selected original FluidWeapons overlay states; never infer timing by hand."""
from pathlib import Path
import re,zipfile,hashlib
root=Path(__file__).resolve().parents[1]
pack=root.parent/'launcher/mods/FluidWeapons.pk3'
z=zipfile.ZipFile(pack)
def source(name):
 return z.read(next(n for n in z.namelist() if n.lower().endswith('/'+name.lower()+'.zsc'))).decode('utf-8-sig')
def splitargs(s):
 out=[];start=depth=0
 for i,c in enumerate(s):
  if c=='(':depth+=1
  if c==')':depth-=1
  if c==',' and depth==0:out.append(s[start:i].strip());start=i+1
 return out+[s[start:].strip()]
def translate(s):
 # Camera quakes are handled separately from screen-space psprites.
 s=re.sub(r'if\([^{}]*MRIntW_ScreenShake>1[^{}]*\)\s*\{[^{}]*\}','',s,flags=re.S)
 s=re.sub(r'A_PushingShake\([^;]*;','',s)
 s=re.sub(r'A_(?:DoVanillaDisplay|GlovesColor)\(\);','',s)
 def sound(m):
  args=splitargs(m[1]);name=args[0].replace('invoker.Snd','');vol='1';pitch='1'
  for a in args[1:]:
   if a.startswith('volume:'):vol=a[7:]
   if a.startswith('pitch:'):pitch=a[6:]
  return 'sound("'+name+'",'+vol+','+pitch+');'
 s=re.sub(r'A_StartSound\((.*?)\);',sound,s,flags=re.S)
 s=s.replace('if(GetRenderStyle()!=STYLE_Normal && Alpha<1 && GetCVar("r_drawfuzz")!=0)','if(false)')
 s=s.replace('!InStateSequence(Player.GetPSprite(Lay1).CurState, invoker.FindState("GunFire"))','true')
 s=s.replace('invoker.Handler && invoker.Handler.Interpolate','true')
 s=s.replace('InStateSequence(Player.FindPSprite(AnimLay).CurState, invoker.FindState("GunFire"))','firing')
 for old,new in [('Speed','barrelSpeed'),('HandPos','handPos'),('ManualHand','manualHand'),('LastRot','lastRotation'),('ConterClock','counterClock'),('DontSpin','dontSpin'),('DontStop','dontStop')]:s=s.replace('invoker.'+old,new)
 s=s.replace('GetCVar("MRIntW_ChaingunStopTime")','.3').replace('Switch(','switch(').replace('Case ','case ').replace('Break;','break;').replace('Clamp(','clamp(')
 s=s.replace('invoker.Handler','true').replace('invoker.Power','ledPower').replace('invoker.AnimLEDs','ledSequence').replace('invoker.LEDsScale','ledScales').replace('invoker.LEDs','ledPositions')
 s=s.replace('For(','for(').replace('Array<int>','std::vector<int>').replace('.Push(','.push_back(').replace('.Size()','.size()').replace('.Clear()','.clear()').replace('.Pop()','.pop_back()')
 s=re.sub(r'Frames.Delete\((\w+)\)',r'Frames.erase(Frames.begin()+\1)',s)
 s=s.replace('A_OverlayRenderStyle(','style(').replace('A_OverlayAlpha(','alpha(').replace('A_OverlayTranslation(','translation(')
 s=s.replace('CountInv(invoker.AmmoType1)','rocketAmmo').replace('Player.Cmd.Buttons','buttons').replace('Player.OldButtons','oldButtons').replace('invoker.MiscVec','miscVec')
 s=s.replace('Player.SetPsprite'  ,'set').replace('Player.GetPSprite','ps').replace('Player.FindPSprite','exists')
 s=s.replace('invoker.FindState','label').replace('FindState','label').replace('OverlayId()','current')
 s=s.replace('A_Overlay(','overlay(').replace('A_ClearOverlays(','clear(').replace('A_OverlayOffset(','offset(').replace('A_OverlayScale(','scale(').replace('A_OverlayRotate(','rotate(').replace('A_OverlayPivot(','pivot(').replace('A_OverlayMoveTo(','move(').replace('A_OverlayFlags(','flags(').replace('A_SetTics(','duration(')
 s=s.replace('A_JumpIf(','jumpIf(').replace('CRandomPick(','pick(').replace('CRandom(','irandom(').replace('CFRandom(','random(')
 s=s.replace('GetAge()','clock').replace('i_timescale','1.0').replace('invoker.Muzzle','muzzle').replace('invoker.MiscFloat','misc').replace('invoker.InterpolateMuzzle','interpolateMuzzle')
 for old,new in [('Rotation','rotation'),('Scale','scale'),('Pivot','pivot'),('FirstTic','firstTic'),('CurState','pc'),('Tics','tics'),('Frame','frame'),('Alpha','alpha'),('X','x'),('Y','y')]:s=re.sub(r'\.'+old+r'\b','.'+new,s,flags=re.I)
 s=re.sub(r'exists\(([^()]+)\)\.',r'ps(\1).',s)
 s=s.replace('misc%1','std::fmod(misc,1.)')
 s=s.replace('miscVec = (','miscVec = Vec(').replace('.bInterpolate','.interpolate')
 s=re.sub(r'Return ResolveState\("([^"]+)"\);',r'{set(current,label("\1"));return;}',s)
 s=s.replace('Return ResolveState(Null);','return;')
 s=s.replace('Return;','return;').replace('Vector2 ','Vec ').replace('Double ','double ')
 s=re.sub(r'(?<![\w])\(([-.\d]+),\s*([-.\d]+)\)',r'Vec(\1,\2)',s)
 s=s.replace('"LEDsAnim"','"LEDsAnim"')
 # ZScript evaluates call arguments left to right; C++ leaves their order unspecified.
 for func in ['offset','scale','pivot','rotate','move','sound','Vec']:
  pattern=re.compile(r'\b'+func+r'\(');pos=0
  while True:
   m=pattern.search(s,pos)
   if not m:break
   end=m.end();depth=1
   while depth:
    if s[end]=='(':depth+=1
    if s[end]==')':depth-=1
    end+=1
   args=splitargs(s[m.end():end-1])
   if sum(('random(' in a or 'pick(' in a) for a in args)>1:
    call='[&](){'+''.join('auto arg'+str(i)+'='+a+';' for i,a in enumerate(args))+'return '+func+'('+','.join('arg'+str(i) for i in range(len(args)))+');}()'
    s=s[:m.start()]+call+s[end:];pos=m.start()+len(call)
   else:pos=end
 if re.search(r'\b(?:invoker|Player|A_)',s):raise ValueError('Untranslated action: '+s)
 return s.strip().replace('LayHand2','hand2()').replace('Lay2','muzzleId()').replace('LayHand','handId()').replace('Lay1','bodyId()')
def program(name,start,end):
 s=re.sub(r'/\*.*?\*/','',source(name),flags=re.S);s=re.sub(r'//[^\n]*','',s)
 s=s[s.index('\n\t\t'+start+':'):s.index('\n\t\t'+end+':')]
 if name=='BFG9000':
  full=re.sub(r'//[^\n]*','',source(name))
  s+='\n'+full[full.index('\n\t\tGunLEDs:'):full.index('\n\t\tGunFlash:')]
 if name=='Chaingun':
  full=re.sub(r'//[^\n]*','',source(name))
  s+='\n'+full[full.index('\n\t\tHandBackoff:'):full.index('\n\t\tSelect:')]
 nodes=[];labels={};pos=0
 token=re.compile(r'\s*(?:(\w+):|([A-Z0-9#]{4})\s+([A-Z#]+)\s+(\d+)(?:\s+(BRIGHT))?|(Stop|Wait|Loop);|Goto\s+([\w+]+);)',re.I)
 lastlabel=0
 while pos<len(s):
  m=token.match(s,pos)
  if not m:
   if not s[pos:].strip():break
   raise ValueError(s[pos:pos+100])
  pos=m.end()
  if m[1]:labels[m[1]]=len(nodes);lastlabel=len(nodes);continue
  if m[6] or m[7]:
   op=m[6]
   nodes[-1]['next']= -1 if op=='Stop' else len(nodes)-1 if op=='Wait' else lastlabel if op=='Loop' else m[7]
   continue
  pos0=pos
  while pos<len(s) and s[pos].isspace():pos+=1
  if s[pos]==';':body='';pos+=1
  elif s[pos]=='{':
   b=pos;depth=1;pos+=1
   while depth:
    if s[pos]=='{':depth+=1
    if s[pos]=='}':depth-=1
    pos+=1
   body=s[b+1:pos-1]
  else:
   b=pos;pos=s.index(';',pos)+1;body=s[b:pos]
  for frame in m[3]:nodes.append(dict(sprite=m[2],frame=frame,tics=int(m[4]),action=translate(body),next=None,bright=bool(m[5])))
 for i,n in enumerate(nodes):
  if n['next'] is None:n['next']=i+1
  if isinstance(n['next'],str):
   parts=n['next'].split('+');n['next']=labels.get(parts[0],-1)+(int(parts[1]) if len(parts)>1 else 0)
 return nodes,labels
programs=[program('Plasmagun','PushingMuzzle','GunShowingHand'),program('BFG9000','HandHitTheGun','GunShowingHand'),program('RocketLauncher','ShowingRocket','GunShowingHand'),program('Chaingun','HandIdle2','GunShowingHand')]
out=['// Generated from FluidWeapons.pk3 SHA256 '+hashlib.sha256(pack.read_bytes()).hexdigest()+'. Do not edit.']
for which,(nodes,labels) in enumerate(programs):
 prefix=['plasma','bfg','rocket','chain'][which]
 out.append('int '+(prefix+'Label')+'(const std::string& name)const{')
 for name,at in labels.items():out.append(f'if(name=="{name}")return {at};')
 out.append('return -1;}')
 out.append('void '+(prefix+'Action')+'(int state){switch(state){')
 for i,n in enumerate(nodes):out.append('case '+str(i)+': {\n'+n['action']+'\n}break;')
 out.append('default:break;}}')
 out.append('static const Node* '+(prefix+'Nodes')+'(){static const Node nodes[]={')
 for n in nodes:out.append('{"'+n['sprite']+'",\''+n['frame']+'\','+str(n['tics'])+','+str(n['next'])+','+str(n['bright']).lower()+'},')
 out.append('};return nodes;}')
(root/'platform/fluid_gesture_states.h').write_text('\n'.join(line.rstrip() for line in '\n'.join(out).replace('\r','').splitlines())+'\n', newline='\n')
print('Generated original states:',[len(x[0]) for x in programs])
