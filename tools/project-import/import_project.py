"""Read-only FLP / ALS migration into editable VampDAW projects. GPL-3.0.

FLP event layout interoperability references: demberto/PyFLP (GPL-3.0-or-later),
pyflp/{pattern,arrangement,channel,project}.py, https://github.com/demberto/PyFLP.
FL25 event-size exception and 80-byte playlist: dawhubapp/flpdiff,
docs/fl-format/{fl25-event-format,flp-format-spec}.md on github.com/dawhubapp/flpdiff.
No vendor application, device code, or plugin preset is executed by this reader.
"""
from pathlib import Path
import argparse, gzip, hashlib, json, math, os, struct, subprocess, time, xml.etree.ElementTree as ET

MAX_BYTES=512*1024*1024
MIN_TEMPO=10.
MAX_TEMPO=999.
def number(value, default=0.):
    try:
        n=float(value)
        return n if math.isfinite(n) else default
    except (TypeError,ValueError): return default
def value(node, path, default=''):
    e=node.find(path) if node is not None else None
    return e.get('Value',default) if e is not None else default
def boolean(node,path,default=False): return value(node,path,str(default)).lower()=='true'
def track(name): return dict(name=name,volume=1.,pan=0.,notes=[],patterns=[],clips=[],patternLength=4.,patternName='Pattern 1')
def clip(at,length,pattern=0,offset=0.,name='',audio='',muted=False): return [at,length,pattern,offset,1.,0.,0.,0.,name,-1,muted,audio]

