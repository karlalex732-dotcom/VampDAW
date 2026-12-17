from pathlib import Path
import json, math, re, xml.etree.ElementTree as ET
root=Path(__file__).resolve().parents[1]
manifest=json.loads((root/"assets/tabler/manifest.json").read_text(encoding="utf-8"))
icons={}
for name,filename in manifest["icons"].items():
    tree=ET.parse(root/"assets/tabler/outline"/(filename+".svg"))
    icons[name]=[(node.tag.rsplit("}",1)[-1],dict(node.attrib)) for node in tree.getroot() if node.attrib.get("stroke")!="none"]
pluto_paths = json.loads((root / "assets/pluto-icons/paths.json").read_text(encoding="utf-8"))
if set(pluto_paths) - icons.keys():
    raise ValueError(f"Unknown Pluto icon: {set(pluto_paths) - icons.keys()}")
for name, path in pluto_paths.items():
    icons[name] = [("path", {"d": path})]

def f(v):
    value=f'{float(v):.5f}'.rstrip('0').rstrip('.')
    if '.' not in value:value+='.'
    return value+'f'
def pt(p):return ','.join(f(v) for v in p)

def arc(start,rx,ry,angle,large,sweep,end):
    rx,ry=abs(rx),abs(ry)
    if not rx or not ry or start==end:return [('L',end)] if start!=end else []
    phi=math.radians(angle);c,s=math.cos(phi),math.sin(phi)
    dx,dy=(start[0]-end[0])/2,(start[1]-end[1])/2
    x,y=c*dx+s*dy,-s*dx+c*dy
    scale=x*x/(rx*rx)+y*y/(ry*ry)
    if scale>1:rx*=math.sqrt(scale);ry*=math.sqrt(scale)
    ratio=max(0,(rx*rx*ry*ry-rx*rx*y*y-ry*ry*x*x)/(rx*rx*y*y+ry*ry*x*x))
    k=(-1 if bool(large)==bool(sweep) else 1)*math.sqrt(ratio)
    cxp,cyp=k*rx*y/ry,-k*ry*x/rx
    cx=c*cxp-s*cyp+(start[0]+end[0])/2;cy=s*cxp+c*cyp+(start[1]+end[1])/2
    a=math.atan2((y-cyp)/ry,(x-cxp)/rx);b=math.atan2((-y-cyp)/ry,(-x-cxp)/rx)-a
    if not sweep and b>0:b-=2*math.pi
    if sweep and b<0:b+=2*math.pi
    n=max(1,math.ceil(abs(b)/(math.pi/2)));step=b/n;out=[]
    def point(t):return (cx+c*rx*math.cos(t)-s*ry*math.sin(t),cy+s*rx*math.cos(t)+c*ry*math.sin(t))
    def tangent(t):return (-c*rx*math.sin(t)-s*ry*math.cos(t),-s*rx*math.sin(t)+c*ry*math.cos(t))
    for i in range(n):
        t=a+i*step;u=t+step;q=4/3*math.tan(step/4);p0=point(t);p1=point(u);d0=tangent(t);d1=tangent(u)
        out.append(('C',(p0[0]+q*d0[0],p0[1]+q*d0[1],p1[0]-q*d1[0],p1[1]-q*d1[1],*p1)))
    return out

def path_commands(d):
    tokens=re.findall(r'[A-Za-z]|[-+]?(?:\d*\.\d+|\d+\.?\d*)(?:[eE][-+]?\d+)?',d)
    i=0;cmd='';p=(0.,0.);origin=p;last_control=None;out=[]
    sizes={'M':2,'L':2,'H':1,'V':1,'C':6,'S':4,'Q':4,'T':2,'A':7}
    while i<len(tokens):
        if tokens[i].isalpha():cmd=tokens[i];i+=1
        upper=cmd.upper();relative=cmd.islower()
        if upper=='Z':out.append(('Z',()));p=origin;cmd='';last_control=None;continue
        n=sizes[upper];v=list(map(float,tokens[i:i+n]));i+=n
        def absolute(x,y):return (x+p[0],y+p[1]) if relative else (x,y)
        if upper=='M':p=absolute(*v);origin=p;out.append(('M',p));cmd='l' if relative else 'L';last_control=None
        elif upper in ('L','H','V'):
            end=absolute(*v) if upper=='L' else ((p[0]+v[0] if relative else v[0],p[1]) if upper=='H' else (p[0],p[1]+v[0] if relative else v[0]))
            out.append(('L',end));p=end;last_control=None
        elif upper=='C':
            a=absolute(v[0],v[1]);b=absolute(v[2],v[3]);end=absolute(v[4],v[5]);out.append(('C',(*a,*b,*end)));last_control=b;p=end
        elif upper=='S':
            a=(2*p[0]-last_control[0],2*p[1]-last_control[1]) if last_control else p;b=absolute(v[0],v[1]);end=absolute(v[2],v[3]);out.append(('C',(*a,*b,*end)));last_control=b;p=end
        elif upper in ('Q','T'):
            control=absolute(v[0],v[1]) if upper=='Q' else ((2*p[0]-last_control[0],2*p[1]-last_control[1]) if last_control else p)
            end=absolute(v[-2],v[-1]);a=(p[0]+2/3*(control[0]-p[0]),p[1]+2/3*(control[1]-p[1]));b=(end[0]+2/3*(control[0]-end[0]),end[1]+2/3*(control[1]-end[1]));out.append(('C',(*a,*b,*end)));last_control=control;p=end
        elif upper=='A':
            end=absolute(v[5],v[6]);out.extend(arc(p,*v[:5],end));p=end;last_control=None
    return out

