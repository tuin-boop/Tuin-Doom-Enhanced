using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Reflection;
using System.Security.Cryptography;
using System.Text;
using System.Threading.Tasks;
using System.Windows.Forms;
using System.Xml.Linq;

internal static class Data {
    internal static readonly string Home = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "DERPSolidMapsLauncher");
    internal static readonly string Screenshots = Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"Screenshots");
    internal static string Quote(string s) {
        var b=new StringBuilder("\"");int slashes=0;
        foreach(char c in s) {
            if(c=='\\') {slashes++;continue;}
            if(c=='\"') {b.Append('\\',slashes*2+1);b.Append(c);}
            else {b.Append('\\',slashes);b.Append(c);}
            slashes=0;
        }
        b.Append('\\',slashes*2);b.Append('"');return b.ToString();
    }
    internal static bool Iwad(string path) {
        try {
            using(var f=File.OpenRead(path)) using(var r=new BinaryReader(f)) {
                if(f.Length<12 || Encoding.ASCII.GetString(r.ReadBytes(4))!="IWAD") return false;
                int n=r.ReadInt32(), off=r.ReadInt32();
                if(n<1 || n>100000 || off<12 || (long)off+(long)n*16>f.Length) return false;
                f.Position=off; bool palette=false, map=false;
                for(int i=0;i<n;i++) { int p=r.ReadInt32(), size=r.ReadInt32(); string name=Encoding.ASCII.GetString(r.ReadBytes(8)).TrimEnd('\0');
                    if(p<0 || size<0 || (long)p+size>f.Length) return false;
                    palette |= name=="PLAYPAL";
                    map |= name=="MAP01" || name=="E1M1";
                }
                return palette && map;
            }
        } catch { return false; }
    }
    internal static string Pk3Issue(string path) {
        if(!Path.GetExtension(path).Equals(".pk3",StringComparison.OrdinalIgnoreCase)) return null;
        if(FluidPack(path)!=0||VoxelPack(path)||NashPack(path)!=0)return null;
        using(var zip=ZipFile.OpenRead(path)) {
            string[] features={"ZSCRIPT","DECORATE","GLDEFS","MAPINFO","ZMAPINFO","VOXELDEF","MODELDEF","TEXTURES","SNDINFO","SNDSEQ","ANIMDEFS","SBARINFO","MENUDEF","CVARINFO","LOADACS","GAMEINFO"};
            foreach(var e in zip.Entries) {
                if(features.Contains(Path.GetFileNameWithoutExtension(e.FullName).ToUpperInvariant()) || e.FullName.StartsWith("filter/",StringComparison.OrdinalIgnoreCase) || e.FullName.StartsWith("shaders/",StringComparison.OrdinalIgnoreCase))
                    return Path.GetFileName(path)+" requires "+e.FullName+".\n\nThis engine loads classic resources and WAD maps from PK3s. It does not implement ZScript, DECORATE, custom shaders or voxels. This mod needs UZDoom/GZDoom.";
            }
        }
        return null;
    }
    // These native animation ports target these exact released packs. Do not
    // silently accept another ZScript mod merely because it has a similar name.
    internal static int FluidPack(string path) {
        if(!Path.GetExtension(path).Equals(".pk3",StringComparison.OrdinalIgnoreCase))return 0;
        string hash;
        using(var sha=SHA256.Create())using(var f=File.OpenRead(path))hash=BitConverter.ToString(sha.ComputeHash(f)).Replace("-","");
        // 1.0.3pre1-GZ is the bundled native port; recognize the older bundled
        // pack too so saved launcher selections are filtered out on upgrade.
        if(hash=="DE1FC6CDC1FA531A37B1E77EA7E2324BC714E53100D19657FD341AC239CFF7DC"||
           hash=="47EE9E7BE5D8118E39B601F5DA3BE0735E3029BAF2AF31CD5245C718BE315E52")return 1;
        if(hash=="6C4E6E6E2FB2CB8741DC434EAC1B4B695D6919E3A984228757C94B271B011D8B")return 2;
        if(hash=="E906D93E31D30CDB25DB6965E2EB8EA9F3A7D2D1AAF635BAB8231ABA80C259DC")return 3;
        return 0;
    }
    // Keep NashGore assets out of the generic scripted PK3 loader.
    internal static int NashPack(string path) {
        if(!Path.GetExtension(path).Equals(".pk3",StringComparison.OrdinalIgnoreCase))return 0;
        using(var zip=ZipFile.OpenRead(path)) {
            var names=new HashSet<string>(zip.Entries.Select(e=>e.FullName),StringComparer.OrdinalIgnoreCase);
            if(!names.Contains("zscript.zc"))return 0;
            if(names.Contains("zscript/NashGore/NashGoreHandler.zc")&&names.Contains("zscript/NashGore/NashGoreGibs.zc"))return 1;
            if(names.Contains("voxeldef.txt")&&names.Contains("voxels/gib0a.kvx")&&names.Contains("voxels/gib9b.kvx"))return 2;
            return 0;
        }
    }
    internal static bool VoxelPack(string path) {
        if(!Path.GetExtension(path).Equals(".pk3",StringComparison.OrdinalIgnoreCase))return false;
        using(var zip=ZipFile.OpenRead(path)) {
            var names=new HashSet<string>(zip.Entries.Select(e=>e.FullName.ToLowerInvariant()));
            return names.Contains("voxeldef.txt")&&names.Contains("voxels/possa.kvx")&&names.Contains("zscript/cheellovox/cheellomonstersdoom1.zc");
        }
    }
    internal static string Arguments(string game,string[] files) {
        var classic=new List<string>();var sounds=new List<string>();string fluid=null,voxels=null,nash=null;bool monsters=false,nashBase=false;
        foreach(string f in files){
            if(!File.Exists(f))throw new IOException("Missing add-on: "+f);
            if(VoxelPack(f)){if(voxels!=null)throw new IOException("Choose only one VoxelDoom pack.");voxels=f;continue;}
            int gore=NashPack(f);
            if(gore==1){nashBase=true;continue;}
            if(gore==2){if(nash!=null)throw new IOException("Choose only one NashGore voxel pack.");nash=f;continue;}
            int pack=FluidPack(f);
            if(pack==1){if(fluid!=null)throw new IOException("Choose only one Fluid Weapons main pack.");fluid=f;sounds.Add(f);}
            else if(pack==2){if(fluid==null)throw new IOException("Place Fluid Weapons above its sound add-on in the list.");sounds.Add(f);}
            else if(pack==3){if(monsters)throw new IOException("Choose only one FluidMonsters pack.");monsters=true;}
            else{string issue=Pk3Issue(f);if(issue!=null)throw new IOException(issue);
                if(IsSigilEpisode(f)&&!WadHas(game,"E4M1"))throw new IOException("SIGIL requires the Ultimate Doom IWAD (DOOM.WAD). Select that IWAD, then keep SIGIL in the add-on list.");
                classic.Add(f);}
        }
        string args="-solidmaps -uzmovement -iwad "+Quote(game);
        if(voxels!=null)args+=" -voxeldoom "+Quote(voxels);
        if(nashBase&&nash==null)throw new IOException("Select nashgore_voxels_official.pk3 for native TuinBlood gibs. The base NashGore scripts cannot run here.");
        if(nash!=null)args+=" -nashvoxels "+Quote(nash);
        if(monsters)args+=" -fluidmonsters";
        if(classic.Count>0)args+=" -file "+String.Join(" ",classic.Select(Quote));
        if(fluid!=null)args+=" -fluidweapons "+Quote(fluid)+" -modsounds "+String.Join(" ",sounds.Select(Quote))+" -fluid-sounds -weaponinterpolation";
        return args;
    }
    internal static bool IsSigilEpisode(string path) { return WadHas(path,"E5M1")||WadHas(path,"E6M1"); }
    internal static bool WadHas(string path,string wanted) {
        if(!Path.GetExtension(path).Equals(".wad",StringComparison.OrdinalIgnoreCase))return false;
        using(var f=File.OpenRead(path))using(var r=new BinaryReader(f)){
            if(f.Length<12)return false;string magic=Encoding.ASCII.GetString(r.ReadBytes(4));if(magic!="IWAD"&&magic!="PWAD")return false;
            int count=r.ReadInt32(),offset=r.ReadInt32();if(count<0||count>100000||offset<12||(long)offset+count*16L>f.Length)return false;
            f.Position=offset;for(int n=0;n<count;++n){r.ReadInt32();r.ReadInt32();if(Encoding.ASCII.GetString(r.ReadBytes(8)).TrimEnd('\0').Equals(wanted,StringComparison.OrdinalIgnoreCase))return true;}
        }return false;
    }
    internal static string BundledResource(string name) {
        byte[] bytes;
        using(var input=Assembly.GetExecutingAssembly().GetManifestResourceStream(name)) {
            if(input==null)throw new IOException("Missing bundled mod: "+name);
            using(var memory=new MemoryStream()){input.CopyTo(memory);bytes=memory.ToArray();}
        }
        string hash;using(var sha=SHA256.Create())hash=BitConverter.ToString(sha.ComputeHash(bytes)).Replace("-","");
        string folder=Path.Combine(Home,"bundled",hash);Directory.CreateDirectory(folder);
        string path=Path.Combine(folder,name);bool valid=false;
        if(File.Exists(path))using(var sha=SHA256.Create())using(var input=File.OpenRead(path))valid=BitConverter.ToString(sha.ComputeHash(input)).Replace("-","")==hash;
        if(!valid)File.WriteAllBytes(path,bytes);
        return path;
    }
    internal static string BundledArguments(string game,string[] files) {
        var bundled=new List<string>{BundledResource("FluidWeapons.pk3"),BundledResource("FluidWeapons-SFX.pk3"),BundledResource("FluidMonsters.pk3")};
        bundled.AddRange(files.Where(f=>FluidPack(f)==0));
        return Arguments(game,bundled.ToArray());
    }
    // A private resource-only PWAD, generated from the player's own Doom II.
    // Never embeds commercial IWAD assets in the distributed executable.
    internal static string[] WithDoom1SuperShotgun(string game,string[] files,string[] iwads) {
        if(!WadHas(game,"E1M1")||WadHas(game,"SHT2A0"))return files;
        var candidates=new[]{Path.Combine(Path.GetDirectoryName(game),"doom2.wad")}.Concat(iwads)
            .Where(File.Exists).Distinct(StringComparer.OrdinalIgnoreCase);
        string support=null;
        foreach(var candidate in candidates){
            try {if(Iwad(candidate)&&WadHas(candidate,"MAP01")&&WadHas(candidate,"SHT2A0")){support=ImportSuperShotgun(candidate);break;}}
            catch(IOException){} catch(UnauthorizedAccessException){}
        }
        string folder=Path.Combine(Home,"super-shotgun");
        if(support==null&&Directory.Exists(folder))support=Directory.GetFiles(folder,"*.wad")
            .FirstOrDefault(p=>WadHas(p,"TSSG_BEG")&&WadHas(p,"SHT2J0")&&WadHas(p,"DSDBCLS")&&!WadHas(p,"MAP01"));
        return support==null?files:new[]{support}.Concat(files).ToArray();
    }
    internal static string ImportSuperShotgun(string source) {
        var sprites=Enumerable.Range(0,10).Select(n=>"SHT2"+(char)('A'+n)+"0").Concat(new[]{"SGN2A0"}).ToArray();
        var sounds=new[]{"DSDSHTGN","DSDBOPN","DSDBLOAD","DSDBCLS"};
        var wanted=new HashSet<string>(sprites.Concat(sounds),StringComparer.OrdinalIgnoreCase);
        var resources=new Dictionary<string,byte[]>(StringComparer.OrdinalIgnoreCase);
        using(var f=File.OpenRead(source))using(var r=new BinaryReader(f)){
            if(f.Length<12||Encoding.ASCII.GetString(r.ReadBytes(4))!="IWAD")throw new IOException("Super shotgun source must be an IWAD.");
            int count=r.ReadInt32(),offset=r.ReadInt32();
            if(count<1||count>100000||offset<12||(long)offset+count*16L>f.Length)throw new IOException("Invalid super shotgun source.");
            for(int n=0;n<count;++n){
                f.Position=offset+n*16L;int pos=r.ReadInt32(),size=r.ReadInt32();string name=Encoding.ASCII.GetString(r.ReadBytes(8)).TrimEnd('\0');
                if(!wanted.Contains(name))continue;
                if(pos<12||size<=0||size>1024*1024||(long)pos+size>f.Length)throw new IOException("Invalid super shotgun resource.");
                f.Position=pos;resources[name]=r.ReadBytes(size);
            }
        }
        if(resources.Count!=wanted.Count)throw new IOException("The Doom II super shotgun resources are incomplete.");
        byte[] bytes;
        using(var memory=new MemoryStream())using(var w=new BinaryWriter(memory)){
            var names=new[]{"TSSG_BEG"}.Concat(sprites).Concat(new[]{"TSSG_END"}).Concat(sounds).ToArray();
            w.Write(Encoding.ASCII.GetBytes("PWAD"));w.Write(names.Length);w.Write(0);
            var positions=new List<int>();var sizes=new List<int>();
            foreach(var name in names){positions.Add((int)memory.Position);byte[] data;resources.TryGetValue(name,out data);sizes.Add(data==null?0:data.Length);if(data!=null)w.Write(data);}
            int directory=(int)memory.Position;
            for(int n=0;n<names.Length;++n){w.Write(positions[n]);w.Write(sizes[n]);w.Write(Encoding.ASCII.GetBytes(names[n].PadRight(8,'\0')));}
            memory.Position=8;w.Write(directory);w.Flush();bytes=memory.ToArray();
        }
        string hash;using(var sha=SHA256.Create())hash=BitConverter.ToString(sha.ComputeHash(bytes)).Replace("-","");
        string folder=Path.Combine(Home,"super-shotgun");Directory.CreateDirectory(folder);
        string path=Path.Combine(folder,hash+".wad");
        bool valid=false;if(File.Exists(path))using(var sha=SHA256.Create())using(var f=File.OpenRead(path))valid=BitConverter.ToString(sha.ComputeHash(f)).Replace("-","")==hash;
        if(!valid)File.WriteAllBytes(path,bytes);
        return path;
    }
    internal static string Engine() {
        string hash;
        using(var stamp=Assembly.GetExecutingAssembly().GetManifestResourceStream("doom-engine.sha256")) {
            if(stamp==null)throw new IOException("The bundled engine version stamp is missing.");
            using(var reader=new StreamReader(stamp))hash=reader.ReadToEnd().Trim();
        }
        Stream engine=Assembly.GetExecutingAssembly().GetManifestResourceStream("doom.exe");
        if(engine==null)throw new IOException("The bundled game engine is missing.");
        string dir=Path.Combine(Home,"engine",hash); Directory.CreateDirectory(dir);
        string path=Path.Combine(dir,"doom.exe");
        bool valid=File.Exists(path)&&new FileInfo(path).Length==engine.Length;
        if(!valid)using(var output=File.Create(path))engine.CopyTo(output);
        engine.Dispose();
        string materials=Path.Combine(dir,"DiggingMaterials.wad");
        if(!File.Exists(materials))File.Copy(BundledResource("DiggingMaterials.wad"),materials);
        return path;
    }
    // One path per campaign, with the explicitly selected edition taking priority.
    internal static string[] Campaigns(string selected,string[] library) {
        string[] names={"doom","doom2","tnt","plutonia"};
        var paths=new string[4];
        foreach(var path in new[]{selected}.Concat(library)) {
            string stem=Path.GetFileNameWithoutExtension(path).ToLowerInvariant();
            int slot=Array.IndexOf(names,stem=="doomu"?"doom":stem);
            if(slot<0||paths[slot]!=null)continue;
            try {
                if(Iwad(path)&&WadHas(path,slot==0?"E1M1":"MAP01")&&WadHas(path,"TITLEPIC"))paths[slot]=path;
            } catch(IOException) {} catch(UnauthorizedAccessException) {}
        }
        return paths.Contains(selected)&&paths.Count(p=>p!=null)>1?paths:null;
    }
    internal static List<string> Scan(IEnumerable<string> roots, bool duplicates=false, string[] known=null) {
        var names=new HashSet<string>((known??new string[0]).Select(Path.GetFileName),StringComparer.OrdinalIgnoreCase);
        var found=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        var visited=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        var queue=new Queue<Tuple<string,int>>();
        foreach(var r in roots) if(!String.IsNullOrWhiteSpace(r) && Directory.Exists(r)) queue.Enqueue(Tuple.Create(r,0));
        while(queue.Count>0 && visited.Count<15000) {
            var d=queue.Dequeue();
            if(!visited.Add(d.Item1)) continue;
            try {
                if((File.GetAttributes(d.Item1)&FileAttributes.ReparsePoint)!=0) continue;
                foreach(var file in Directory.EnumerateFiles(d.Item1,"*.wad")) {
                    string name=Path.GetFileName(file);
                    if(!duplicates && names.Contains(name))continue;
                    if(!Iwad(file))continue;
                    names.Add(name);
                    found.Add(Path.GetFullPath(file));
                }
                if(d.Item2<8) foreach(var child in Directory.EnumerateDirectories(d.Item1)) queue.Enqueue(Tuple.Create(child,d.Item2+1));
            } catch(UnauthorizedAccessException) {} catch(IOException) {}
        }
        return found.OrderBy(s=>s,StringComparer.OrdinalIgnoreCase).ToList();
    }
}

