#pragma once
#include <windows.h>
#include <gdiplus.h>
#include <algorithm>
// Generated from Tabler Icons 3.56.0 (MIT); original SVG assets retained in assets/tabler.
// Regenerate with tools/generate-tabler-icons.py. License: assets/tabler/LICENSE.txt.
namespace vamp::ui {
enum class ButtonIcon {None,Play,Pause,Square,Circle,Plus,Minus,X,ChevronLeft,ChevronRight,ChevronDown,ChevronUp,Maximize2,Undo2,Redo2,Pencil,Paintbrush,BoxSelect,Scissors,VolumeX,ZoomIn,Magnet,Save,FolderOpen,Repeat2,MoveHorizontal,Headphones,Power,Snowflake,ArrowUpRight,ListMusic,Piano,Grid3x3,Waypoints,Settings2,Ellipsis,GripVertical,AudioLines,SlidersHorizontal,Trash2,RefreshCw,Search,Eye,EyeOff,Ghost,Music2,Stamp,Library,Plug,Settings,Upload,Download,Eraser,Spline,PenLine,MousePointer2,ListFilter,ArrowUpToLine,ArrowDownToLine,Minimize2,Moon,FolderPlus,PlusCircle,Timer,Volume2,Metronome,Microphone,USB,CPU,Route,Sidechain,Star,Drum,Equalizer,Compressor,Delay,Reverb,WaveSaw,Wind,Sparkles};
inline void drawPreviewIcon(Gdiplus::Graphics&g,Gdiplus::RectF rect,ButtonIcon icon,COLORREF ink,float requested=15){
if(icon==ButtonIcon::None||rect.Width<=0||rect.Height<=0)return;
auto saved=g.Save();float size=std::min({requested,rect.Width,rect.Height});g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
g.TranslateTransform(rect.X+(rect.Width-size)*.5f,rect.Y+(rect.Height-size)*.5f);g.ScaleTransform(size/24,size/24);
Gdiplus::Pen pen(Gdiplus::Color(255,GetRValue(ink),GetGValue(ink),GetBValue(ink)),1.8f);pen.SetStartCap(Gdiplus::LineCapRound);pen.SetEndCap(Gdiplus::LineCapRound);pen.SetLineJoin(Gdiplus::LineJoinRound);
switch(icon){
case ButtonIcon::Play:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(7.f,4.f,7.f,20.f);
path.AddLine(7.f,20.f,20.f,12.f);
path.AddLine(20.f,12.f,7.f,4.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Pause:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(6.f,6.f,6.f,5.44772f,6.44772f,5.f,7.f,5.f);
path.AddLine(7.f,5.f,9.f,5.f);
path.AddBezier(9.f,5.f,9.55228f,5.f,10.f,5.44772f,10.f,6.f);
path.AddLine(10.f,6.f,10.f,18.f);
path.AddBezier(10.f,18.f,10.f,18.55228f,9.55228f,19.f,9.f,19.f);
path.AddLine(9.f,19.f,7.f,19.f);
path.AddBezier(7.f,19.f,6.44772f,19.f,6.f,18.55228f,6.f,18.f);
path.AddLine(6.f,18.f,6.f,6.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(14.f,6.f,14.f,5.44772f,14.44772f,5.f,15.f,5.f);
path.AddLine(15.f,5.f,17.f,5.f);
path.AddBezier(17.f,5.f,17.55228f,5.f,18.f,5.44772f,18.f,6.f);
path.AddLine(18.f,6.f,18.f,18.f);
path.AddBezier(18.f,18.f,18.f,18.55228f,17.55228f,19.f,17.f,19.f);
path.AddLine(17.f,19.f,15.f,19.f);
path.AddBezier(15.f,19.f,14.44772f,19.f,14.f,18.55228f,14.f,18.f);
path.AddLine(14.f,18.f,14.f,6.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Square:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(5.f,7.f,5.f,5.89543f,5.89543f,5.f,7.f,5.f);
path.AddLine(7.f,5.f,17.f,5.f);
path.AddBezier(17.f,5.f,18.10457f,5.f,19.f,5.89543f,19.f,7.f);
path.AddLine(19.f,7.f,19.f,17.f);
path.AddBezier(19.f,17.f,19.f,18.10457f,18.10457f,19.f,17.f,19.f);
path.AddLine(17.f,19.f,7.f,19.f);
path.AddBezier(7.f,19.f,5.89543f,19.f,5.f,18.10457f,5.f,17.f);
path.AddLine(5.f,17.f,5.f,7.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Circle:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(5.f,12.f,5.f,15.86599f,8.13401f,19.f,12.f,19.f);
path.AddBezier(12.f,19.f,15.86599f,19.f,19.f,15.86599f,19.f,12.f);
path.AddBezier(19.f,12.f,19.f,8.13401f,15.86599f,5.f,12.f,5.f);
path.AddBezier(12.f,5.f,8.13401f,5.f,5.f,8.13401f,5.f,12.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Plus:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,5.f,12.f,19.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.f,12.f,19.f,12.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Minus:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.f,12.f,19.f,12.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::X:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(18.f,6.f,6.f,18.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,6.f,18.f,18.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ChevronLeft:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(15.f,6.f,9.f,12.f);
path.AddLine(9.f,12.f,15.f,18.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ChevronRight:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,6.f,15.f,12.f);
path.AddLine(15.f,12.f,9.f,18.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ChevronDown:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,9.f,12.f,15.f);
path.AddLine(12.f,15.f,18.f,9.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ChevronUp:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,15.f,12.f,9.f);
path.AddLine(12.f,9.f,18.f,15.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Maximize2:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(16.f,4.f,20.f,4.f);
path.AddLine(20.f,4.f,20.f,8.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(14.f,10.f,20.f,4.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(8.f,20.f,4.f,20.f);
path.AddLine(4.f,20.f,4.f,16.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,20.f,10.f,14.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(16.f,20.f,20.f,20.f);
path.AddLine(20.f,20.f,20.f,16.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(14.f,14.f,20.f,20.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(8.f,4.f,4.f,4.f);
path.AddLine(4.f,4.f,4.f,8.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,4.f,10.f,10.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Undo2:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,14.f,5.f,10.f);
path.AddLine(5.f,10.f,9.f,6.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.f,10.f,16.f,10.f);
path.AddBezier(16.f,10.f,18.20914f,10.f,20.f,11.79086f,20.f,14.f);
path.AddBezier(20.f,14.f,20.f,16.20914f,18.20914f,18.f,16.f,18.f);
path.AddLine(16.f,18.f,15.f,18.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Redo2:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(15.f,14.f,19.f,10.f);
path.AddLine(19.f,10.f,15.f,6.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(19.f,10.f,8.f,10.f);
path.AddBezier(8.f,10.f,5.79086f,10.f,4.f,11.79086f,4.f,14.f);
path.AddBezier(4.f,14.f,4.f,16.20914f,5.79086f,18.f,8.f,18.f);
path.AddLine(8.f,18.f,9.f,18.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Pencil:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,20.f,8.f,20.f);
path.AddLine(8.f,20.f,18.5f,9.5f);
path.AddBezier(18.5f,9.5f,19.60457f,8.39543f,19.60457f,6.60457f,18.5f,5.5f);
path.AddBezier(18.5f,5.5f,17.39543f,4.39543f,15.60457f,4.39543f,14.5f,5.5f);
path.AddLine(14.5f,5.5f,4.f,16.f);
path.AddLine(4.f,16.f,4.f,20.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(13.5f,6.5f,17.5f,10.5f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Paintbrush:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,21.f,3.f,17.f);
path.AddBezier(3.f,17.f,3.f,14.79086f,4.79086f,13.f,7.f,13.f);
path.AddBezier(7.f,13.f,9.20914f,13.f,11.f,14.79086f,11.f,17.f);
path.AddBezier(11.f,17.f,11.f,19.20914f,9.20914f,21.f,7.f,21.f);
path.AddLine(7.f,21.f,3.f,21.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(21.f,3.f,15.18561f,3.7953f,10.2732f,7.70988f,8.2f,13.2f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(21.f,3.f,20.2047f,8.81439f,16.29012f,13.7268f,10.8f,15.8f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(10.6f,9.f,12.54316f,9.89687f,14.10313f,11.45684f,15.f,13.4f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::BoxSelect:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(4.f,6.f,4.f,4.89543f,4.89543f,4.f,6.f,4.f);
path.StartFigure();
path.AddLine(9.f,4.f,10.5f,4.f);
path.StartFigure();
path.AddLine(13.5f,4.f,15.f,4.f);
path.StartFigure();
path.AddBezier(18.f,4.f,19.10457f,4.f,20.f,4.89543f,20.f,6.f);
path.StartFigure();
path.AddLine(20.f,9.f,20.f,10.5f);
path.StartFigure();
path.AddLine(20.f,13.5f,20.f,15.f);
path.StartFigure();
path.AddBezier(20.f,18.f,20.f,19.10457f,19.10457f,20.f,18.f,20.f);
path.StartFigure();
path.AddLine(15.f,20.f,13.5f,20.f);
path.StartFigure();
path.AddLine(10.5f,20.f,9.f,20.f);
path.StartFigure();
path.AddBezier(6.f,20.f,4.89543f,20.f,4.f,19.10457f,4.f,18.f);
path.StartFigure();
path.AddLine(4.f,15.f,4.f,13.5f);
path.StartFigure();
path.AddLine(4.f,10.5f,4.f,9.f);
path.StartFigure();
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Scissors:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(4.f,17.f,4.f,18.65685f,5.34315f,20.f,7.f,20.f);
path.AddBezier(7.f,20.f,8.65685f,20.f,10.f,18.65685f,10.f,17.f);
path.AddBezier(10.f,17.f,10.f,15.34315f,8.65685f,14.f,7.f,14.f);
path.AddBezier(7.f,14.f,5.34315f,14.f,4.f,15.34315f,4.f,17.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(14.f,17.f,14.f,18.65685f,15.34315f,20.f,17.f,20.f);
path.AddBezier(17.f,20.f,18.65685f,20.f,20.f,18.65685f,20.f,17.f);
path.AddBezier(20.f,17.f,20.f,15.34315f,18.65685f,14.f,17.f,14.f);
path.AddBezier(17.f,14.f,15.34315f,14.f,14.f,15.34315f,14.f,17.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.15f,14.85f,18.f,4.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,4.f,14.85f,14.85f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::VolumeX:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(15.f,8.f,16.5267f,9.14502f,17.26848f,11.05922f,16.912f,12.934f);
path.StartFigure();
path.AddBezier(15.535f,15.536f,15.36786f,15.70312f,15.18908f,15.85817f,15.f,16.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(17.7f,5.f,21.00772f,7.67313f,21.99283f,12.29674f,20.062f,16.086f);
path.StartFigure();
path.AddBezier(18.386f,18.385f,18.16798f,18.60158f,17.93902f,18.80685f,17.7f,19.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.069f,5.054f,9.5f,4.5f);
path.AddBezier(9.5f,4.5f,9.6806f,4.14922f,10.08996f,3.98248f,10.46425f,4.10724f);
path.AddBezier(10.46425f,4.10724f,10.83855f,4.23201f,11.06599f,4.61102f,11.f,5.f);
path.AddLine(11.f,5.f,11.f,7.f);
path.StartFigure();
path.AddLine(11.f,11.f,11.f,19.f);
path.AddBezier(11.f,19.f,11.06599f,19.38898f,10.83855f,19.76799f,10.46425f,19.89276f);
path.AddBezier(10.46425f,19.89276f,10.08996f,20.01752f,9.6806f,19.85078f,9.5f,19.5f);
path.AddLine(9.5f,19.5f,6.f,15.f);
path.AddLine(6.f,15.f,4.f,15.f);
path.AddBezier(4.f,15.f,3.44772f,15.f,3.f,14.55228f,3.f,14.f);
path.AddLine(3.f,14.f,3.f,10.f);
path.AddBezier(3.f,10.f,3.f,9.44772f,3.44772f,9.f,4.f,9.f);
path.AddLine(4.f,9.f,6.f,9.f);
path.AddLine(6.f,9.f,7.294f,7.336f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,3.f,21.f,21.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ZoomIn:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(3.f,10.f,3.f,13.86599f,6.13401f,17.f,10.f,17.f);
path.AddBezier(10.f,17.f,13.86599f,17.f,17.f,13.86599f,17.f,10.f);
path.AddBezier(17.f,10.f,17.f,6.13401f,13.86599f,3.f,10.f,3.f);
path.AddBezier(10.f,3.f,6.13401f,3.f,3.f,6.13401f,3.f,10.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(7.f,10.f,13.f,10.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(10.f,7.f,10.f,13.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(21.f,21.f,15.f,15.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Magnet:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,13.f,4.f,5.f);
path.AddBezier(4.f,5.f,4.f,3.89543f,4.89543f,3.f,6.f,3.f);
path.AddLine(6.f,3.f,7.f,3.f);
path.AddBezier(7.f,3.f,8.10457f,3.f,9.f,3.89543f,9.f,5.f);
path.AddLine(9.f,5.f,9.f,13.f);
path.AddBezier(9.f,13.f,9.f,14.65685f,10.34315f,16.f,12.f,16.f);
path.AddBezier(12.f,16.f,13.65685f,16.f,15.f,14.65685f,15.f,13.f);
path.AddLine(15.f,13.f,15.f,5.f);
path.AddBezier(15.f,5.f,15.f,3.89543f,15.89543f,3.f,17.f,3.f);
path.AddLine(17.f,3.f,18.f,3.f);
path.AddBezier(18.f,3.f,19.10457f,3.f,20.f,3.89543f,20.f,5.f);
path.AddLine(20.f,5.f,20.f,13.f);
path.AddBezier(20.f,13.f,20.f,17.41828f,16.41828f,21.f,12.f,21.f);
path.AddBezier(12.f,21.f,7.58172f,21.f,4.f,17.41828f,4.f,13.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,8.f,9.f,8.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(15.f,8.f,19.f,8.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Save:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,4.f,16.f,4.f);
path.AddLine(16.f,4.f,20.f,8.f);
path.AddLine(20.f,8.f,20.f,18.f);
path.AddBezier(20.f,18.f,20.f,19.10457f,19.10457f,20.f,18.f,20.f);
path.AddLine(18.f,20.f,6.f,20.f);
path.AddBezier(6.f,20.f,4.89543f,20.f,4.f,19.10457f,4.f,18.f);
path.AddLine(4.f,18.f,4.f,6.f);
path.AddBezier(4.f,6.f,4.f,4.89543f,4.89543f,4.f,6.f,4.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(10.f,14.f,10.f,15.10457f,10.89543f,16.f,12.f,16.f);
path.AddBezier(12.f,16.f,13.10457f,16.f,14.f,15.10457f,14.f,14.f);
path.AddBezier(14.f,14.f,14.f,12.89543f,13.10457f,12.f,12.f,12.f);
path.AddBezier(12.f,12.f,10.89543f,12.f,10.f,12.89543f,10.f,14.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(14.f,4.f,14.f,8.f);
path.AddLine(14.f,8.f,8.f,8.f);
path.AddLine(8.f,8.f,8.f,4.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::FolderOpen:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.f,19.f,7.757f,11.649f);
path.AddBezier(7.757f,11.649f,7.90328f,11.25876f,8.27624f,11.00016f,8.693f,11.f);
path.AddLine(8.693f,11.f,21.f,11.f);
path.AddBezier(21.f,11.f,21.2938f,11.00014f,21.57268f,11.12946f,21.76258f,11.35365f);
path.AddBezier(21.76258f,11.35365f,21.95248f,11.57783f,22.03418f,11.87418f,21.986f,12.164f);
path.AddLine(21.986f,12.164f,20.99f,17.375f);
path.AddBezier(20.99f,17.375f,20.81004f,18.31775f,19.98577f,18.99975f,19.026f,19.f);
path.AddLine(19.026f,19.f,5.f,19.f);
path.AddBezier(5.f,19.f,3.89543f,19.f,3.f,18.10457f,3.f,17.f);
path.AddLine(3.f,17.f,3.f,6.f);
path.AddBezier(3.f,6.f,3.f,4.89543f,3.89543f,4.f,5.f,4.f);
path.AddLine(5.f,4.f,9.f,4.f);
path.AddLine(9.f,4.f,12.f,7.f);
path.AddLine(12.f,7.f,19.f,7.f);
path.AddBezier(19.f,7.f,20.10457f,7.f,21.f,7.89543f,21.f,9.f);
path.AddLine(21.f,9.f,21.f,11.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Repeat2:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,12.f,4.f,9.f);
path.AddBezier(4.f,9.f,4.f,7.34315f,5.34315f,6.f,7.f,6.f);
path.AddLine(7.f,6.f,20.f,6.f);
path.StartFigure();
path.AddLine(17.f,3.f,20.f,6.f);
path.AddLine(20.f,6.f,17.f,9.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(20.f,12.f,20.f,15.f);
path.AddBezier(20.f,15.f,20.f,16.65685f,18.65685f,18.f,17.f,18.f);
path.AddLine(17.f,18.f,4.f,18.f);
path.StartFigure();
path.AddLine(7.f,21.f,4.f,18.f);
path.AddLine(4.f,18.f,7.f,15.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::MoveHorizontal:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(7.f,8.f,3.f,12.f);
path.AddLine(3.f,12.f,7.f,16.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(17.f,8.f,21.f,12.f);
path.AddLine(21.f,12.f,17.f,16.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,12.f,21.f,12.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Headphones:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(4.f,15.f,4.f,13.89543f,4.89543f,13.f,6.f,13.f);
path.AddLine(6.f,13.f,7.f,13.f);
path.AddBezier(7.f,13.f,8.10457f,13.f,9.f,13.89543f,9.f,15.f);
path.AddLine(9.f,15.f,9.f,18.f);
path.AddBezier(9.f,18.f,9.f,19.10457f,8.10457f,20.f,7.f,20.f);
path.AddLine(7.f,20.f,6.f,20.f);
path.AddBezier(6.f,20.f,4.89543f,20.f,4.f,19.10457f,4.f,18.f);
path.AddLine(4.f,18.f,4.f,15.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(15.f,15.f,15.f,13.89543f,15.89543f,13.f,17.f,13.f);
path.AddLine(17.f,13.f,18.f,13.f);
path.AddBezier(18.f,13.f,19.10457f,13.f,20.f,13.89543f,20.f,15.f);
path.AddLine(20.f,15.f,20.f,18.f);
path.AddBezier(20.f,18.f,20.f,19.10457f,19.10457f,20.f,18.f,20.f);
path.AddLine(18.f,20.f,17.f,20.f);
path.AddBezier(17.f,20.f,15.89543f,20.f,15.f,19.10457f,15.f,18.f);
path.AddLine(15.f,18.f,15.f,15.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,15.f,4.f,12.f);
path.AddBezier(4.f,12.f,4.f,7.58172f,7.58172f,4.f,12.f,4.f);
path.AddBezier(12.f,4.f,16.41828f,4.f,20.f,7.58172f,20.f,12.f);
path.AddLine(20.f,12.f,20.f,15.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Power:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(7.f,6.f,4.51404f,8.09915f,3.60394f,11.52758f,4.7215f,14.58331f);
path.AddBezier(4.7215f,14.58331f,5.83907f,17.63904f,8.74632f,19.67136f,12.f,19.67136f);
path.AddBezier(12.f,19.67136f,15.25368f,19.67136f,18.16093f,17.63904f,19.2785f,14.58331f);
path.AddBezier(19.2785f,14.58331f,20.39606f,11.52758f,19.48596f,8.09915f,17.f,6.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,4.f,12.f,12.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Snowflake:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(10.f,4.f,12.f,5.f);
path.AddLine(12.f,5.f,14.f,4.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,2.f,12.f,8.5f);
path.AddLine(12.f,8.5f,15.f,10.22f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(17.928f,6.268f,18.062f,8.5f);
path.AddLine(18.062f,8.5f,19.928f,9.732f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(20.66f,7.f,15.031f,10.25f);
path.AddLine(15.031f,10.25f,15.041f,13.708f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(19.928f,14.268f,18.062f,15.5f);
path.AddLine(18.062f,15.5f,17.928f,17.732f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(20.66f,17.f,15.031f,13.75f);
path.AddLine(15.031f,13.75f,12.041f,15.488f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(14.f,20.f,12.f,19.f);
path.AddLine(12.f,19.f,10.f,20.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,22.f,12.f,15.5f);
path.AddLine(12.f,15.5f,9.f,13.78f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.072f,17.732f,5.938f,15.5f);
path.AddLine(5.938f,15.5f,4.072f,14.268f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.34f,17.f,8.969f,13.75f);
path.AddLine(8.969f,13.75f,8.959f,10.292f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.072f,9.732f,5.938f,8.5f);
path.AddLine(5.938f,8.5f,6.072f,6.268f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.34f,7.f,8.969f,10.25f);
path.AddLine(8.969f,10.25f,11.959f,8.512f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ArrowUpRight:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(17.f,7.f,7.f,17.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(8.f,7.f,17.f,7.f);
path.AddLine(17.f,7.f,17.f,16.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ListMusic:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(11.f,17.f,11.f,18.65685f,12.34315f,20.f,14.f,20.f);
path.AddBezier(14.f,20.f,15.65685f,20.f,17.f,18.65685f,17.f,17.f);
path.AddBezier(17.f,17.f,17.f,15.34315f,15.65685f,14.f,14.f,14.f);
path.AddBezier(14.f,14.f,12.34315f,14.f,11.f,15.34315f,11.f,17.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(17.f,17.f,17.f,4.f);
path.AddLine(17.f,4.f,21.f,4.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(13.f,5.f,3.f,5.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,9.f,13.f,9.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,13.f,3.f,13.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Piano:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(3.f,7.f,3.f,5.89543f,3.89543f,5.f,5.f,5.f);
path.AddLine(5.f,5.f,19.f,5.f);
path.AddBezier(19.f,5.f,20.10457f,5.f,21.f,5.89543f,21.f,7.f);
path.AddLine(21.f,7.f,21.f,17.f);
path.AddBezier(21.f,17.f,21.f,18.10457f,20.10457f,19.f,19.f,19.f);
path.AddLine(19.f,19.f,5.f,19.f);
path.AddBezier(5.f,19.f,3.89543f,19.f,3.f,18.10457f,3.f,17.f);
path.AddLine(3.f,17.f,3.f,7.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,19.f,9.f,13.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(8.f,5.f,8.f,13.f);
path.AddLine(8.f,13.f,10.f,13.f);
path.AddLine(10.f,13.f,10.f,5.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(15.f,19.f,15.f,13.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(14.f,5.f,14.f,13.f);
path.AddLine(14.f,13.f,16.f,13.f);
path.AddLine(16.f,13.f,16.f,5.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Grid3x3:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(4.f,5.f,4.f,4.44772f,4.44772f,4.f,5.f,4.f);
path.AddLine(5.f,4.f,9.f,4.f);
path.AddBezier(9.f,4.f,9.55228f,4.f,10.f,4.44772f,10.f,5.f);
path.AddLine(10.f,5.f,10.f,9.f);
path.AddBezier(10.f,9.f,10.f,9.55228f,9.55228f,10.f,9.f,10.f);
path.AddLine(9.f,10.f,5.f,10.f);
path.AddBezier(5.f,10.f,4.44772f,10.f,4.f,9.55228f,4.f,9.f);
path.AddLine(4.f,9.f,4.f,5.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(14.f,5.f,14.f,4.44772f,14.44772f,4.f,15.f,4.f);
path.AddLine(15.f,4.f,19.f,4.f);
path.AddBezier(19.f,4.f,19.55228f,4.f,20.f,4.44772f,20.f,5.f);
path.AddLine(20.f,5.f,20.f,9.f);
path.AddBezier(20.f,9.f,20.f,9.55228f,19.55228f,10.f,19.f,10.f);
path.AddLine(19.f,10.f,15.f,10.f);
path.AddBezier(15.f,10.f,14.44772f,10.f,14.f,9.55228f,14.f,9.f);
path.AddLine(14.f,9.f,14.f,5.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(4.f,15.f,4.f,14.44772f,4.44772f,14.f,5.f,14.f);
path.AddLine(5.f,14.f,9.f,14.f);
path.AddBezier(9.f,14.f,9.55228f,14.f,10.f,14.44772f,10.f,15.f);
path.AddLine(10.f,15.f,10.f,19.f);
path.AddBezier(10.f,19.f,10.f,19.55228f,9.55228f,20.f,9.f,20.f);
path.AddLine(9.f,20.f,5.f,20.f);
path.AddBezier(5.f,20.f,4.44772f,20.f,4.f,19.55228f,4.f,19.f);
path.AddLine(4.f,19.f,4.f,15.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(14.f,15.f,14.f,14.44772f,14.44772f,14.f,15.f,14.f);
path.AddLine(15.f,14.f,19.f,14.f);
path.AddBezier(19.f,14.f,19.55228f,14.f,20.f,14.44772f,20.f,15.f);
path.AddLine(20.f,15.f,20.f,19.f);
path.AddBezier(20.f,19.f,20.f,19.55228f,19.55228f,20.f,19.f,20.f);
path.AddLine(19.f,20.f,15.f,20.f);
path.AddBezier(15.f,20.f,14.44772f,20.f,14.f,19.55228f,14.f,19.f);
path.AddLine(14.f,19.f,14.f,15.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Waypoints:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(3.f,19.f,3.f,20.10457f,3.89543f,21.f,5.f,21.f);
path.AddBezier(5.f,21.f,6.10457f,21.f,7.f,20.10457f,7.f,19.f);
path.AddBezier(7.f,19.f,7.f,17.89543f,6.10457f,17.f,5.f,17.f);
path.AddBezier(5.f,17.f,3.89543f,17.f,3.f,17.89543f,3.f,19.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(19.f,7.f,20.10457f,7.f,21.f,6.10457f,21.f,5.f);
path.AddBezier(21.f,5.f,21.f,3.89543f,20.10457f,3.f,19.f,3.f);
path.AddBezier(19.f,3.f,17.89543f,3.f,17.f,3.89543f,17.f,5.f);
path.AddBezier(17.f,5.f,17.f,6.10457f,17.89543f,7.f,19.f,7.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(11.f,19.f,16.5f,19.f);
path.AddBezier(16.5f,19.f,18.433f,19.f,20.f,17.433f,20.f,15.5f);
path.AddBezier(20.f,15.5f,20.f,13.567f,18.433f,12.f,16.5f,12.f);
path.AddLine(16.5f,12.f,8.5f,12.f);
path.AddBezier(8.5f,12.f,6.567f,12.f,5.f,10.433f,5.f,8.5f);
path.AddBezier(5.f,8.5f,5.f,6.567f,6.567f,5.f,8.5f,5.f);
path.AddLine(8.5f,5.f,13.f,5.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Settings2:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(12.f,6.f,12.f,7.10457f,12.89543f,8.f,14.f,8.f);
path.AddBezier(14.f,8.f,15.10457f,8.f,16.f,7.10457f,16.f,6.f);
path.AddBezier(16.f,6.f,16.f,4.89543f,15.10457f,4.f,14.f,4.f);
path.AddBezier(14.f,4.f,12.89543f,4.f,12.f,4.89543f,12.f,6.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,6.f,12.f,6.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(16.f,6.f,20.f,6.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(6.f,12.f,6.f,13.10457f,6.89543f,14.f,8.f,14.f);
path.AddBezier(8.f,14.f,9.10457f,14.f,10.f,13.10457f,10.f,12.f);
path.AddBezier(10.f,12.f,10.f,10.89543f,9.10457f,10.f,8.f,10.f);
path.AddBezier(8.f,10.f,6.89543f,10.f,6.f,10.89543f,6.f,12.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,12.f,6.f,12.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(10.f,12.f,20.f,12.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(15.f,18.f,15.f,19.10457f,15.89543f,20.f,17.f,20.f);
path.AddBezier(17.f,20.f,18.10457f,20.f,19.f,19.10457f,19.f,18.f);
path.AddBezier(19.f,18.f,19.f,16.89543f,18.10457f,16.f,17.f,16.f);
path.AddBezier(17.f,16.f,15.89543f,16.f,15.f,16.89543f,15.f,18.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,18.f,15.f,18.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(19.f,18.f,20.f,18.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Ellipsis:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(4.f,12.f,4.f,12.55228f,4.44772f,13.f,5.f,13.f);
path.AddBezier(5.f,13.f,5.55228f,13.f,6.f,12.55228f,6.f,12.f);
path.AddBezier(6.f,12.f,6.f,11.44772f,5.55228f,11.f,5.f,11.f);
path.AddBezier(5.f,11.f,4.44772f,11.f,4.f,11.44772f,4.f,12.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(11.f,12.f,11.f,12.55228f,11.44772f,13.f,12.f,13.f);
path.AddBezier(12.f,13.f,12.55228f,13.f,13.f,12.55228f,13.f,12.f);
path.AddBezier(13.f,12.f,13.f,11.44772f,12.55228f,11.f,12.f,11.f);
path.AddBezier(12.f,11.f,11.44772f,11.f,11.f,11.44772f,11.f,12.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(18.f,12.f,18.f,12.55228f,18.44772f,13.f,19.f,13.f);
path.AddBezier(19.f,13.f,19.55228f,13.f,20.f,12.55228f,20.f,12.f);
path.AddBezier(20.f,12.f,20.f,11.44772f,19.55228f,11.f,19.f,11.f);
path.AddBezier(19.f,11.f,18.44772f,11.f,18.f,11.44772f,18.f,12.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::GripVertical:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(8.f,5.f,8.f,5.55228f,8.44772f,6.f,9.f,6.f);
path.AddBezier(9.f,6.f,9.55228f,6.f,10.f,5.55228f,10.f,5.f);
path.AddBezier(10.f,5.f,10.f,4.44772f,9.55228f,4.f,9.f,4.f);
path.AddBezier(9.f,4.f,8.44772f,4.f,8.f,4.44772f,8.f,5.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(8.f,12.f,8.f,12.55228f,8.44772f,13.f,9.f,13.f);
path.AddBezier(9.f,13.f,9.55228f,13.f,10.f,12.55228f,10.f,12.f);
path.AddBezier(10.f,12.f,10.f,11.44772f,9.55228f,11.f,9.f,11.f);
path.AddBezier(9.f,11.f,8.44772f,11.f,8.f,11.44772f,8.f,12.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(8.f,19.f,8.f,19.55228f,8.44772f,20.f,9.f,20.f);
path.AddBezier(9.f,20.f,9.55228f,20.f,10.f,19.55228f,10.f,19.f);
path.AddBezier(10.f,19.f,10.f,18.44772f,9.55228f,18.f,9.f,18.f);
path.AddBezier(9.f,18.f,8.44772f,18.f,8.f,18.44772f,8.f,19.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(14.f,5.f,14.f,5.55228f,14.44772f,6.f,15.f,6.f);
path.AddBezier(15.f,6.f,15.55228f,6.f,16.f,5.55228f,16.f,5.f);
path.AddBezier(16.f,5.f,16.f,4.44772f,15.55228f,4.f,15.f,4.f);
path.AddBezier(15.f,4.f,14.44772f,4.f,14.f,4.44772f,14.f,5.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(14.f,12.f,14.f,12.55228f,14.44772f,13.f,15.f,13.f);
path.AddBezier(15.f,13.f,15.55228f,13.f,16.f,12.55228f,16.f,12.f);
path.AddBezier(16.f,12.f,16.f,11.44772f,15.55228f,11.f,15.f,11.f);
path.AddBezier(15.f,11.f,14.44772f,11.f,14.f,11.44772f,14.f,12.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(14.f,19.f,14.f,19.55228f,14.44772f,20.f,15.f,20.f);
path.AddBezier(15.f,20.f,15.55228f,20.f,16.f,19.55228f,16.f,19.f);
path.AddBezier(16.f,19.f,16.f,18.44772f,15.55228f,18.f,15.f,18.f);
path.AddBezier(15.f,18.f,14.44772f,18.f,14.f,18.44772f,14.f,19.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::AudioLines:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(21.f,12.f,19.f,12.f);
path.AddBezier(19.f,12.f,18.106f,12.f,17.338f,11.143f,17.239f,10.f);
path.AddBezier(17.239f,10.f,16.943f,6.55f,16.49f,4.f,14.49f,4.f);
path.AddBezier(14.49f,4.f,12.49f,4.f,11.99f,7.582f,11.99f,12.f);
path.AddBezier(11.99f,12.f,11.99f,16.418f,11.49f,20.f,9.49f,20.f);
path.AddBezier(9.49f,20.f,7.49f,20.f,7.038f,17.453f,6.741f,14.f);
path.AddBezier(6.741f,14.f,6.641f,12.853f,5.874f,12.f,4.978f,12.f);
path.AddLine(4.978f,12.f,2.978f,12.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::SlidersHorizontal:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(4.f,10.f,4.f,11.10457f,4.89543f,12.f,6.f,12.f);
path.AddBezier(6.f,12.f,7.10457f,12.f,8.f,11.10457f,8.f,10.f);
path.AddBezier(8.f,10.f,8.f,8.89543f,7.10457f,8.f,6.f,8.f);
path.AddBezier(6.f,8.f,4.89543f,8.f,4.f,8.89543f,4.f,10.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,4.f,6.f,8.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,12.f,6.f,20.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(10.f,16.f,10.f,17.10457f,10.89543f,18.f,12.f,18.f);
path.AddBezier(12.f,18.f,13.10457f,18.f,14.f,17.10457f,14.f,16.f);
path.AddBezier(14.f,16.f,14.f,14.89543f,13.10457f,14.f,12.f,14.f);
path.AddBezier(12.f,14.f,10.89543f,14.f,10.f,14.89543f,10.f,16.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,4.f,12.f,14.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,18.f,12.f,20.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(16.f,7.f,16.f,8.10457f,16.89543f,9.f,18.f,9.f);
path.AddBezier(18.f,9.f,19.10457f,9.f,20.f,8.10457f,20.f,7.f);
path.AddBezier(20.f,7.f,20.f,5.89543f,19.10457f,5.f,18.f,5.f);
path.AddBezier(18.f,5.f,16.89543f,5.f,16.f,5.89543f,16.f,7.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(18.f,4.f,18.f,5.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(18.f,9.f,18.f,20.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Trash2:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,7.f,20.f,7.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(10.f,11.f,10.f,17.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(14.f,11.f,14.f,17.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.f,7.f,6.f,19.f);
path.AddBezier(6.f,19.f,6.f,20.10457f,6.89543f,21.f,8.f,21.f);
path.AddLine(8.f,21.f,16.f,21.f);
path.AddBezier(16.f,21.f,17.10457f,21.f,18.f,20.10457f,18.f,19.f);
path.AddLine(18.f,19.f,19.f,7.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,7.f,9.f,4.f);
path.AddBezier(9.f,4.f,9.f,3.44772f,9.44772f,3.f,10.f,3.f);
path.AddLine(10.f,3.f,14.f,3.f);
path.AddBezier(14.f,3.f,14.55228f,3.f,15.f,3.44772f,15.f,4.f);
path.AddLine(15.f,4.f,15.f,7.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::RefreshCw:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(20.f,11.f,19.49728f,7.38254f,16.63587f,4.54893f,13.01367f,4.08155f);
path.AddBezier(13.01367f,4.08155f,9.39147f,3.61417f,5.90451f,5.62863f,4.5f,9.f);
path.StartFigure();
path.AddLine(4.f,5.f,4.f,9.f);
path.AddLine(4.f,9.f,8.f,9.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(4.f,13.f,4.50272f,16.61746f,7.36413f,19.45107f,10.98633f,19.91845f);
path.AddBezier(10.98633f,19.91845f,14.60853f,20.38583f,18.09549f,18.37137f,19.5f,15.f);
path.StartFigure();
path.AddLine(20.f,19.f,20.f,15.f);
path.AddLine(20.f,15.f,16.f,15.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Search:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(3.f,10.f,3.f,13.86599f,6.13401f,17.f,10.f,17.f);
path.AddBezier(10.f,17.f,13.86599f,17.f,17.f,13.86599f,17.f,10.f);
path.AddBezier(17.f,10.f,17.f,6.13401f,13.86599f,3.f,10.f,3.f);
path.AddBezier(10.f,3.f,6.13401f,3.f,3.f,6.13401f,3.f,10.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(21.f,21.f,15.f,15.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Eye:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(10.f,12.f,10.f,13.10457f,10.89543f,14.f,12.f,14.f);
path.AddBezier(12.f,14.f,13.10457f,14.f,14.f,13.10457f,14.f,12.f);
path.AddBezier(14.f,12.f,14.f,10.89543f,13.10457f,10.f,12.f,10.f);
path.AddBezier(12.f,10.f,10.89543f,10.f,10.f,10.89543f,10.f,12.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(21.f,12.f,18.6f,16.f,15.6f,18.f,12.f,18.f);
path.AddBezier(12.f,18.f,8.4f,18.f,5.4f,16.f,3.f,12.f);
path.AddBezier(3.f,12.f,5.4f,8.f,8.4f,6.f,12.f,6.f);
path.AddBezier(12.f,6.f,15.6f,6.f,18.6f,8.f,21.f,12.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::EyeOff:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(10.585f,10.587f,9.80407f,11.36821f,9.80429f,12.63457f,10.5855f,13.4155f);
path.AddBezier(10.5855f,13.4155f,11.36671f,14.19643f,12.63307f,14.19621f,13.414f,13.415f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(16.681f,16.673f,15.27824f,17.55065f,13.65466f,18.01091f,12.f,18.f);
path.AddBezier(12.f,18.f,8.4f,18.f,5.4f,16.f,3.f,12.f);
path.AddBezier(3.f,12.f,4.272f,9.88f,5.712f,8.322f,7.32f,7.326f);
path.StartFigure();
path.AddBezier(10.18f,6.18f,10.77904f,6.05873f,11.38881f,5.99842f,12.f,6.f);
path.AddBezier(12.f,6.f,15.6f,6.f,18.6f,8.f,21.f,12.f);
path.AddBezier(21.f,12.f,20.334f,13.11f,19.621f,14.067f,18.862f,14.87f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,3.f,21.f,21.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Ghost:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(5.f,11.f,5.f,7.13401f,8.13401f,4.f,12.f,4.f);
path.AddBezier(12.f,4.f,15.86599f,4.f,19.f,7.13401f,19.f,11.f);
path.AddLine(19.f,11.f,19.f,18.f);
path.AddBezier(19.f,18.f,19.09706f,18.77468f,18.67797f,19.52219f,17.96643f,19.84353f);
path.AddBezier(17.96643f,19.84353f,17.25489f,20.16487f,16.417f,19.98503f,15.9f,19.4f);
path.AddBezier(15.9f,19.4f,15.58729f,18.99993f,15.10779f,18.76612f,14.6f,18.76612f);
path.AddBezier(14.6f,18.76612f,14.09221f,18.76612f,13.61271f,18.99993f,13.3f,19.4f);
path.AddBezier(13.3f,19.4f,12.98729f,19.80007f,12.50779f,20.03388f,12.f,20.03388f);
path.AddBezier(12.f,20.03388f,11.49221f,20.03388f,11.01271f,19.80007f,10.7f,19.4f);
path.AddBezier(10.7f,19.4f,10.38729f,18.99993f,9.90779f,18.76612f,9.4f,18.76612f);
path.AddBezier(9.4f,18.76612f,8.89221f,18.76612f,8.41271f,18.99993f,8.1f,19.4f);
path.AddBezier(8.1f,19.4f,7.583f,19.98503f,6.74511f,20.16487f,6.03357f,19.84353f);
path.AddBezier(6.03357f,19.84353f,5.32203f,19.52219f,4.90294f,18.77468f,5.f,18.f);
path.AddLine(5.f,18.f,5.f,11.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(10.f,10.f,10.01f,10.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(14.f,10.f,14.01f,10.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(10.f,14.f,11.20199f,14.83696f,12.79801f,14.83696f,14.f,14.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Music2:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(3.f,17.f,3.f,18.65685f,4.34315f,20.f,6.f,20.f);
path.AddBezier(6.f,20.f,7.65685f,20.f,9.f,18.65685f,9.f,17.f);
path.AddBezier(9.f,17.f,9.f,15.34315f,7.65685f,14.f,6.f,14.f);
path.AddBezier(6.f,14.f,4.34315f,14.f,3.f,15.34315f,3.f,17.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(13.f,17.f,13.f,18.65685f,14.34315f,20.f,16.f,20.f);
path.AddBezier(16.f,20.f,17.65685f,20.f,19.f,18.65685f,19.f,17.f);
path.AddBezier(19.f,17.f,19.f,15.34315f,17.65685f,14.f,16.f,14.f);
path.AddBezier(16.f,14.f,14.34315f,14.f,13.f,15.34315f,13.f,17.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,17.f,9.f,4.f);
path.AddLine(9.f,4.f,19.f,4.f);
path.AddLine(19.f,4.f,19.f,17.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,8.f,19.f,8.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Stamp:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(21.f,17.85f,3.f,17.85f);
path.AddBezier(3.f,17.85f,3.f,13.8f,4.421f,13.8f,6.79f,13.8f);
path.AddBezier(6.79f,13.8f,12.f,13.8f,8.f,9.21f,8.f,7.f);
path.AddBezier(8.f,7.f,8.f,4.79086f,9.79086f,3.f,12.f,3.f);
path.AddBezier(12.f,3.f,14.20914f,3.f,16.f,4.79086f,16.f,7.f);
path.AddBezier(16.f,7.f,16.f,9.21f,12.f,13.8f,17.21f,13.8f);
path.AddBezier(17.21f,13.8f,19.579f,13.8f,21.f,13.8f,21.f,17.85f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.f,21.f,19.f,21.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Library:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(5.f,5.f,5.f,4.44772f,5.44772f,4.f,6.f,4.f);
path.AddLine(6.f,4.f,8.f,4.f);
path.AddBezier(8.f,4.f,8.55228f,4.f,9.f,4.44772f,9.f,5.f);
path.AddLine(9.f,5.f,9.f,19.f);
path.AddBezier(9.f,19.f,9.f,19.55228f,8.55228f,20.f,8.f,20.f);
path.AddLine(8.f,20.f,6.f,20.f);
path.AddBezier(6.f,20.f,5.44772f,20.f,5.f,19.55228f,5.f,19.f);
path.AddLine(5.f,19.f,5.f,5.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(9.f,5.f,9.f,4.44772f,9.44772f,4.f,10.f,4.f);
path.AddLine(10.f,4.f,12.f,4.f);
path.AddBezier(12.f,4.f,12.55228f,4.f,13.f,4.44772f,13.f,5.f);
path.AddLine(13.f,5.f,13.f,19.f);
path.AddBezier(13.f,19.f,13.f,19.55228f,12.55228f,20.f,12.f,20.f);
path.AddLine(12.f,20.f,10.f,20.f);
path.AddBezier(10.f,20.f,9.44772f,20.f,9.f,19.55228f,9.f,19.f);
path.AddLine(9.f,19.f,9.f,5.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.f,8.f,9.f,8.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,16.f,13.f,16.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(13.803f,4.56f,15.987f,4.03f);
path.AddBezier(15.987f,4.03f,16.549f,3.895f,17.12f,4.22f,17.269f,4.762f);
path.AddLine(17.269f,4.762f,20.964f,18.18f);
path.AddBezier(20.964f,18.18f,21.09909f,18.68908f,20.82436f,19.2173f,20.33f,19.399f);
path.AddLine(20.33f,19.399f,20.197f,19.44f);
path.AddLine(20.197f,19.44f,18.013f,19.97f);
path.AddBezier(18.013f,19.97f,17.451f,20.105f,16.88f,19.78f,16.731f,19.238f);
path.AddLine(16.731f,19.238f,13.036f,5.82f);
path.AddBezier(13.036f,5.82f,12.90091f,5.31092f,13.17564f,4.7827f,13.67f,4.601f);
path.AddLine(13.67f,4.601f,13.803f,4.56f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(14.f,9.f,18.f,8.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(16.f,16.f,19.923f,15.02f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Plug:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.785f,6.f,18.f,14.215f);
path.AddLine(18.f,14.215f,15.946f,16.269f);
path.AddBezier(15.946f,16.269f,14.48849f,17.78484f,12.32565f,18.3948f,10.2909f,17.86383f);
path.AddBezier(10.2909f,17.86383f,8.25616f,17.33285f,6.66715f,15.74384f,6.13617f,13.7091f);
path.AddBezier(6.13617f,13.7091f,5.6052f,11.67435f,6.21516f,9.51151f,7.731f,8.054f);
path.AddLine(7.731f,8.054f,9.785f,6.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,20.f,7.5f,16.5f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(15.f,4.f,11.5f,7.5f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(20.f,9.f,16.5f,12.5f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Settings:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(10.325f,4.317f,10.751f,2.561f,13.249f,2.561f,13.675f,4.317f);
path.AddBezier(13.675f,4.317f,13.80464f,4.85206f,14.18203f,5.29302f,14.69065f,5.50375f);
path.AddBezier(14.69065f,5.50375f,15.19927f,5.71447f,15.77794f,5.6696f,16.248f,5.383f);
path.AddBezier(16.248f,5.383f,17.791f,4.443f,19.558f,6.209f,18.618f,7.753f);
path.AddBezier(18.618f,7.753f,18.33181f,8.22285f,18.28705f,8.80108f,18.49753f,9.30938f);
path.AddBezier(18.49753f,9.30938f,18.708f,9.81768f,19.14843f,10.195f,19.683f,10.325f);
path.AddBezier(19.683f,10.325f,21.439f,10.751f,21.439f,13.249f,19.683f,13.675f);
path.AddBezier(19.683f,13.675f,19.14794f,13.80464f,18.70698f,14.18203f,18.49625f,14.69065f);
path.AddBezier(18.49625f,14.69065f,18.28553f,15.19927f,18.3304f,15.77794f,18.617f,16.248f);
path.AddBezier(18.617f,16.248f,19.557f,17.791f,17.791f,19.558f,16.247f,18.618f);
path.AddBezier(16.247f,18.618f,15.77715f,18.33181f,15.19892f,18.28705f,14.69062f,18.49753f);
path.AddBezier(14.69062f,18.49753f,14.18232f,18.708f,13.805f,19.14843f,13.675f,19.683f);
path.AddBezier(13.675f,19.683f,13.249f,21.439f,10.751f,21.439f,10.325f,19.683f);
path.AddBezier(10.325f,19.683f,10.19536f,19.14794f,9.81797f,18.70698f,9.30935f,18.49625f);
path.AddBezier(9.30935f,18.49625f,8.80073f,18.28553f,8.22206f,18.3304f,7.752f,18.617f);
path.AddBezier(7.752f,18.617f,6.209f,19.557f,4.442f,17.791f,5.382f,16.247f);
path.AddBezier(5.382f,16.247f,5.66819f,15.77715f,5.71295f,15.19892f,5.50247f,14.69062f);
path.AddBezier(5.50247f,14.69062f,5.292f,14.18232f,4.85157f,13.805f,4.317f,13.675f);
path.AddBezier(4.317f,13.675f,2.561f,13.249f,2.561f,10.751f,4.317f,10.325f);
path.AddBezier(4.317f,10.325f,4.85206f,10.19536f,5.29302f,9.81797f,5.50375f,9.30935f);
path.AddBezier(5.50375f,9.30935f,5.71447f,8.80073f,5.6696f,8.22206f,5.383f,7.752f);
path.AddBezier(5.383f,7.752f,4.443f,6.209f,6.209f,4.442f,7.753f,5.382f);
path.AddBezier(7.753f,5.382f,8.753f,5.99f,10.049f,5.452f,10.325f,4.317f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(9.f,12.f,9.f,13.65685f,10.34315f,15.f,12.f,15.f);
path.AddBezier(12.f,15.f,13.65685f,15.f,15.f,13.65685f,15.f,12.f);
path.AddBezier(15.f,12.f,15.f,10.34315f,13.65685f,9.f,12.f,9.f);
path.AddBezier(12.f,9.f,10.34315f,9.f,9.f,10.34315f,9.f,12.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Upload:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,17.f,4.f,19.f);
path.AddBezier(4.f,19.f,4.f,20.10457f,4.89543f,21.f,6.f,21.f);
path.AddLine(6.f,21.f,18.f,21.f);
path.AddBezier(18.f,21.f,19.10457f,21.f,20.f,20.10457f,20.f,19.f);
path.AddLine(20.f,19.f,20.f,17.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(7.f,9.f,12.f,4.f);
path.AddLine(12.f,4.f,17.f,9.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,4.f,12.f,16.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Download:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,17.f,4.f,19.f);
path.AddBezier(4.f,19.f,4.f,20.10457f,4.89543f,21.f,6.f,21.f);
path.AddLine(6.f,21.f,18.f,21.f);
path.AddBezier(18.f,21.f,19.10457f,21.f,20.f,20.10457f,20.f,19.f);
path.AddLine(20.f,19.f,20.f,17.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(7.f,11.f,12.f,16.f);
path.AddLine(12.f,16.f,17.f,11.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,4.f,12.f,16.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Eraser:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(19.f,20.f,8.5f,20.f);
path.AddLine(8.5f,20.f,4.29f,15.7f);
path.AddBezier(4.29f,15.7f,3.90228f,15.30996f,3.90228f,14.68004f,4.29f,14.29f);
path.AddLine(4.29f,14.29f,14.29f,4.29f);
path.AddBezier(14.29f,4.29f,14.68004f,3.90228f,15.30996f,3.90228f,15.7f,4.29f);
path.AddLine(15.7f,4.29f,20.7f,9.29f);
path.AddBezier(20.7f,9.29f,21.08772f,9.68004f,21.08772f,10.30996f,20.7f,10.7f);
path.AddLine(20.7f,10.7f,11.5f,20.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(18.f,13.3f,11.7f,7.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Spline:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(17.f,4.f,17.f,3.44772f,17.44772f,3.f,18.f,3.f);
path.AddLine(18.f,3.f,20.f,3.f);
path.AddBezier(20.f,3.f,20.55228f,3.f,21.f,3.44772f,21.f,4.f);
path.AddLine(21.f,4.f,21.f,6.f);
path.AddBezier(21.f,6.f,21.f,6.55228f,20.55228f,7.f,20.f,7.f);
path.AddLine(20.f,7.f,18.f,7.f);
path.AddBezier(18.f,7.f,17.44772f,7.f,17.f,6.55228f,17.f,6.f);
path.AddLine(17.f,6.f,17.f,4.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(3.f,18.f,3.f,17.44772f,3.44772f,17.f,4.f,17.f);
path.AddLine(4.f,17.f,6.f,17.f);
path.AddBezier(6.f,17.f,6.55228f,17.f,7.f,17.44772f,7.f,18.f);
path.AddLine(7.f,18.f,7.f,20.f);
path.AddBezier(7.f,20.f,7.f,20.55228f,6.55228f,21.f,6.f,21.f);
path.AddLine(6.f,21.f,4.f,21.f);
path.AddBezier(4.f,21.f,3.44772f,21.f,3.f,20.55228f,3.f,20.f);
path.AddLine(3.f,20.f,3.f,18.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(17.f,5.f,10.373f,5.f,5.f,10.373f,5.f,17.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::PenLine:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(3.f,15.f,3.f,14.44772f,3.44772f,14.f,4.f,14.f);
path.AddLine(4.f,14.f,6.f,14.f);
path.AddBezier(6.f,14.f,6.55228f,14.f,7.f,14.44772f,7.f,15.f);
path.AddLine(7.f,15.f,7.f,17.f);
path.AddBezier(7.f,17.f,7.f,17.55228f,6.55228f,18.f,6.f,18.f);
path.AddLine(6.f,18.f,4.f,18.f);
path.AddBezier(4.f,18.f,3.44772f,18.f,3.f,17.55228f,3.f,17.f);
path.AddLine(3.f,17.f,3.f,15.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(17.f,15.f,17.f,14.44772f,17.44772f,14.f,18.f,14.f);
path.AddLine(18.f,14.f,20.f,14.f);
path.AddBezier(20.f,14.f,20.55228f,14.f,21.f,14.44772f,21.f,15.f);
path.AddLine(21.f,15.f,21.f,17.f);
path.AddBezier(21.f,17.f,21.f,17.55228f,20.55228f,18.f,20.f,18.f);
path.AddLine(20.f,18.f,18.f,18.f);
path.AddBezier(18.f,18.f,17.44772f,18.f,17.f,17.55228f,17.f,17.f);
path.AddLine(17.f,17.f,17.f,15.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(10.f,7.f,10.f,6.44772f,10.44772f,6.f,11.f,6.f);
path.AddLine(11.f,6.f,13.f,6.f);
path.AddBezier(13.f,6.f,13.55228f,6.f,14.f,6.44772f,14.f,7.f);
path.AddLine(14.f,7.f,14.f,9.f);
path.AddBezier(14.f,9.f,14.f,9.55228f,13.55228f,10.f,13.f,10.f);
path.AddLine(13.f,10.f,11.f,10.f);
path.AddBezier(11.f,10.f,10.44772f,10.f,10.f,9.55228f,10.f,9.f);
path.AddLine(10.f,9.f,10.f,7.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(10.f,8.5f,7.26168f,8.95591f,5.19364f,11.23075f,5.f,14.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(14.f,8.5f,16.73832f,8.95591f,18.80636f,11.23075f,19.f,14.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(10.f,8.f,4.f,8.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(20.f,8.f,14.f,8.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(2.f,8.f,2.f,8.55228f,2.44772f,9.f,3.f,9.f);
path.AddBezier(3.f,9.f,3.55228f,9.f,4.f,8.55228f,4.f,8.f);
path.AddBezier(4.f,8.f,4.f,7.44772f,3.55228f,7.f,3.f,7.f);
path.AddBezier(3.f,7.f,2.44772f,7.f,2.f,7.44772f,2.f,8.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(20.f,8.f,20.f,8.55228f,20.44772f,9.f,21.f,9.f);
path.AddBezier(21.f,9.f,21.55228f,9.f,22.f,8.55228f,22.f,8.f);
path.AddBezier(22.f,8.f,22.f,7.44772f,21.55228f,7.f,21.f,7.f);
path.AddBezier(21.f,7.f,20.44772f,7.f,20.f,7.44772f,20.f,8.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::MousePointer2:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(7.904f,17.563f,8.01291f,18.05228f,8.41447f,18.42232f,8.91101f,18.49097f);
path.AddBezier(8.91101f,18.49097f,9.40754f,18.55961f,9.89443f,18.31239f,10.132f,17.871f);
path.AddLine(10.132f,17.871f,12.222f,14.778f);
path.AddLine(12.222f,14.778f,17.129f,19.685f);
path.AddBezier(17.129f,19.685f,17.3291f,19.88511f,17.60051f,19.99753f,17.8835f,19.99753f);
path.AddBezier(17.8835f,19.99753f,18.16649f,19.99753f,18.4379f,19.88511f,18.638f,19.685f);
path.AddLine(18.638f,19.685f,19.685f,18.638f);
path.AddBezier(19.685f,18.638f,19.88511f,18.4379f,19.99753f,18.16649f,19.99753f,17.8835f);
path.AddBezier(19.99753f,17.8835f,19.99753f,17.60051f,19.88511f,17.3291f,19.685f,17.129f);
path.AddLine(19.685f,17.129f,14.778f,12.222f);
path.AddLine(14.778f,12.222f,17.891f,10.132f);
path.AddBezier(17.891f,10.132f,18.33238f,9.89428f,18.57947f,9.40722f,18.5106f,8.91064f);
path.AddBezier(18.5106f,8.91064f,18.44173f,8.41406f,18.07142f,8.01263f,17.582f,7.904f);
path.AddLine(17.582f,7.904f,4.f,4.f);
path.AddLine(4.f,4.f,7.904f,17.563f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ListFilter:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,4.f,20.f,4.f);
path.AddLine(20.f,4.f,20.f,6.172f);
path.AddBezier(20.f,6.172f,19.99989f,6.70239f,19.7891f,7.21101f,19.414f,7.586f);
path.AddLine(19.414f,7.586f,15.f,12.f);
path.AddLine(15.f,12.f,15.f,19.f);
path.AddLine(15.f,19.f,9.f,21.f);
path.AddLine(9.f,21.f,9.f,12.5f);
path.AddLine(9.f,12.5f,4.52f,7.572f);
path.AddBezier(4.52f,7.572f,4.18545f,7.20393f,4.00005f,6.7244f,4.f,6.227f);
path.AddLine(4.f,6.227f,4.f,4.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ArrowUpToLine:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,10.f,12.f,20.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,10.f,16.f,14.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,10.f,8.f,14.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,4.f,20.f,4.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ArrowDownToLine:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,20.f,20.f,20.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,14.f,12.f,4.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,14.f,16.f,10.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,14.f,8.f,10.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Minimize2:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.f,9.f,9.f,9.f);
path.AddLine(9.f,9.f,9.f,5.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,3.f,9.f,9.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.f,15.f,9.f,15.f);
path.AddLine(9.f,15.f,9.f,19.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,21.f,9.f,15.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(19.f,9.f,15.f,9.f);
path.AddLine(15.f,9.f,15.f,5.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(15.f,9.f,21.f,3.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(19.f,15.f,15.f,15.f);
path.AddLine(15.f,15.f,15.f,19.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(15.f,15.f,21.f,21.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Moon:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(17.8f,19.817f,15.628f,20.955f);
path.AddBezier(15.628f,20.955f,15.49655f,21.02342f,15.33775f,21.01186f,15.21759f,20.92512f);
path.AddBezier(15.21759f,20.92512f,15.09743f,20.83839f,15.03646f,20.69131f,15.06f,20.545f);
path.AddLine(15.06f,20.545f,15.475f,18.134f);
path.AddLine(15.475f,18.134f,13.718f,16.427f);
path.AddBezier(13.718f,16.427f,13.611f,16.32356f,13.57239f,16.16813f,13.61856f,16.02665f);
path.AddBezier(13.61856f,16.02665f,13.66473f,15.88516f,13.78758f,15.78242f,13.935f,15.762f);
path.AddLine(13.935f,15.762f,16.363f,15.41f);
path.AddLine(16.363f,15.41f,17.449f,13.217f);
path.AddBezier(17.449f,13.217f,17.51525f,13.08377f,17.65121f,12.99954f,17.8f,12.99954f);
path.AddBezier(17.8f,12.99954f,17.94879f,12.99954f,18.08475f,13.08377f,18.151f,13.217f);
path.AddLine(18.151f,13.217f,19.237f,15.41f);
path.AddLine(19.237f,15.41f,21.665f,15.762f);
path.AddBezier(21.665f,15.762f,21.81196f,15.78314f,21.93417f,15.88589f,21.98023f,16.02704f);
path.AddBezier(21.98023f,16.02704f,22.02629f,16.16819f,21.98821f,16.32325f,21.882f,16.427f);
path.AddLine(21.882f,16.427f,20.125f,18.134f);
path.AddLine(20.125f,18.134f,20.539f,20.544f);
path.AddBezier(20.539f,20.544f,20.56435f,20.69062f,20.50406f,20.83888f,20.38359f,20.92621f);
path.AddBezier(20.38359f,20.92621f,20.26312f,21.01354f,20.10346f,21.0247f,19.972f,20.955f);
path.AddLine(19.972f,20.955f,17.8f,19.817f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.2f,19.817f,4.028f,20.955f);
path.AddBezier(4.028f,20.955f,3.89655f,21.02342f,3.73775f,21.01186f,3.61759f,20.92512f);
path.AddBezier(3.61759f,20.92512f,3.49743f,20.83839f,3.43646f,20.69131f,3.46f,20.545f);
path.AddLine(3.46f,20.545f,3.875f,18.134f);
path.AddLine(3.875f,18.134f,2.118f,16.427f);
path.AddBezier(2.118f,16.427f,2.011f,16.32356f,1.97239f,16.16813f,2.01856f,16.02665f);
path.AddBezier(2.01856f,16.02665f,2.06473f,15.88516f,2.18758f,15.78242f,2.335f,15.762f);
path.AddLine(2.335f,15.762f,4.763f,15.41f);
path.AddLine(4.763f,15.41f,5.849f,13.217f);
path.AddBezier(5.849f,13.217f,5.91525f,13.08377f,6.05121f,12.99954f,6.2f,12.99954f);
path.AddBezier(6.2f,12.99954f,6.34879f,12.99954f,6.48475f,13.08377f,6.551f,13.217f);
path.AddLine(6.551f,13.217f,7.637f,15.41f);
path.AddLine(7.637f,15.41f,10.065f,15.762f);
path.AddBezier(10.065f,15.762f,10.21196f,15.78314f,10.33417f,15.88589f,10.38023f,16.02704f);
path.AddBezier(10.38023f,16.02704f,10.42629f,16.16819f,10.38821f,16.32325f,10.282f,16.427f);
path.AddLine(10.282f,16.427f,8.525f,18.134f);
path.AddLine(8.525f,18.134f,8.939f,20.544f);
path.AddBezier(8.939f,20.544f,8.96435f,20.69062f,8.90406f,20.83888f,8.78359f,20.92621f);
path.AddBezier(8.78359f,20.92621f,8.66312f,21.01354f,8.50346f,21.0247f,8.372f,20.955f);
path.AddLine(8.372f,20.955f,6.2f,19.817f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,9.817f,9.828f,10.955f);
path.AddBezier(9.828f,10.955f,9.69655f,11.02342f,9.53775f,11.01186f,9.41759f,10.92512f);
path.AddBezier(9.41759f,10.92512f,9.29743f,10.83839f,9.23646f,10.69131f,9.26f,10.545f);
path.AddLine(9.26f,10.545f,9.675f,8.134f);
path.AddLine(9.675f,8.134f,7.918f,6.427f);
path.AddBezier(7.918f,6.427f,7.811f,6.32356f,7.77239f,6.16813f,7.81856f,6.02665f);
path.AddBezier(7.81856f,6.02665f,7.86473f,5.88516f,7.98758f,5.78242f,8.135f,5.762f);
path.AddLine(8.135f,5.762f,10.563f,5.41f);
path.AddLine(10.563f,5.41f,11.649f,3.217f);
path.AddBezier(11.649f,3.217f,11.71525f,3.08377f,11.85121f,2.99954f,12.f,2.99954f);
path.AddBezier(12.f,2.99954f,12.14879f,2.99954f,12.28475f,3.08377f,12.351f,3.217f);
path.AddLine(12.351f,3.217f,13.437f,5.41f);
path.AddLine(13.437f,5.41f,15.865f,5.762f);
path.AddBezier(15.865f,5.762f,16.01196f,5.78314f,16.13417f,5.88589f,16.18023f,6.02704f);
path.AddBezier(16.18023f,6.02704f,16.22629f,6.16819f,16.18821f,6.32325f,16.082f,6.427f);
path.AddLine(16.082f,6.427f,14.325f,8.134f);
path.AddLine(14.325f,8.134f,14.739f,10.544f);
path.AddBezier(14.739f,10.544f,14.76435f,10.69062f,14.70406f,10.83888f,14.58359f,10.92621f);
path.AddBezier(14.58359f,10.92621f,14.46312f,11.01354f,14.30346f,11.0247f,14.172f,10.955f);
path.AddLine(14.172f,10.955f,12.f,9.817f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::FolderPlus:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,19.f,5.f,19.f);
path.AddBezier(5.f,19.f,3.89543f,19.f,3.f,18.10457f,3.f,17.f);
path.AddLine(3.f,17.f,3.f,6.f);
path.AddBezier(3.f,6.f,3.f,4.89543f,3.89543f,4.f,5.f,4.f);
path.AddLine(5.f,4.f,9.f,4.f);
path.AddLine(9.f,4.f,12.f,7.f);
path.AddLine(12.f,7.f,19.f,7.f);
path.AddBezier(19.f,7.f,20.10457f,7.f,21.f,7.89543f,21.f,9.f);
path.AddLine(21.f,9.f,21.f,12.5f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(16.f,19.f,22.f,19.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(19.f,16.f,19.f,22.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::PlusCircle:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(3.f,12.f,3.f,16.97056f,7.02944f,21.f,12.f,21.f);
path.AddBezier(12.f,21.f,16.97056f,21.f,21.f,16.97056f,21.f,12.f);
path.AddBezier(21.f,12.f,21.f,7.02944f,16.97056f,3.f,12.f,3.f);
path.AddBezier(12.f,3.f,7.02944f,3.f,3.f,7.02944f,3.f,12.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,12.f,15.f,12.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,9.f,12.f,15.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Timer:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(3.f,12.f,3.f,16.97056f,7.02944f,21.f,12.f,21.f);
path.AddBezier(12.f,21.f,16.97056f,21.f,21.f,16.97056f,21.f,12.f);
path.AddBezier(21.f,12.f,21.f,7.02944f,16.97056f,3.f,12.f,3.f);
path.AddBezier(12.f,3.f,7.02944f,3.f,3.f,7.02944f,3.f,12.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,12.f,15.f,14.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,7.f,12.f,12.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Volume2:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(15.f,8.f,16.25903f,8.94427f,17.f,10.42621f,17.f,12.f);
path.AddBezier(17.f,12.f,17.f,13.57379f,16.25903f,15.05573f,15.f,16.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(17.7f,5.f,19.81438f,6.70868f,21.04315f,9.28151f,21.04315f,12.f);
path.AddBezier(21.04315f,12.f,21.04315f,14.71849f,19.81438f,17.29132f,17.7f,19.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,15.f,4.f,15.f);
path.AddBezier(4.f,15.f,3.44772f,15.f,3.f,14.55228f,3.f,14.f);
path.AddLine(3.f,14.f,3.f,10.f);
path.AddBezier(3.f,10.f,3.f,9.44772f,3.44772f,9.f,4.f,9.f);
path.AddLine(4.f,9.f,6.f,9.f);
path.AddLine(6.f,9.f,9.5f,4.5f);
path.AddBezier(9.5f,4.5f,9.6806f,4.14922f,10.08996f,3.98248f,10.46425f,4.10724f);
path.AddBezier(10.46425f,4.10724f,10.83855f,4.23201f,11.06599f,4.61102f,11.f,5.f);
path.AddLine(11.f,5.f,11.f,19.f);
path.AddBezier(11.f,19.f,11.06599f,19.38898f,10.83855f,19.76799f,10.46425f,19.89276f);
path.AddBezier(10.46425f,19.89276f,10.08996f,20.01752f,9.6806f,19.85078f,9.5f,19.5f);
path.AddLine(9.5f,19.5f,6.f,15.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Metronome:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(14.153f,8.188f,13.433f,4.952f);
path.AddBezier(13.433f,4.952f,13.17929f,3.81165f,12.16773f,3.00041f,10.9995f,3.00041f);
path.AddBezier(10.9995f,3.00041f,9.83127f,3.00041f,8.81971f,3.81165f,8.566f,4.952f);
path.AddLine(8.566f,4.952f,5.541f,18.566f);
path.AddBezier(5.541f,18.566f,5.40937f,19.15815f,5.5536f,19.77804f,5.93311f,20.25127f);
path.AddBezier(5.93311f,20.25127f,6.31262f,20.72449f,6.8864f,20.9999f,7.493f,21.f);
path.AddLine(7.493f,21.f,14.507f,21.f);
path.AddBezier(14.507f,21.f,15.1136f,20.9999f,15.68738f,20.72449f,16.06689f,20.25127f);
path.AddBezier(16.06689f,20.25127f,16.4464f,19.77804f,16.59063f,19.15815f,16.459f,18.566f);
path.AddLine(16.459f,18.566f,15.935f,16.209f);
path.StartFigure();
path.AddLine(11.f,18.f,20.f,5.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(19.f,5.f,19.f,5.55228f,19.44772f,6.f,20.f,6.f);
path.AddBezier(20.f,6.f,20.55228f,6.f,21.f,5.55228f,21.f,5.f);
path.AddBezier(21.f,5.f,21.f,4.44772f,20.55228f,4.f,20.f,4.f);
path.AddBezier(20.f,4.f,19.44772f,4.f,19.f,4.44772f,19.f,5.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Microphone:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(15.f,12.9f,17.16236f,13.34004f,19.35751f,12.31051f,20.40177f,10.36656f);
path.AddBezier(20.40177f,10.36656f,21.44603f,8.4226f,21.09245f,6.02394f,19.53169f,4.46398f);
path.AddBezier(19.53169f,4.46398f,17.97093f,2.90402f,15.57209f,2.55168f,13.62867f,3.59693f);
path.AddBezier(13.62867f,3.59693f,11.68525f,4.64219f,10.65685f,6.83786f,11.098f,9.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(15.f,12.9f,11.098f,9.001f);
path.AddLine(11.098f,9.001f,3.585f,17.585f);
path.AddBezier(3.585f,17.585f,2.80352f,18.36565f,2.80285f,19.63202f,3.5835f,20.4135f);
path.AddBezier(3.5835f,20.4135f,4.36415f,21.19498f,5.63052f,21.19565f,6.412f,20.415f);
path.AddLine(6.412f,20.415f,15.f,12.9f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::USB:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(7.f,8.f,17.f,8.f);
path.AddLine(17.f,8.f,17.f,16.f);
path.AddBezier(17.f,16.f,17.f,18.76142f,14.76142f,21.f,12.f,21.f);
path.AddBezier(12.f,21.f,9.23858f,21.f,7.f,18.76142f,7.f,16.f);
path.AddLine(7.f,16.f,7.f,8.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,8.f,9.f,3.f);
path.AddLine(9.f,3.f,15.f,3.f);
path.AddLine(15.f,3.f,15.f,8.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::CPU:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(5.f,6.f,5.f,5.44772f,5.44772f,5.f,6.f,5.f);
path.AddLine(6.f,5.f,18.f,5.f);
path.AddBezier(18.f,5.f,18.55228f,5.f,19.f,5.44772f,19.f,6.f);
path.AddLine(19.f,6.f,19.f,18.f);
path.AddBezier(19.f,18.f,19.f,18.55228f,18.55228f,19.f,18.f,19.f);
path.AddLine(18.f,19.f,6.f,19.f);
path.AddBezier(6.f,19.f,5.44772f,19.f,5.f,18.55228f,5.f,18.f);
path.AddLine(5.f,18.f,5.f,6.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,9.f,15.f,9.f);
path.AddLine(15.f,9.f,15.f,15.f);
path.AddLine(15.f,15.f,9.f,15.f);
path.AddLine(9.f,15.f,9.f,9.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,10.f,5.f,10.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,14.f,5.f,14.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(10.f,3.f,10.f,5.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(14.f,3.f,14.f,5.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(21.f,10.f,19.f,10.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(21.f,14.f,19.f,14.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(14.f,21.f,14.f,19.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(10.f,21.f,10.f,19.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Route:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(3.f,19.f,3.f,20.10457f,3.89543f,21.f,5.f,21.f);
path.AddBezier(5.f,21.f,6.10457f,21.f,7.f,20.10457f,7.f,19.f);
path.AddBezier(7.f,19.f,7.f,17.89543f,6.10457f,17.f,5.f,17.f);
path.AddBezier(5.f,17.f,3.89543f,17.f,3.f,17.89543f,3.f,19.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(7.f,19.f,10.f,19.f);
path.AddBezier(10.f,19.f,11.10457f,19.f,12.f,18.10457f,12.f,17.f);
path.AddLine(12.f,17.f,12.f,9.f);
path.AddBezier(12.f,9.f,12.f,7.89543f,12.89543f,7.f,14.f,7.f);
path.AddLine(14.f,7.f,21.f,7.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(18.f,4.f,21.f,7.f);
path.AddLine(21.f,7.f,18.f,10.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Sidechain:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,7.f,4.948f,7.f);
path.AddBezier(4.948f,7.f,6.861f,7.f,8.653f,7.933f,9.75f,9.5f);
path.AddBezier(9.75f,9.5f,10.84684f,11.06696f,12.63929f,12.00014f,14.552f,12.f);
path.AddLine(14.552f,12.f,21.f,12.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,17.f,4.95f,17.f);
path.AddBezier(4.95f,17.f,6.86159f,17.00003f,8.65277f,16.06673f,9.748f,14.5f);
path.AddBezier(9.748f,14.5f,10.84323f,12.93327f,12.63441f,11.99997f,14.546f,12.f);
path.AddLine(14.546f,12.f,20.f,12.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(18.f,15.f,21.f,12.f);
path.AddLine(21.f,12.f,18.f,9.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Star:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,17.75f,5.828f,20.995f);
path.AddLine(5.828f,20.995f,7.007f,14.122f);
path.AddLine(7.007f,14.122f,2.007f,9.255f);
path.AddLine(2.007f,9.255f,8.907f,8.255f);
path.AddLine(8.907f,8.255f,11.993f,2.002f);
path.AddLine(11.993f,2.002f,15.079f,8.255f);
path.AddLine(15.079f,8.255f,21.979f,9.255f);
path.AddLine(21.979f,9.255f,16.979f,14.122f);
path.AddLine(16.979f,14.122f,18.158f,20.995f);
path.AddLine(18.158f,20.995f,12.f,17.75f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Drum:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(8.f,7.f,8.f,9.20914f,9.79086f,11.f,12.f,11.f);
path.AddBezier(12.f,11.f,14.20914f,11.f,16.f,9.20914f,16.f,7.f);
path.AddBezier(16.f,7.f,16.f,4.79086f,14.20914f,3.f,12.f,3.f);
path.AddBezier(12.f,3.f,9.79086f,3.f,8.f,4.79086f,8.f,7.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(2.5f,17.f,2.5f,19.20914f,4.29086f,21.f,6.5f,21.f);
path.AddBezier(6.5f,21.f,8.70914f,21.f,10.5f,19.20914f,10.5f,17.f);
path.AddBezier(10.5f,17.f,10.5f,14.79086f,8.70914f,13.f,6.5f,13.f);
path.AddBezier(6.5f,13.f,4.29086f,13.f,2.5f,14.79086f,2.5f,17.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(13.5f,17.f,13.5f,19.20914f,15.29086f,21.f,17.5f,21.f);
path.AddBezier(17.5f,21.f,19.70914f,21.f,21.5f,19.20914f,21.5f,17.f);
path.AddBezier(21.5f,17.f,21.5f,14.79086f,19.70914f,13.f,17.5f,13.f);
path.AddBezier(17.5f,13.f,15.29086f,13.f,13.5f,14.79086f,13.5f,17.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Equalizer:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(4.f,10.f,4.f,11.10457f,4.89543f,12.f,6.f,12.f);
path.AddBezier(6.f,12.f,7.10457f,12.f,8.f,11.10457f,8.f,10.f);
path.AddBezier(8.f,10.f,8.f,8.89543f,7.10457f,8.f,6.f,8.f);
path.AddBezier(6.f,8.f,4.89543f,8.f,4.f,8.89543f,4.f,10.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,4.f,6.f,8.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,12.f,6.f,20.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(10.f,16.f,10.f,17.10457f,10.89543f,18.f,12.f,18.f);
path.AddBezier(12.f,18.f,13.10457f,18.f,14.f,17.10457f,14.f,16.f);
path.AddBezier(14.f,16.f,14.f,14.89543f,13.10457f,14.f,12.f,14.f);
path.AddBezier(12.f,14.f,10.89543f,14.f,10.f,14.89543f,10.f,16.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,4.f,12.f,14.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,18.f,12.f,20.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(16.f,7.f,16.f,8.10457f,16.89543f,9.f,18.f,9.f);
path.AddBezier(18.f,9.f,19.10457f,9.f,20.f,8.10457f,20.f,7.f);
path.AddBezier(20.f,7.f,20.f,5.89543f,19.10457f,5.f,18.f,5.f);
path.AddBezier(18.f,5.f,16.89543f,5.f,16.f,5.89543f,16.f,7.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(18.f,4.f,18.f,5.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(18.f,9.f,18.f,20.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Compressor:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,18.f,12.f,21.f);
path.AddLine(12.f,21.f,15.f,18.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,15.f,12.f,21.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(15.f,6.f,12.f,3.f);
path.AddLine(12.f,3.f,9.f,6.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,3.f,12.f,9.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Delay:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,7.f,12.f,12.f);
path.AddLine(12.f,12.f,14.f,14.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(17.f,22.f,22.f,19.f);
path.AddLine(22.f,19.f,17.f,16.f);
path.AddLine(17.f,16.f,17.f,22.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(13.017f,20.943f,9.15655f,21.38177f,5.45033f,19.29367f,3.82546f,15.76445f);
path.AddBezier(3.82546f,15.76445f,2.20059f,12.23523f,3.02393f,8.06171f,5.86737f,5.41398f);
path.AddBezier(5.86737f,5.41398f,8.71081f,2.76625f,12.93236f,2.24212f,16.33695f,4.11412f);
path.AddBezier(16.33695f,4.11412f,19.74154f,5.98611f,21.56049f,9.83158f,20.848f,13.651f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Reverb:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(11.f,12.f,11.f,12.55228f,11.44772f,13.f,12.f,13.f);
path.AddBezier(12.f,13.f,12.55228f,13.f,13.f,12.55228f,13.f,12.f);
path.AddBezier(13.f,12.f,13.f,11.44772f,12.55228f,11.f,12.f,11.f);
path.AddBezier(12.f,11.f,11.44772f,11.f,11.f,11.44772f,11.f,12.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(16.616f,13.924f,17.48791f,11.8326f,16.84442f,9.41631f,15.04784f,8.03556f);
path.AddBezier(15.04784f,8.03556f,13.25126f,6.65481f,10.75074f,6.65481f,8.95416f,8.03556f);
path.AddBezier(8.95416f,8.03556f,7.15758f,9.41631f,6.51409f,11.8326f,7.386f,13.924f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(20.307f,15.469f,21.87576f,11.70456f,20.71717f,7.35574f,17.48346f,4.87074f);
path.AddBezier(17.48346f,4.87074f,14.24975f,2.38575f,9.74925f,2.38575f,6.51554f,4.87074f);
path.AddBezier(6.51554f,4.87074f,3.28183f,7.35574f,2.12324f,11.70456f,3.692f,15.469f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,21.f,12.f,12.f);
path.AddLine(12.f,12.f,15.f,21.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(10.f,19.f,14.f,19.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::WaveSaw:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,12.f,8.f,12.f);
path.AddLine(8.f,12.f,12.f,20.f);
path.AddLine(12.f,20.f,12.f,4.f);
path.AddLine(12.f,4.f,16.f,12.f);
path.AddLine(16.f,12.f,21.f,12.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Wind:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.f,8.f,13.5f,8.f);
path.AddBezier(13.5f,8.f,14.78971f,8.02468f,15.88645f,7.06404f,16.03189f,5.78232f);
path.AddBezier(16.03189f,5.78232f,16.17732f,4.5006f,15.3237f,3.31866f,14.06125f,3.05375f);
path.AddBezier(14.06125f,3.05375f,12.7988f,2.78883f,11.54206f,3.52793f,11.16f,4.76f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,12.f,18.5f,12.f);
path.AddBezier(18.5f,12.f,19.78971f,11.97532f,20.88645f,12.93596f,21.03189f,14.21768f);
path.AddBezier(21.03189f,14.21768f,21.17732f,15.4994f,20.3237f,16.68134f,19.06125f,16.94625f);
path.AddBezier(19.06125f,16.94625f,17.7988f,17.21117f,16.54206f,16.47207f,16.16f,15.24f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,16.f,9.5f,16.f);
path.AddBezier(9.5f,16.f,10.78971f,15.97532f,11.88645f,16.93596f,12.03189f,18.21768f);
path.AddBezier(12.03189f,18.21768f,12.17732f,19.4994f,11.3237f,20.68134f,10.06125f,20.94625f);
path.AddBezier(10.06125f,20.94625f,8.7988f,21.21117f,7.54206f,20.47207f,7.16f,19.24f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Sparkles:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(16.f,18.f,17.10457f,18.f,18.f,18.89543f,18.f,20.f);
path.AddBezier(18.f,20.f,18.f,18.89543f,18.89543f,18.f,20.f,18.f);
path.AddBezier(20.f,18.f,18.89543f,18.f,18.f,17.10457f,18.f,16.f);
path.AddBezier(18.f,16.f,18.f,17.10457f,17.10457f,18.f,16.f,18.f);
path.StartFigure();
path.AddBezier(16.f,6.f,17.10457f,6.f,18.f,6.89543f,18.f,8.f);
path.AddBezier(18.f,8.f,18.f,6.89543f,18.89543f,6.f,20.f,6.f);
path.AddBezier(20.f,6.f,18.89543f,6.f,18.f,5.10457f,18.f,4.f);
path.AddBezier(18.f,4.f,18.f,5.10457f,17.10457f,6.f,16.f,6.f);
path.StartFigure();
path.AddBezier(9.f,18.f,9.f,14.68629f,11.68629f,12.f,15.f,12.f);
path.AddBezier(15.f,12.f,11.68629f,12.f,9.f,9.31371f,9.f,6.f);
path.AddBezier(9.f,6.f,9.f,9.31371f,6.31371f,12.f,3.f,12.f);
path.AddBezier(3.f,12.f,6.31371f,12.f,9.f,14.68629f,9.f,18.f);
g.DrawPath(&pen,&path);}
break;}
default:break;}
g.Restore(saved);
}
}