lines=['#pragma once','#include <windows.h>','#include <gdiplus.h>','#include <algorithm>',
    '// Pluto icon paths are stored in assets/pluto-icons/paths.json.',
    '// Regenerate with tools/generate-tabler-icons.py.',
    'namespace pluto::ui {','enum class ButtonIcon {None,'+','.join(icons)+'};',
    'inline void drawPreviewIcon(Gdiplus::Graphics&g,Gdiplus::RectF rect,ButtonIcon icon,COLORREF ink,float requested=15){',
    'if(icon==ButtonIcon::None||rect.Width<=0||rect.Height<=0)return;',
    'auto saved=g.Save();float size=std::min({requested,rect.Width,rect.Height});g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);',
    'g.TranslateTransform(rect.X+(rect.Width-size)*.5f,rect.Y+(rect.Height-size)*.5f);g.ScaleTransform(size/24,size/24);',
    'const auto color=Gdiplus::Color(255,GetRValue(ink),GetGValue(ink),GetBValue(ink));',
    'float stroke=size<15?2.12f:1.85f;',
    'if(icon==ButtonIcon::ListMusic||icon==ButtonIcon::Piano||icon==ButtonIcon::Library)stroke=2.65f;',
    'Gdiplus::Pen pen(color,stroke);pen.SetStartCap(Gdiplus::LineCapRound);pen.SetEndCap(Gdiplus::LineCapRound);pen.SetLineJoin(Gdiplus::LineJoinRound);',
    'switch(icon){']
for name,nodes in icons.items():
    lines.append('case ButtonIcon::'+name+':{')
    if name in pluto_paths:
        points=[(x,y) for _, coords in path_commands(pluto_paths[name]) for x,y in zip(coords[::2],coords[1::2])]
        xs,ys=zip(*points)
        lines.append('g.TranslateTransform('+pt((12-(min(xs)+max(xs))/2,12-(min(ys)+max(ys))/2))+');')
    for tag,attrs in nodes:
        if tag=='path':
            lines.append('{Gdiplus::GraphicsPath path;')
            current=(0.,0.);origin=current
            for cmd,v in path_commands(attrs['d']):
                if cmd=='M':lines.append('path.StartFigure();');current=v;origin=v
                elif cmd=='L':lines.append('path.AddLine('+pt(current)+','+pt(v)+');');current=v
                elif cmd=='C':lines.append('path.AddBezier('+pt(current)+','+pt(v)+');');current=v[-2:]
                elif cmd=='Z':lines.append('path.CloseFigure();');current=origin
            if name in ('Play','Pause','Square'):
                lines.append('Gdiplus::SolidBrush fill(color);g.FillPath(&fill,&path);}')
            else:
                if name=='Sparkles':lines.append('Gdiplus::SolidBrush fill(color);g.FillPath(&fill,&path);')
                lines.append('g.DrawPath(&pen,&path);}')
            if name in ('Grid3x3','Waypoints'):
                marks=[(5,5),(19,12),(12,19)] if name=='Grid3x3' else [(4,17),(20,7)]
                lines.append('{Gdiplus::SolidBrush dot(color);'+''.join('g.FillEllipse(&dot,'+pt((x-1.6,y-1.6,3.2,3.2))+');' for x,y in marks)+'}')
        elif tag=='circle':
            cx,cy,r=map(float,(attrs['cx'],attrs['cy'],attrs['r']));lines.append(f'g.DrawEllipse(&pen,{pt((cx-r,cy-r,r*2,r*2))});')
        elif tag=='ellipse':
            cx,cy,rx,ry=map(float,(attrs['cx'],attrs['cy'],attrs['rx'],attrs['ry']));lines.append(f'g.DrawEllipse(&pen,{pt((cx-rx,cy-ry,rx*2,ry*2))});')
        elif tag=='line':lines.append('g.DrawLine(&pen,'+pt(float(attrs[k]) for k in ['x1','y1','x2','y2'])+');')
        elif tag in ['polyline','polygon']:
            values=[float(x) for x in re.findall(r'[-+]?[\d.]+',attrs['points'])];points=list(zip(values[::2],values[1::2]));items=','.join('{'+pt(p)+'}' for p in points);lines.append('{Gdiplus::PointF points[]={'+items+'};g.Draw'+('Polygon' if tag=='polygon' else 'Lines')+'(&pen,points,'+str(len(points))+');}')
        elif tag=='rect':
            x,y,w,h=[float(attrs.get(k,0)) for k in ['x','y','width','height']];r=min(float(attrs.get('rx',0)),w/2,h/2)
            if not r:lines.append('g.DrawRectangle(&pen,'+pt((x,y,w,h))+');')
            else:
                lines.append('{Gdiplus::GraphicsPath path;')
                for a,b,angle in [(x,y,180),(x+w-2*r,y,270),(x+w-2*r,y+h-2*r,0),(x,y+h-2*r,90)]:lines.append('path.AddArc('+pt((a,b,2*r,2*r,angle,90))+');')
                lines.append('path.CloseFigure();g.DrawPath(&pen,&path);}')
        else:raise ValueError(tag)
    lines.append('break;}')
lines+=['default:break;}','g.Restore(saved);','}','}']
(root/'src/button_icons.hpp').write_text('\n'.join(lines)+'\n',encoding='utf-8')
print(f"Generated {len(icons)} icons as native drawing commands")