internal sealed class Hero : Panel {
    Image art,logo;
    internal Hero() {
        DoubleBuffered=true;
        using(var stream=Assembly.GetExecutingAssembly().GetManifestResourceStream("hero.png"))
            if(stream!=null)using(var image=Image.FromStream(stream))art=new Bitmap(image);
        using(var stream=Assembly.GetExecutingAssembly().GetManifestResourceStream("tuin-engine-logo.png"))
            if(stream!=null)using(var image=Image.FromStream(stream))logo=new Bitmap(image);
    }
    protected override void OnPaint(PaintEventArgs e) {
        base.OnPaint(e); var g=e.Graphics;
        if(art!=null)g.DrawImage(art,new Rectangle(320,0,420,274));
        using(var fade=new System.Drawing.Drawing2D.LinearGradientBrush(ClientRectangle,Color.FromArgb(255,13,19,17),Color.FromArgb(25,13,19,17),0f))g.FillRectangle(fade,ClientRectangle);
        if(logo!=null){
            float scale=Math.Min(520f/logo.Width,140f/logo.Height);
            var oldInterpolation=g.InterpolationMode;var oldOffset=g.PixelOffsetMode;
            g.InterpolationMode=System.Drawing.Drawing2D.InterpolationMode.NearestNeighbor;
            g.PixelOffsetMode=System.Drawing.Drawing2D.PixelOffsetMode.Half;
            g.DrawImage(logo,new Rectangle(20,8,(int)(logo.Width*scale),(int)(logo.Height*scale)));
            g.InterpolationMode=oldInterpolation;g.PixelOffsetMode=oldOffset;
        }else using(var title=new Font("Segoe UI",23,FontStyle.Bold))g.DrawString("TUIN ENGINE",title,Brushes.White,20,38);
        using(var small=new Font("Segoe UI",10,FontStyle.Bold))
        using(var accent=new SolidBrush(Color.FromArgb(153,219,109)))g.DrawString("CLASSIC WORLDS. NEW POSSIBILITIES.",small,accent,23,153);
        using(var pen=new Pen(Color.FromArgb(106,157,75),2))g.DrawLine(pen,20,Height-2,Width-20,Height-2);
    }
    protected override void Dispose(bool disposing) {if(disposing){if(art!=null){art.Dispose();art=null;}if(logo!=null){logo.Dispose();logo=null;}}base.Dispose(disposing);}
}
internal sealed class Launcher : Form {
    ComboBox games=new ComboBox(); ListBox mods=new ListBox(); Label status=new Label(); Button scan,folder,play;
    readonly List<string> library=new List<string>();
    readonly CheckBox pickGame=new CheckBox { Text="Choose game at startup",Checked=true,Left=258,Top=51,Width=245,Height=27 };
    readonly CheckBox duplicates=new CheckBox { Text="Include duplicates",Left=533,Top=51,Width=185,Height=27,CheckAlign=ContentAlignment.MiddleLeft };
    string settings=Path.Combine(Data.Home,"launcher.xml"); bool scanning;
    [STAThread] static void Main() {
        Application.EnableVisualStyles(); Application.SetCompatibleTextRenderingDefault(false);
        Application.ThreadException+=(s,e)=>MessageBox.Show(e.Exception.Message,"Tuin Engine");
        Application.Run(new Launcher());
    }
    Button Button(string text, int x, int y, int width, Action action) {
        var b=new Button { Text=text,Left=x,Top=y,Width=width,Height=32,FlatStyle=FlatStyle.Flat,BackColor=Color.FromArgb(35,45,40),ForeColor=Color.FromArgb(224,234,226),Cursor=Cursors.Hand }; b.FlatAppearance.BorderColor=Color.FromArgb(68,85,72); b.FlatAppearance.MouseOverBackColor=Color.FromArgb(55,75,56); b.Click+=(s,e)=>action(); Controls.Add(b); return b;
    }
    void Label(string text,int x,int y,int width,int height) { Controls.Add(new Label { Text=text,Left=x,Top=y,Width=width,Height=height }); }
    public Launcher() {
        Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
        Text="Tuin Engine"; ClientSize=new Size(740,610); FormBorderStyle=FormBorderStyle.FixedSingle; MaximizeBox=false;
        StartPosition=FormStartPosition.CenterScreen; Font=new Font("Segoe UI",10); BackColor=Color.FromArgb(19,25,23); ForeColor=Color.FromArgb(219,228,220);

        Label("Base game (IWAD)",20,55,500,25);
        games.SetBounds(20,83,580,30); games.DropDownStyle=ComboBoxStyle.DropDownList; games.DropDownWidth=1000; Controls.Add(games);
        Button("Browse...",610,81,108,BrowseGame);
        scan=Button("Scan for IWADs",20,123,155,()=>Scan(null));
        Controls.Add(pickGame);Controls.Add(duplicates);
        duplicates.CheckedChanged+=(s,e)=>RefreshGames(games.SelectedItem as string);
        folder=Button("Scan folder...",185,123,140,()=>{using(var d=new FolderBrowserDialog()) { d.Description="Scan this folder and its subfolders for Doom IWADs"; if(d.ShowDialog()==DialogResult.OK) Scan(new[]{d.SelectedPath}); }});
        Button("Multiplayer",490,123,228,()=>PlayLan());
        Button("Screenshots",340,123,140,()=>{
            try { Directory.CreateDirectory(Data.Screenshots);Process.Start(new ProcessStartInfo(Data.Screenshots){UseShellExecute=true}); }
            catch(Exception e){MessageBox.Show(this,e.Message,"Cannot open screenshots");}
        });
        Label("Add-ons - loaded from top to bottom (later files override earlier files)",20,173,700,25);
        mods.SetBounds(20,204,580,149); mods.HorizontalScrollbar=true; mods.AllowDrop=true; Controls.Add(mods);
        mods.DragEnter+=(s,e)=>{ if(e.Data.GetDataPresent(DataFormats.FileDrop)) e.Effect=DragDropEffects.Copy; };
        mods.DragDrop+=(s,e)=>Add((string[])e.Data.GetData(DataFormats.FileDrop));
        Button("Add files...",610,204,108,()=>{using(var d=new OpenFileDialog { Filter="Doom add-ons (*.wad;*.pk3)|*.wad;*.pk3",Multiselect=true }) if(d.ShowDialog()==DialogResult.OK) Add(d.FileNames);});
        Button("Remove",610,243,108,()=>{int i=mods.SelectedIndex;if(i>=0)mods.Items.RemoveAt(i);});
        Button("Move up",610,282,108,()=>MoveMod(-1)); Button("Move down",610,321,108,()=>MoveMod(1));
        Label("VoxelDoom and NashGore official voxels work together. Use TuinBlood for gibs. PK3 scripts do not run.",20,363,700,45);
        status.SetBounds(20,421,520,35); status.Text="Ready"; Controls.Add(status);
        play=Button("Play",610,417,108,Play);
        foreach(Control control in Controls)control.Top+=140;
        games.BackColor=mods.BackColor=Color.FromArgb(28,36,31);
        games.ForeColor=mods.ForeColor=Color.FromArgb(224,234,226);
        mods.BorderStyle=BorderStyle.FixedSingle;
        status.ForeColor=Color.FromArgb(161,183,164);
        play.Text="PLAY DOOM"; play.Font=new Font(Font,FontStyle.Bold);
        play.BackColor=Color.FromArgb(116,173,77);play.ForeColor=Color.FromArgb(13,25,14);
        play.FlatAppearance.MouseOverBackColor=Color.FromArgb(149,202,108);
        Controls.Add(new Hero {Left=0,Top=0,Width=740,Height=180});
        LoadSettings(); FormClosing+=(s,e)=>Save(); if(games.Items.Count==0)status.Text="Choose Browse or Scan for IWADs to get started.";
    }
    void BrowseGame() { using(var d=new OpenFileDialog { Filter="Doom IWAD (*.wad)|*.wad" }) if(d.ShowDialog()==DialogResult.OK) { if(!Data.Iwad(d.FileName)) { MessageBox.Show("Choose a valid Doom / Doom II / Final Doom / Freedoom IWAD."); return; } SelectGame(d.FileName); } }
    void SelectGame(string path) {
        if(!library.Contains(path,StringComparer.OrdinalIgnoreCase))library.Add(path);
        RefreshGames(path);
    }
    void RefreshGames(string selected) {
        // Keep alternate paths in the saved library, even when the list is collapsed.
        var comparer=StringComparer.OrdinalIgnoreCase;
        string preferred=library.FirstOrDefault(p=>comparer.Equals(p,selected));
        if(!File.Exists(preferred))preferred=null;
        games.BeginUpdate();
        try {
            games.Items.Clear();
            if(duplicates.Checked)games.Items.AddRange(library.Where(File.Exists).ToArray());
            else foreach(var group in library.GroupBy(Path.GetFileName,comparer)) {
                string path=group.Contains(preferred)?preferred:group.FirstOrDefault(File.Exists);
                if(path!=null)games.Items.Add(path);
            }
            if(preferred!=null)games.SelectedItem=preferred;
            else if(games.Items.Count>0)games.SelectedIndex=0;
        } finally {games.EndUpdate();}
        status.Text=games.Items.Count==0?"No IWAD found. Use Browse or Scan folder.":games.Items.Count+" IWAD(s) available.";
    }
    async void Scan(string[] roots) {
        if(scanning)return;
        scanning=true;scan.Enabled=folder.Enabled=duplicates.Enabled=false;status.Text="Scanning for IWADs...";
        try {
            if(roots==null) {
                var list=new List<string> { AppDomain.CurrentDomain.BaseDirectory,Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments),Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory),Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile),"Downloads"),@"C:\GZDoom",@"C:\Games",@"C:\GOG Games" };
                string env=Environment.GetEnvironmentVariable("DOOMWADDIR"); if(env!=null)list.Add(env);
                env=Environment.GetEnvironmentVariable("DOOMWADPATH"); if(env!=null)list.AddRange(env.Split(';'));
                string steam=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86),@"Steam\steamapps\common");list.Add(steam);
                roots=list.ToArray();
            }
            bool includeCopies=duplicates.Checked;
            var known=games.Items.Cast<string>().Where(File.Exists).ToArray();
            var found=await Task.Run(()=>Data.Scan(roots,includeCopies,known)); if(IsDisposed)return;
            library.AddRange(found.Except(library,StringComparer.OrdinalIgnoreCase).ToArray());
            RefreshGames(games.SelectedItem as string);
        } catch(Exception e) { if(!IsDisposed)status.Text="Scan failed: "+e.Message; }
        finally { scanning=false;if(!IsDisposed&&play.Enabled)scan.Enabled=folder.Enabled=duplicates.Enabled=true; }
    }
    void Add(IEnumerable<string> files) {
        foreach(var p in files) {
            string ext=Path.GetExtension(p).ToLowerInvariant();
            if((ext!=".wad" && ext!=".pk3") || !File.Exists(p))continue;
            if(Data.Iwad(p)) { SelectGame(p);continue; }
            if(Data.FluidPack(p)!=0)continue; // Built in; configured in the in-game menu.
            if(!mods.Items.Cast<string>().Contains(p,StringComparer.OrdinalIgnoreCase))mods.Items.Add(Path.GetFullPath(p));
        }
    }
    void MoveMod(int delta) { int i=mods.SelectedIndex,j=i+delta; if(i<0 || j<0 || j>=mods.Items.Count)return;object o=mods.Items[i];mods.Items.RemoveAt(i);mods.Items.Insert(j,o);mods.SelectedIndex=j; }
    void LoadSettings() {
        try { if(!File.Exists(settings))return;var x=XDocument.Load(settings).Root;
            pickGame.Checked=(string)x.Element("pickGame")!="0";
            library.AddRange(x.Elements("iwad").Select(e=>e.Value).Where(p=>!String.IsNullOrWhiteSpace(p)).Distinct(StringComparer.OrdinalIgnoreCase));
            RefreshGames((string)x.Element("selected"));
            Add(x.Elements("mod").Select(e=>e.Value));
        } catch {status.Text="Could not restore saved choices.";}
    }
    void Save() { try { Directory.CreateDirectory(Data.Home);new XDocument(new XElement("launcher",new XElement("pickGame",pickGame.Checked?"1":"0"),library.Select(p=>new XElement("iwad",p)),new XElement("selected",games.SelectedItem??""),mods.Items.Cast<string>().Select(p=>new XElement("mod",p)))).Save(settings); } catch(Exception e) { status.Text="Settings not saved: "+e.Message; } }
    void Play(){PlaySession(false);}
    void PlayLan(){PlaySession(true);}
    async void PlaySession(bool multiplayer) {
        var launchClock=Stopwatch.StartNew();
        if(games.SelectedItem==null) { BrowseGame();return; }
        play.Enabled=false;
        foreach(Control control in Controls)control.Enabled=false;
        try {
            string game=(string)games.SelectedItem;
            if(!Data.Iwad(game))throw new IOException("The selected IWAD is missing or invalid.");
            if(mods.Items.Count>18)throw new IOException("Choose at most 18 add-ons.");
            var files=mods.Items.Cast<string>().ToArray();
            var knownIwads=library.ToArray();
            // SIGIL uses Doom episodes five and six and cannot be switched to a commercial IWAD.
            var campaigns=multiplayer||!pickGame.Checked?null:await Task.Run(()=>
                files.Any(Data.IsSigilEpisode)?null:Data.Campaigns(game,knownIwads));
            string shotgun=null;
            if(campaigns==null)files=await Task.Run(()=>Data.WithDoom1SuperShotgun(game,files,knownIwads));
            else if(campaigns[0]!=null) {
                var support=await Task.Run(()=>Data.WithDoom1SuperShotgun(campaigns[0],new string[0],knownIwads));
                shotgun=support.FirstOrDefault();
            }
            string args=await Task.Run(()=>Data.BundledArguments(game,files));
            string engine=await Task.Run(()=>Data.Engine());
            string signature="";
            if(multiplayer) {
                status.Text="Checking game files for LAN...";
                var packs=new[]{Data.BundledResource("FluidWeapons.pk3"),Data.BundledResource("FluidWeapons-SFX.pk3"),Data.BundledResource("FluidMonsters.pk3")};
                signature=await Task.Run(()=>LanMenu.Fingerprint(engine,game,packs.Concat(files.Where(f=>Data.FluidPack(f)==0)).ToArray()));
                args+=" -lanmenu";
            }
            string profile=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData),"Local Games","DERP Solid Maps");
            Directory.CreateDirectory(profile);
            string graphics=Path.Combine(profile,"graphics.cfg");
            if(!File.Exists(graphics))File.Copy(Data.BundledResource("graphics.cfg"),graphics);
            if(!multiplayer)args+=" -campaignsaves -startupdisk";
            args+=" -graphics "+Data.Quote(graphics)+" -fullscreen";
            Save();status.Text="Starting Tuin Engine...";
            var start=new ProcessStartInfo(engine,args) { WorkingDirectory=Data.Home,UseShellExecute=false,CreateNoWindow=true,RedirectStandardOutput=true,RedirectStandardError=true };
            if(campaigns!=null){
                args+=" -pickgame";
                start.Arguments=args;
                for(int i=0;i<4;i++)start.EnvironmentVariables["TUIN_GAME_"+i]=campaigns[i]??"";
                start.EnvironmentVariables["TUIN_GAME_SSG"]=shotgun??"";
            }
            start.EnvironmentVariables["TUIN_SCREENSHOTS"]=Data.Screenshots;
            start.EnvironmentVariables["TUIN_LAN_SIGNATURE"]=signature;
            if(multiplayer)try { start.EnvironmentVariables["TUIN_LAN_ADDRESSES"]=String.Join(" / ",System.Net.Dns.GetHostAddresses(System.Net.Dns.GetHostName()).Where(a=>a.AddressFamily==System.Net.Sockets.AddressFamily.InterNetwork).Select(a=>a.ToString())); } catch(System.Net.Sockets.SocketException) { }
            string logPath=Path.Combine(Data.Home,"last-game.log");
            if(File.Exists(logPath))File.Copy(logPath,Path.Combine(Data.Home,"previous-game.log"),true);
            using(var log=new StreamWriter(logPath,false))
            using(var p=new Process {StartInfo=start}) {
                log.AutoFlush=true;
                object logLock=new object();
                Action<string,string> record=(source,line)=>{if(line!=null)lock(logLock)log.WriteLine(DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss.fff")+" ["+source+"] "+line);};
                p.OutputDataReceived+=(s,e)=>record("out",e.Data);
                p.ErrorDataReceived+=(s,e)=>record("err",e.Data);
                record("launcher","Preparation took "+launchClock.ElapsedMilliseconds+" ms. Starting engine: "+engine);
                p.Start();p.BeginOutputReadLine();p.BeginErrorReadLine();
                status.Text="Game running. Close the game to return here.";
                await Task.Run(()=>p.WaitForExit());
                record("launcher","Engine exit code: "+p.ExitCode);
                status.Text=p.ExitCode==0?"Ready":"Game exited with an error. See last-game.log in launcher data.";
            }
        } catch(Exception e) { MessageBox.Show(this,e.Message,"Cannot start game",MessageBoxButtons.OK,MessageBoxIcon.Information);status.Text="Ready"; }
        finally {if(!IsDisposed){foreach(Control control in Controls)control.Enabled=true;play.Enabled=true;}}
    }
}


