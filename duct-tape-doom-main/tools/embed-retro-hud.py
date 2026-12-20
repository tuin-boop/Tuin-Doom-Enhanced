"""Embed DOOM Retro's original widescreen status bar, without image changes."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]/'assets/doomretro-hud'
data=(root/'STBAR.png').read_bytes()
lines=['// Original DOOM Retro STBAR; see README.md and DOOM-RETRO-GPL-3.0.md.','#pragma once','static const unsigned char retroStatusBarPNG[]={']
lines.extend(','.join(map(str,data[i:i+32]))+',' for i in range(0,len(data),32))
lines.append('};')
(root/'embedded.h').write_text('\n'.join(lines)+'\n',encoding='ascii')