class Importer:
    def __init__(self,source,output,encoder):
        self.source=Path(source).resolve();self.output=Path(output).resolve();self.encoder=Path(encoder)
        self.warnings=[];self.assets={};self.devices=[];self.missing=[];self.initialized_patterns=set()
        self.project=dict(format='VampDAW',version=7,name=self.source.stem+' / Imported',bpm=120.,bars=8,loop=False,tracks=[],master={'name':'Master','volume':.8},folders=[],markers=[])
    def warn(self,text):
        if text not in self.warnings and len(self.warnings)<2000:self.warnings.append(text)
    def set_tempo(self,bpm):
        if not math.isfinite(bpm) or not MIN_TEMPO<=bpm<=MAX_TEMPO:
            raise ValueError(f'Project tempo {bpm:g} BPM is outside the supported range (10–999 BPM). The source project has not been changed.')
        self.project['bpm']=bpm
    def status(self,text,progress):
        path=self.output/'status.json';tmp=path.with_suffix('.tmp');tmp.write_text(json.dumps(dict(stage=text,progress=progress)),encoding='utf-8')
        # Windows readers/antivirus can briefly deny deletion of the old snapshot.
        # Progress is advisory: a locked indicator must not abort a valid import.
        for attempt in range(8):
            try:
                os.replace(tmp,path)
                return True
            except PermissionError:
                time.sleep(.02*(attempt+1))
        return False
    def resolve(self,*names):
        for name in names:
            if not name:continue
            text=os.path.expandvars(str(name)).replace('\\',os.sep).replace('/',os.sep)
            p=Path(text)
            for candidate in [p,self.source.parent/p,self.source.parent/p.name,self.source.parent/'Samples'/'Imported'/p.name,self.source.parent/'Samples'/'Recorded'/p.name]:
                if candidate.is_file():return candidate.resolve()
        missing=next((str(n) for n in names if n),'Unknown sample')
        if missing not in self.missing:self.missing.append(missing)
        self.warn('Missing audio: '+missing)
        return None
    def audio(self,path):
        if not path:return ''
        key=str(path).casefold()
        if key in self.assets:return self.assets[key]
        self.status('Preparing audio: '+path.name,.45)
        target=self.output/'assets'/(hashlib.sha256(str(path).encode()).hexdigest()[:16]+'.wav');target.parent.mkdir(exist_ok=True)
        try:
            result=subprocess.run([str(self.encoder),'-nostdin','-v','error','-i',str(path),'-map','0:a:0','-ac','2','-c:a','pcm_f32le','-y',str(target)],stdin=subprocess.DEVNULL,stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0),timeout=300)
            if result.returncode:raise ValueError(result.stderr.decode('utf-8','replace')[-500:])
        except (OSError,ValueError,subprocess.TimeoutExpired) as e:
            self.warn('Audio could not be decoded; kept muted: '+str(path)+' / '+str(e))
            self.assets[key]=''
            target.unlink(missing_ok=True)
            return ''
        self.assets[key]=str(target);return str(target)
    def add_track(self,t):
        if len(self.project['tracks'])>=512:raise ValueError('Import exceeds 512 tracks; split the source project first.')
        self.project['tracks'].append(t);return t
    def add_pattern(self,t,name,length,notes):
        if not .25<=length<=256:raise ValueError('Pattern length exceeds 256 beats; split long clips before importing.')
        if len(notes)>100000:raise ValueError('Imported pattern exceeds 100,000 notes.')
        if id(t) in self.initialized_patterns and t['patternName']==name and t['patternLength']==length and t['notes']==notes:return 0
        for i,p in enumerate(t['patterns'],1):
            if p['name']==name and p['length']==length and p['notes']==notes:return i
        if id(t) not in self.initialized_patterns:
            self.initialized_patterns.add(id(t));t.update(notes=notes,patternLength=length,patternName=name);return 0
        if len(t['patterns'])>=255:raise ValueError('Import exceeds 256 patterns on one track; split the source track first.')
        t['patterns'].append(dict(name=name,length=length,notes=notes));return len(t['patterns'])
    def instrument_warning(self,t,names):
        if names:
            self.devices.append(dict(track=t['name'],devices=names))
            self.warn('Assign instruments/effects on '+t['name']+': '+', '.join(names))
    def als(self):
        self.status('Reading ALS arrangement',.05)
        with self.source.open('rb') as f:magic=f.read(2)
        opener=gzip.open if magic==b'\x1f\x8b' else open
        with opener(self.source,'rb') as f:data=f.read(MAX_BYTES+1)
        if len(data)>MAX_BYTES:raise ValueError('Expanded ALS exceeds 512 MB.')
        if b'<!DOCTYPE' in data.upper() or b'<!ENTITY' in data.upper():raise ValueError('XML entity declarations are not accepted.')
        root=ET.fromstring(data);live=root.find('LiveSet')
        if root.tag!='Ableton' or live is None:raise ValueError('This is not an Ableton Live Set.')
        master=live.find('MainTrack')
        if master is None:master=live.find('MasterTrack')
        bpm=number(value(master,'DeviceChain/Mixer/Tempo/Manual',120),120)
        self.set_tempo(bpm)
        if master is not None:self.project['master']['volume']=number(value(master,'DeviceChain/Mixer/Volume/Manual',.8),.8)
        folders={};pending_groups=[];all_tracks=live.find('Tracks')
        if all_tracks is None:raise ValueError('ALS has no track list.')
        for node in all_tracks:
            if node.tag not in ('MidiTrack','AudioTrack','GroupTrack','ReturnTrack'):continue
            name=value(node,'Name/UserName') or value(node,'Name/EffectiveName') or node.tag
            if node.tag=='GroupTrack':
                fid=len(folders);folders[node.get('Id')]=fid;self.project['folders'].append(dict(id=fid,parent=-1,name=name,collapsed=False));pending_groups.append((fid,value(node,'TrackGroupId','-1')));self.warn('Group bus processing is not transferred: '+name);continue
            t=self.add_track(track(name));group=value(node,'TrackGroupId','-1')
            if group in folders:t['folder']=folders[group]
            t['volume']=number(value(node,'DeviceChain/Mixer/Volume/Manual',1),1)
            t['pan']=number(value(node,'DeviceChain/Mixer/Pan/Manual',0))
            t['mute']=not boolean(node,'DeviceChain/Mixer/Speaker/Manual',True)
            t['solo']=boolean(node,'DeviceChain/Mixer/SoloSink',False)
            devices=node.find('DeviceChain/DeviceChain/Devices')
            self.instrument_warning(t,[d.tag for d in devices] if devices is not None else [])
            sequencer=node.find('DeviceChain/MainSequencer')
            events=[]
            if sequencer is not None:
                for automation in sequencer.findall('./ClipTimeable/ArrangerAutomation/Events')+sequencer.findall('./Sample/ArrangerAutomation/Events')+sequencer.findall('./Midi/ArrangerAutomation/Events'):
                    events.extend(list(automation))
                slots=sequencer.findall('.//ClipSlotList//MidiClip')+sequencer.findall('.//ClipSlotList//AudioClip')
                if slots:self.warn('Session clips are not placed on the timeline: '+name+' ('+str(len(slots))+').')
            for c in events:
                if c.tag not in ('MidiClip','AudioClip'):continue
                start=number(value(c,'CurrentStart',c.get('Time',0)));end=number(value(c,'CurrentEnd',start+4));length=end-start
                if start<0 or end>16384 or length<=0:raise ValueError('Invalid or out-of-range ALS clip position.')
                cname=value(c,'Name',name);muted=boolean(c,'Disabled',False)
                if c.tag=='MidiClip':
                    loop_start=number(value(c,'Loop/LoopStart',0));loop_end=number(value(c,'Loop/LoopEnd',4));relative=number(value(c,'Loop/StartRelative',0));looped=boolean(c,'Loop/LoopOn',True)
                    if looped and loop_end<=loop_start:raise ValueError("Invalid ALS loop boundaries.")
                    period=max(.25,loop_end-loop_start) if looped else length
                    if period>256:raise ValueError('ALS MIDI clip exceeds 256 beats; split it before importing.')
                    source_notes=[]
                    for kt in c.findall('./Notes/KeyTracks/KeyTrack'):
                        key=int(number(value(kt,'MidiKey',60),60))
                        for n in kt.findall('./Notes/MidiNoteEvent'):
                            pos=number(n.get('Time'));duration=number(n.get('Duration'),.25);vel=number(n.get('Velocity'),100)/127
                            source_notes.append((pos,duration,key,vel,n.get('IsEnabled','true')!='false'))
                    # Trim the first partial loop, then retain editable repeated patterns.
                    elapsed=0.;origin=loop_start+(relative%(loop_end-loop_start) if looped else relative);iterations=0
                    while elapsed<length-1e-8:
                        span=min(length-elapsed,(loop_end-origin) if looped else length)
                        if span<=1e-8:origin=loop_start;continue
                        notes=[]
                        for pos,duration,key,vel,enabled in source_notes:
                            a=max(pos,origin);b=min(pos+duration,origin+span)
                            if b>a:notes.append([a-origin,b-a,key,vel,0.,0.,0,not enabled])
                        plen=max(.25,span);pid=self.add_pattern(t,cname,plen,notes)
                        t['clips'].append(clip(start+elapsed,span,pid,name=cname,muted=muted));elapsed+=span;origin=loop_start;iterations+=1
                        if iterations>10000:raise ValueError('Too many loop repetitions in an ALS clip.')
                else:
                    file_ref=c.find('SampleRef/FileRef');path=self.resolve(value(file_ref,'Path'),value(file_ref,'RelativePath'));audio=self.audio(path)
                    warped=boolean(c,'IsWarped',False);offset=number(value(c,'Loop/LoopStart',0))+number(value(c,'Loop/StartRelative',0))
                    if warped:
                        markers=[(number(n.get('BeatTime')),number(n.get('SecTime'))) for n in c.findall('./WarpMarkers/WarpMarker')];markers.sort()
                        if len(markers)>=2:
                            a,b=markers[0],markers[1];offset=a[1]+(offset-a[0])*(b[1]-a[1])/max(1e-9,b[0]-a[0])
                        else:offset=offset*60/bpm
                        self.warn('Warp/time-stretch must be checked or rendered in the source host: '+cname)
                    if boolean(c,'Loop/LoopOn',False):self.warn('Audio looping must be checked: '+cname)
                    t['clips'].append(clip(start,length,offset=max(0,offset),name=cname,audio=audio,muted=muted or not audio))
                    if not audio:t['clips'][-1][8]='[Missing audio] '+cname
                    if number(value(c,'PitchCoarse',0)) or number(value(c,'PitchFine',0)):self.warn('Audio transposition must be checked: '+cname)
            if node.find('.//AutomationEnvelopes') is not None:self.warn('Automation envelopes require manual migration: '+name)
        for fid,parent in pending_groups:
            if parent in folders:self.project['folders'][fid]['parent']=folders[parent]
        self.warn('Import is a migration of arrangement/MIDI/audio. Devices, plugin states, returns, modulation, warping and tempo automation are not recreated. Choose instruments for imported MIDI tracks.')
    def flp(self):
        self.status('Reading FLP patterns and playlist',.05)
        if self.source.stat().st_size>MAX_BYTES:raise ValueError('FLP exceeds 512 MB.')
        data=self.source.read_bytes()
        if len(data)<22:raise ValueError('Truncated FLP header.')
        magic,size,fmt,channels,ppq=struct.unpack_from('<4sIhHH',data)
        if magic!=b'FLhd' or size!=6 or fmt!=0 or not 1<=ppq<=9600 or data[14:18]!=b'FLdt':raise ValueError('Unsupported or corrupt FLP header.')
        if struct.unpack_from('<I',data,18)[0]!=len(data)-22:raise ValueError('FLP data length is invalid.')
        patterns={};rack={};playlists=[];current_channel=None;current_pattern=None;version=(20,0);arrangement=0;at=22;track_names={};track_id=None
        modern_tempo=None;coarse_tempo=None;fine_tempo=None
        while at<len(data):
            eid=data[at];at+=1
            # FL 25's 0xAC has THREE payload bytes, despite its DWORD opcode.
            # Four-byte parsing consumes the next event ID and corrupts tempo,
            # channel names and notes. See flpdiff's FL25 format findings.
            if eid==172 and version>=(25,0):n=3
            elif eid<192:n=1 if eid<64 else 2 if eid<128 else 4
            else:
                n=0;shift=0
                while True:
                    if at>=len(data) or shift>28:raise ValueError('Invalid FLP event length.')
                    byte=data[at];at+=1;n|=(byte&127)<<shift;shift+=7
                    if not byte&128:break
            if n>len(data)-at:raise ValueError('Truncated FLP event.')
            raw=data[at:at+n];at+=n;integer=int.from_bytes(raw,'little') if eid<192 else 0
            def text():return raw.decode('utf-16-le' if version>=(11,5) else 'cp1252','replace').rstrip('\0')
            if eid==199:
                try:version=tuple(map(int,raw.decode('ascii').strip('\0').split('.')[:2]))
                except ValueError:raise ValueError('Invalid FLP version.')
            elif eid==156 and modern_tempo is None:modern_tempo=integer/1000
            elif eid==66 and coarse_tempo is None:coarse_tempo=integer
            elif eid==93 and fine_tempo is None:fine_tempo=integer
            elif eid==194:self.project['name']=text() or self.project['name']
            elif eid==64:current_channel=integer;rack.setdefault(integer,dict(name='Channel '+str(integer+1),type=0,root=60))
            elif eid==65:current_pattern=integer;patterns.setdefault(integer,dict(name='Pattern '+str(integer),notes={},length=0))
            elif eid==192 and current_channel is not None:rack[current_channel]['name']=text()
            elif eid==203 and current_channel is not None:rack[current_channel]['name']=text() or rack[current_channel]['name']
            elif eid==21 and current_channel is not None:rack[current_channel]['type']=integer
            elif eid==196 and current_channel is not None:rack[current_channel]['sample']=text()
            elif eid==135 and current_channel is not None:rack[current_channel]['root']=integer
            elif eid==98:current_channel=None
            elif eid==193 and current_pattern is not None:patterns[current_pattern]['name']=text()
            elif eid==164 and current_pattern is not None:patterns[current_pattern]['length']=integer/ppq
            elif eid==224 and current_pattern is not None:
                if len(raw)%24:raise ValueError('Unsupported FLP note record size.')
                p=patterns[current_pattern]
                for offset in range(0,len(raw),24):
                    pos,flags,channel,duration,key,group,fine,unknown,release,midi,pan,velocity,x,y=struct.unpack_from('<IHHIHH8B',raw,offset)
                    if key>127:self.warn('Notes above MIDI key 127 were omitted.');continue
                    note=[pos/ppq,max(duration/ppq,.25 if duration==0 else .00001),key,min(1,velocity/128),(pan-64)/64,(fine-120)*10,midi&15,False]
                    p['notes'].setdefault(channel,[]).append(note)
                    if flags&8:self.warn('Slide-note articulation must be recreated manually.')
            elif eid==99:arrangement+=1
            elif eid==233:
                if not raw:continue
                # Late FL24 and FL25 use 80 bytes. Several FL20.99 saves already
                # use 60. Validate EVERY core signature; divisibility alone is
                # ambiguous for 240-byte blobs (32/60/80).
                preferred=80 if version>=(24,2) else 60 if version>=(21,0) else 32
                candidates=[preferred]+[k for k in (32,60,80,88) if k!=preferred]
                record=next((k for k in candidates if len(raw)%k==0 and all(struct.unpack_from('<H',raw,o+4)[0]==20480 for o in range(0,len(raw),k))),None)
                if record is None:raise ValueError(f'Unrecognized FLP playlist layout ({len(raw)} bytes; file version {version[0]}.{version[1]}). No project was replaced.')
                items=[]
                for offset in range(0,len(raw),record):
                    pos,base,index,duration,row,group,unknown,flags,unused,start,end=struct.unpack_from('<IHHIHHHHIff',raw,offset)
                    items.append((pos/ppq,base,index,duration/ppq,row,start,end))
                playlists.append(items)
            elif eid==238 and len(raw)>=4:track_id=struct.unpack_from('<I',raw)[0]
            elif eid==239 and track_id is not None:track_names[track_id]=text()
        # Modern BPM * 1000 takes precedence regardless of event order. Older files
        # use separate whole-BPM and fractional events; placeholders must not
        # overwrite a valid modern value. See PyFLP Project.tempo.
        legacy_tempo=coarse_tempo+(fine_tempo or 0)/1000 if coarse_tempo is not None else None
        if modern_tempo is not None and MIN_TEMPO<=modern_tempo<=MAX_TEMPO:self.set_tempo(modern_tempo)
        elif legacy_tempo is not None and MIN_TEMPO<=legacy_tempo<=MAX_TEMPO:
            self.set_tempo(legacy_tempo)
            if modern_tempo is not None:self.warn(f'Invalid modern tempo ({modern_tempo:g} BPM); recovered legacy tempo {legacy_tempo:g} BPM.')
        elif modern_tempo is not None:self.set_tempo(modern_tempo)
        elif legacy_tempo is not None:self.set_tempo(legacy_tempo)
        else:self.warn('No project tempo event found; using 120 BPM. Set the correct tempo before playback.')
        if len(playlists)>1:self.warn('Only the first FLP arrangement was imported; other arrangements remain in the source project.')
        tmap={};pmap={};audio_rows={};used=set()
        def channel_track(channel):
            if channel not in tmap:
                c=rack.get(channel,dict(name='Channel '+str(channel+1),type=0));t=self.add_track(track(c['name']));tmap[channel]=t
                if c.get('sample'):
                    audio=self.audio(self.resolve(c['sample']))
                    if audio:t.update(sample=audio,sampler=True,chromatic=True,rootNote=min(96,c.get('root',60)),oneShot=False)
                    else:t['mute']=True
                if c.get('type',0) not in (0,4):self.instrument_warning(t,['source instrument / assign a VST'])
            return tmap[channel]
        def pattern_parts(channel,pid):
            key=(channel,pid)
            if key not in pmap:
                p=patterns[pid];notes=p['notes'].get(channel,[])
                length=p['length'] or max(4,math.ceil(max((n[0]+n[1] for ns in p['notes'].values() for n in ns),default=4)/4)*4)
                if length>16384:raise ValueError('FLP pattern exceeds 4096 bars.')
                parts=[];start=0.
                while start<length-1e-8:
                    span=min(256.,length-start);chunk=[]
                    for n in notes:
                        a=max(start,n[0]);b=min(start+span,n[0]+n[1])
                        if b>a:
                            copy=n.copy();copy[0]=a-start;copy[1]=b-a;chunk.append(copy)
                            if n[0]<start:self.warn('A sustained note crosses a split pattern boundary and is retriggered: '+p['name'])
                    name=p['name']+(f' / Part {len(parts)+1}' if length>256 else '')
                    parts.append((start,span,self.add_pattern(channel_track(channel),name,max(.25,span),chunk)))
                    start+=span
                pmap[key]=(length,parts)
                if length>256:self.warn('Long pattern split into editable parts, with playlist timing preserved: '+p['name'])
            return pmap[key]
        for at,base,index,length,row,start,end in playlists[0] if playlists else []:
            if index>base:
                pid=index-base
                if pid not in patterns:self.warn('Playlist references missing pattern '+str(pid));continue
                for channel in patterns[pid]['notes']:
                    t=channel_track(channel);period,parts=pattern_parts(channel,pid);offset=max(0,start/ppq) if math.isfinite(start) else 0
                    if len(parts)==1:
                        c=clip(at,length,parts[0][2],name=patterns[pid]['name']);c[7]=offset%period;t['clips'].append(c)
                    else:
                        elapsed=0.
                        while elapsed<length-1e-8:
                            phase=(offset+elapsed)%period;part=next((p for p in parts if p[0]<=phase<p[0]+p[1]),parts[0]);span=min(length-elapsed,part[0]+part[1]-phase)
                            if span<=1e-8:raise ValueError('Invalid FLP pattern repetition.')
                            c=clip(at+elapsed,span,part[2],name=patterns[pid]['name']);c[7]=phase-part[0];t['clips'].append(c);elapsed+=span
                    used.add(pid)
            else:
                channel=index;source=rack.get(channel,{})
                if source.get('type')==5:self.warn('Automation clips require manual migration.');continue
                file=self.resolve(source.get('sample'));audio=self.audio(file)
                # Multiple placements on a playlist lane belong to ONE track.
                # Creating a track per clip exhausted 512 on ordinary songs.
                if row not in audio_rows:audio_rows[row]=self.add_track(track(track_names.get(500-row,source.get('name','Audio '+str(channel+1)))))
                t=audio_rows[row]
                t['clips'].append(clip(at,length,offset=max(0,start) if math.isfinite(start) else 0,name=t['name'],audio=audio,muted=not audio))
                if not audio:t['clips'][-1][8]='[Missing audio] '+t['name']
        # Keep unplaced patterns editable, without inventing arrangement placements.
        for pid,p in patterns.items():
            for channel in p['notes']:pattern_parts(channel,pid)
        for channel,source in rack.items():
            if source.get('type')!=5 and channel not in tmap and (not playlists or source.get('type')!=4):channel_track(channel)
        if not self.project['tracks']:self.add_track(track('Track 1'))
        self.warn('FLP channels become editable VampDAW tracks. Source playlist lanes, mixer routing, plugin states, automation, channel envelopes and time-stretch are not recreated. Choose instruments for imported MIDI tracks.')
        if not playlists and patterns:self.warn('No supported playlist was found; patterns are available in Project Pool.')

    def dawproject(self):
        import zipfile
        with zipfile.ZipFile(self.source) as z:
            infos=z.infolist()
            if len(infos)>25000 or sum(i.file_size for i in infos)>8*1024**3:
                raise ValueError('DAWproject exceeds 8 GiB or 25000 entries')
            if z.getinfo('project.xml').file_size>64*1024*1024:raise ValueError('Project XML is too large')
            xml=z.read('project.xml')
            if b'<!DOCTYPE' in xml.upper() or b'<!ENTITY' in xml.upper():raise ValueError('Unsupported XML declaration')
            root=ET.fromstring(xml)
            for e in root.iter():e.tag=e.tag.rsplit('}',1)[-1]
            tempo=root.find('./Transport/Tempo')
            if tempo is not None:self.set_tempo(number(tempo.get('value'),120))
            # Pluto stores beat positions. Keep transport events distinct from track automation.
            def timeline(tag,kind):
                node=root.find('./Arrangement/'+tag)
                if node is None:return []
                if node.get('timeUnit','beats')!='beats':
                    self.warn('Unsupported timeline unit on '+tag);return []
                return [(number(e.get('time')),e) for e in node.findall(kind) if 0<=number(e.get('time'))<=16384]
            tempos={};meters={}
            for at,e in timeline('TempoAutomation','RealPoint'):
                v=number(e.get('value'))
                if MIN_TEMPO<=v<=MAX_TEMPO:tempos[at]=[at,v,e.get('interpolation')=='linear']
                else:self.warn('Skipped an invalid tempo point')
            def meter(at,e):
                n=int(number(e.get('numerator')));d=int(number(e.get('denominator')))
                if 1<=n<=32 and d in (1,2,4,8,16,32):meters[at]=[at,n,d]
                else:self.warn('Skipped an invalid time signature')
            signature=root.find('./Transport/TimeSignature')
            if signature is not None:meter(0,signature)
            for at,e in timeline('TimeSignatureAutomation','TimeSignaturePoint'):meter(at,e)
            marks=timeline('Markers','Marker')
            if len(marks)>256 or len(tempos)>2048 or len(meters)>1024:raise ValueError('Too many transport events')
            self.project.update(tempoMap=sorted(tempos.values()),meterMap=sorted(meters.values()),
                                markers=[[at,e.get('name','Marker'),i%8] for i,(at,e) in enumerate(marks)])
            by_id={};params={};assets={}
            for item in root.findall('./Structure//Track'):
                ch=item.find('Channel')
                if ch is None:continue
                t=track(item.get('name','Track'))
                if ch.get('role')=='master':self.project['master']=t
                else:self.add_track(t)
                by_id[item.get('id')]=t
                for prop,key,initial in [('Volume','volume',1.),('Pan','pan',.5)]:
                    par=ch.find(prop)
                    if par is not None:
                        num=number(par.get('value'),initial)
                        t[key]=num if key=='volume' else num*2-1
                        if par.get('id'):params[par.get('id')]=0 if key=='volume' else 1
                mute=ch.find('Mute');t['mute']=mute is not None and mute.get('value')=='true'
                t['solo']=ch.get('solo')=='true'
                if ch.find('./Devices/*') is not None:self.warn('Reassign devices on '+t['name'])
            for lane in root.findall('./Arrangement//Lanes'):
                t=by_id.get(lane.get('track'))
                if not t:continue
                for pts in lane.findall('./Points'):
                    target=pts.find('Target');idx=params.get(target.get('parameter')) if target is not None else None
                    if idx is None:self.warn('Unsupported automation target');continue
                    data=[[number(p.get('time')),number(p.get('value'))] for p in pts.findall('RealPoint')]
                    t.setdefault('automationLanes',[]).append(dict(target=idx,points=data,name=('Volume','Pan')[idx],enabled=True))
                for c in lane.findall('./Clips/Clip'):
                    when=number(c.get('time'));duration=number(c.get('duration'),4)
                    offset=number(c.get('playStart'));name=c.get('name','');muted=c.get('enable')=='false'
                    audio=c.find('.//Audio')
                    if audio is not None:
                        ref=audio.find('File');key=ref.get('path','') if ref is not None else ''
                        if key not in assets:
                            assets[key]=''
                            ext=Path(key).suffix.lower()
                            if key in z.namelist() and ext in ['.wav','.aiff','.aif','.flac','.mp3','.ogg','.m4a'] and z.getinfo(key).file_size<2**31:
                                path=self.output/('embedded-'+str(len(assets))+ext)
                                with z.open(key) as src,path.open('xb') as dst:
                                    import shutil
                                    shutil.copyfileobj(src,dst,1024*1024)
                                assets[key]=self.audio(path)
                            else:self.warn('External or missing media skipped: '+key)
                        if c.find('.//Warps') is not None:self.warn('Review warped audio timing')
                        if c.get('contentTimeUnit')!='seconds':offset*=60/self.project['bpm']
                        entry=clip(when,duration,offset=offset,name=name,audio=assets[key],muted=muted or not assets[key])
                        seconds=1 if c.get('fadeTimeUnit')=='seconds' else 60/self.project['bpm']
                        entry[5:7]=[max(0,number(c.get(prop))*seconds) for prop in ('fadeInTime','fadeOutTime')]
                        if c.get('loopEnd') is not None:self.warn('Check looped audio on '+t['name'])
                        t['clips'].append(entry)
                        continue
                    notes=c.find('.//Notes')
                    if notes is None:continue
                    parts=[]
                    for n in notes.findall('Note'):
                        parts.append([number(n.get('time')),number(n.get('duration'),.25),int(number(n.get('key'),60)),number(n.get('vel'),.8),0,0,int(number(n.get('channel')))])
                    length=number(c.get('loopEnd'),max(duration,offset+duration))
                    if number(c.get('loopStart'))!=0:self.warn('Review non-zero MIDI loop starts on '+t['name'])
                    if length>1024:self.warn('MIDI clip truncated to 1024 beats on '+t['name'])
                    if len(t['patterns'])>=255:raise ValueError('Too many patterns in one track')
                    t['patterns'].append(dict(name=name or 'MIDI',length=max(.25,min(1024,length)),notes=parts))
                    entry=clip(when,duration,len(t['patterns']),name=name,muted=muted);entry[7]=offset
                    t['clips'].append(entry)
            self.warn('Review routing, tempo changes and device assignments after exchange.')

    def write_exchange(self):
        import zipfile
        p=json.loads(self.source.read_text(encoding='utf-8'))
        target=self.output/'Arrangement.dawproject'
        def el(parent,tag,**kw):
            return ET.SubElement(parent,tag,{k:str(v).lower() if isinstance(v,bool) else str(v) for k,v in kw.items()})
        doc=ET.Element('Project',version='1.0')
        el(doc,'Application',name='Pluto',version='0.6.0')
        tr=el(doc,'Transport');el(tr,'Tempo',unit='bpm',value=p['bpm'],id='tempo')
        meters=sorted(p.get('meterMap',[]))
        signature=meters[0] if meters and meters[0][0]==0 else (0,4,4)
        el(tr,'TimeSignature',numerator=signature[1],denominator=signature[2],id='meter')
        st=el(doc,'Structure');lanes=el(el(doc,'Arrangement',id='arr'),'Lanes',id='timeline',timeUnit='beats')
        arr=doc.find('Arrangement')
        if p.get('markers'):
            marks=el(arr,'Markers',timeUnit='beats',id='markers')
            for at,name,_ in p['markers']:el(marks,'Marker',time=at,name=name)
        if p.get('tempoMap'):
            curve=el(arr,'TempoAutomation',unit='bpm',timeUnit='beats',id='tempos')
            el(curve,'Target',parameter='tempo')
            for point in sorted(p['tempoMap']):
                el(curve,'RealPoint',time=point[0],value=point[1],interpolation='linear' if len(point)>2 and point[2] else 'hold')
        if meters:
            curve=el(arr,'TimeSignatureAutomation',timeUnit='beats',id='meters')
            el(curve,'Target',parameter='meter')
            for at,n,d in meters:el(curve,'TimeSignaturePoint',time=at,numerator=n,denominator=d)
        files={};media={}
        def export_asset(file):
            path=Path(file)
            if not path.is_absolute():path=self.source.parent/path
            path=path.resolve()
            if not path.is_file() or path.suffix.lower() not in ('.wav','.aiff','.flac','.mp3','.ogg','.m4a','.aif'):
                self.warn('Audio file missing or unsupported: '+str(path));return ''
            if path not in files:
                # Decode to a known PCM layout for interoperable rate, duration and channel metadata.
                converted=self.audio(path)
                if not converted:return ''
                with Path(converted).open('rb') as f:
                    if f.read(4)!=b'RIFF':raise ValueError('Expected WAV audio')
                    f.seek(12);rate=0
                    while True:
                        block=f.read(8)
                        if len(block)<8:raise ValueError('Invalid WAV header')
                        tag,size=struct.unpack('<4sI',block)
                        if tag==b'fmt ':
                            fmt=f.read(min(size,16));rate=struct.unpack_from('<I',fmt,4)[0]
                            f.seek(size-len(fmt)+(size%2),1)
                        elif tag==b'data' and rate:break
                        else:f.seek(size+(size%2),1)
                name='Audio/Media-'+str(len(files)+1)+'.wav'
                files[path]=name;media[name]=(converted,rate,size/(8*rate))
            return files[path]
        for i,t in enumerate(p['tracks']+[p['master']]):
            self.status('DAWproject',.8*i/max(1,len(p['tracks'])))
            master=i==len(p['tracks']);s=str(i)
            track_node=el(st,'Track',id='track'+s,name=t.get('name','Track'),contentType='audio notes',loaded=True)
            ch=el(track_node,'Channel',id='master' if master else 'channel'+s,audioChannels=2,role='master' if master else 'regular',solo=t.get('solo',False))
            if not master:ch.set('destination','master')
            el(ch,'Mute',value=t.get('mute',False),id='mute'+s)
            el(ch,'Pan',value=(1+t.get('pan',0))/2,unit='normalized',min=0,max=1,id='pan'+s)
            el(ch,'Volume',value=t.get('volume',1),unit='linear',min=0,max=2,id='vol'+s)
            lane=el(lanes,'Lanes',id='lane'+s,track='track'+s)
            clips=el(lane,'Clips',id='clips'+s)
            for j,c in enumerate(t.get('clips',[])):
                name=c[8];audio=c[11] or (t.get('sample') if not t.get('sampler') else '')
                part=el(clips,'Clip',time=c[0],duration=c[1],name=name,enable=not c[10])
                cid=s+'_'+str(j)
                if audio:
                    path=export_asset(audio)
                    if not path:clips.remove(part);continue
                    part.set('contentTimeUnit','seconds');part.set('playStart',str(c[3]))
                    part.set('fadeTimeUnit','seconds');part.set('fadeInTime',str(c[5]));part.set('fadeOutTime',str(c[6]))
                    if abs(c[4]-1)>.0001 or (len(c)>12 and c[12]):self.warn('Check clip gain and warp on '+t.get('name','Track'))
                    _,rate,duration=media[path]
                    wave=el(part,'Audio',id='a'+cid,algorithm='raw',channels=2,sampleRate=rate,duration=duration)
                    el(wave,'File',path=path,external=False)
                else:
                    pat=t['patterns'][c[2]-1] if c[2] else t
                    part.set('playStart',str(c[7]));part.set('loopStart','0')
                    part.set('loopEnd',str(pat.get('length',t.get('patternLength',4))))
                    notes=el(part,'Notes',id='n'+cid)
                    for n in pat.get('notes',[]):
                        if len(n)>7 and n[7]:continue
                        el(notes,'Note',time=n[0],duration=n[1],key=n[2],vel=n[3],channel=n[6] if len(n)>6 else 0)
            curves=list(t.get('automationLanes',[]))
            if t.get('automationEnabled'):curves.append(dict(target=t.get('automationTarget'),points=t.get('automation',[])))
            for k,curve in enumerate(curves):
                a=curve.get('target')
                if a not in (0,1) or not curve.get('enabled',True) or not curve.get('points'):continue
                ps=el(lane,'Points',id='pts'+s+'_'+str(k),unit='normalized' if a else 'linear',timeUnit='beats')
                el(ps,'Target',parameter=('pan' if a else 'vol')+s)
                for x,y in curve['points']:el(ps,'RealPoint',time=x,value=y,interpolation='linear')
            if t.get('plugins') or t.get('sends') or t.get('zones'):self.warn('Devices, layered samples and sends omitted on '+t.get('name','Track'))
        meta=ET.Element('MetaData');el(meta,'Title').text=p.get('name','Pluto')
        with zipfile.ZipFile(target,'x',zipfile.ZIP_DEFLATED) as z:
            z.writestr('project.xml',ET.tostring(doc,encoding='utf-8',xml_declaration=True))
            z.writestr('metadata.xml',ET.tostring(meta,encoding='utf-8',xml_declaration=True))
            for key,(path,_,_) in media.items():z.write(path,key)
        result=dict(passed=True,exchange=str(target),warnings=self.warnings)
        (self.output/'report.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
        return result

    def run(self):
        self.output.mkdir(parents=True,exist_ok=True)
        if self.source.suffix.lower()=='.plutoexchange':return self.write_exchange()
        if self.source.suffix.lower()=='.dawproject':self.dawproject()
        elif self.source.suffix.lower()=='.als':self.als()
        elif self.source.suffix.lower()=='.flp':self.flp()
        else:raise ValueError('Choose an .als or .flp project.')
        if not self.project['tracks']:raise ValueError('No supported tracks or patterns were found in this project.')
        self.set_tempo(self.project['bpm'])
        end=max((c[0]+c[1] for t in self.project['tracks'] for c in t['clips']),default=32)
        if self.source.suffix.lower()=='.dawproject':
            end=max([end]+[x[0] for kind in ('markers','tempoMap','meterMap') for x in self.project.get(kind,[])])
        if end>16384:raise ValueError('Arrangement exceeds 4096 bars.')
        self.project['bars']=max(1,math.ceil(end/4));self.status('Writing editable project',.95)
        target=self.output/'Imported.vamp';target.write_text(json.dumps(self.project,ensure_ascii=False,allow_nan=False),encoding='utf-8')
        result=dict(passed=True,source=str(self.source),project=str(target),tracks=len(self.project['tracks']),clips=sum(len(t['clips']) for t in self.project['tracks']),warnings=self.warnings,missing_audio=self.missing,devices_to_assign=self.devices,source_modified=False)
        (self.output/'report.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
        lines=['VampDAW / PROJECT IMPORT',self.source.name,'Tracks: '+str(result['tracks'])+' | Clips: '+str(result['clips']),'','Original file is unchanged. Save your work as a .vamp project.','','Review before playback:']+self.warnings
        (self.output/'Import Report.txt').write_text('\n'.join(lines),encoding='utf-8-sig');self.status('Import complete',1);return result

def main():
    p=argparse.ArgumentParser();p.add_argument('--source',required=True);p.add_argument('--output',required=True);p.add_argument('--encoder',required=True);a=p.parse_args()
    try:Importer(a.source,a.output,a.encoder).run()
    except Exception as e:
        out=Path(a.output);out.mkdir(parents=True,exist_ok=True);(out/'report.json').write_text(json.dumps(dict(passed=False,error=str(e))),encoding='utf-8');raise SystemExit(1)
if __name__=='__main__':main()
