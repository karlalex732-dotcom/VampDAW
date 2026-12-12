#pragma once
#include <windows.h>
#include <gdiplus.h>
#include <algorithm>
// Pluto icon paths are stored in assets/pluto-icons/paths.json.
// Regenerate with tools/generate-tabler-icons.py.
namespace vamp::ui {
enum class ButtonIcon {None,Play,Pause,Square,Circle,Plus,Minus,X,ChevronLeft,ChevronRight,ChevronDown,ChevronUp,Maximize2,Undo2,Redo2,Pencil,Paintbrush,BoxSelect,Scissors,VolumeX,ZoomIn,Magnet,Save,FolderOpen,Repeat2,MoveHorizontal,Headphones,Power,Snowflake,ArrowUpRight,ListMusic,Piano,Grid3x3,Waypoints,Settings2,Ellipsis,GripVertical,AudioLines,SlidersHorizontal,Trash2,RefreshCw,Search,Eye,EyeOff,Ghost,Music2,Stamp,Library,Plug,Settings,Upload,Download,Eraser,Spline,PenLine,MousePointer2,ListFilter,ArrowUpToLine,ArrowDownToLine,Minimize2,Moon,FolderPlus,PlusCircle,Timer,Volume2,Metronome,Microphone,USB,CPU,Route,Sidechain,Star,Drum,Equalizer,Compressor,Delay,Reverb,WaveSaw,Wind,Sparkles};
inline void drawPreviewIcon(Gdiplus::Graphics&g,Gdiplus::RectF rect,ButtonIcon icon,COLORREF ink,float requested=15){
if(icon==ButtonIcon::None||rect.Width<=0||rect.Height<=0)return;
auto saved=g.Save();float size=std::min({requested,rect.Width,rect.Height});g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
g.TranslateTransform(rect.X+(rect.Width-size)*.5f,rect.Y+(rect.Height-size)*.5f);g.ScaleTransform(size/24,size/24);
Gdiplus::Pen pen(Gdiplus::Color(255,GetRValue(ink),GetGValue(ink),GetBValue(ink)),1.8f);pen.SetStartCap(Gdiplus::LineCapRound);pen.SetEndCap(Gdiplus::LineCapRound);pen.SetLineJoin(Gdiplus::LineJoinRound);
switch(icon){
case ButtonIcon::Play:{
g.TranslateTransform(-1.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(7.f,5.f,8.6f,4.7f);
path.AddLine(8.6f,4.7f,19.f,11.f);
path.AddLine(19.f,11.f,19.f,13.f);
path.AddLine(19.f,13.f,8.6f,19.3f);
path.AddLine(8.6f,19.3f,7.f,19.f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Pause:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(8.f,5.f,9.5f,5.f);
path.AddLine(9.5f,5.f,9.5f,19.f);
path.AddLine(9.5f,19.f,8.f,19.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(14.5f,5.f,16.f,5.f);
path.AddLine(16.f,5.f,16.f,19.f);
path.AddLine(16.f,19.f,14.5f,19.f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Square:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(8.f,5.f,16.f,5.f);
path.AddLine(16.f,5.f,19.f,8.f);
path.AddLine(19.f,8.f,19.f,16.f);
path.AddLine(19.f,16.f,16.f,19.f);
path.AddLine(16.f,19.f,8.f,19.f);
path.AddLine(8.f,19.f,5.f,16.f);
path.AddLine(5.f,16.f,5.f,8.f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Circle:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,4.5f,15.f,4.5f);
path.AddLine(15.f,4.5f,19.5f,9.f);
path.AddLine(19.5f,9.f,19.5f,15.f);
path.AddLine(19.5f,15.f,15.f,19.5f);
path.AddLine(15.f,19.5f,9.f,19.5f);
path.AddLine(9.f,19.5f,4.5f,15.f);
path.AddLine(4.5f,15.f,4.5f,9.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(12.f,11.f,12.f,13.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Plus:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,12.f,18.f,12.f);
path.StartFigure();
path.AddLine(12.f,6.f,12.f,18.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Minus:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,12.f,18.f,12.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::X:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,6.f,18.f,18.f);
path.StartFigure();
path.AddLine(18.f,6.f,6.f,18.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ChevronLeft:{
g.TranslateTransform(0.5f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(15.f,5.f,8.f,11.f);
path.AddLine(8.f,11.f,8.f,13.f);
path.AddLine(8.f,13.f,15.f,19.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ChevronRight:{
g.TranslateTransform(-0.5f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,5.f,16.f,11.f);
path.AddLine(16.f,11.f,16.f,13.f);
path.AddLine(16.f,13.f,9.f,19.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ChevronDown:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.f,9.f,11.f,15.f);
path.AddLine(11.f,15.f,13.f,15.f);
path.AddLine(13.f,15.f,19.f,9.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ChevronUp:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.f,15.f,11.f,9.f);
path.AddLine(11.f,9.f,13.f,9.f);
path.AddLine(13.f,9.f,19.f,15.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Maximize2:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,4.f,4.f,4.f);
path.AddLine(4.f,4.f,4.f,9.f);
path.StartFigure();
path.AddLine(15.f,4.f,20.f,4.f);
path.AddLine(20.f,4.f,20.f,9.f);
path.StartFigure();
path.AddLine(20.f,15.f,20.f,20.f);
path.AddLine(20.f,20.f,15.f,20.f);
path.StartFigure();
path.AddLine(9.f,20.f,4.f,20.f);
path.AddLine(4.f,20.f,4.f,15.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Undo2:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,5.f,4.f,10.f);
path.AddLine(4.f,10.f,9.f,15.f);
path.StartFigure();
path.AddLine(5.f,10.f,14.f,10.f);
path.AddLine(14.f,10.f,18.f,12.f);
path.AddLine(18.f,12.f,20.f,15.f);
path.AddLine(20.f,15.f,18.f,19.f);
path.AddLine(18.f,19.f,13.f,19.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Redo2:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(15.f,5.f,20.f,10.f);
path.AddLine(20.f,10.f,15.f,15.f);
path.StartFigure();
path.AddLine(19.f,10.f,10.f,10.f);
path.AddLine(10.f,10.f,6.f,12.f);
path.AddLine(6.f,12.f,4.f,15.f);
path.AddLine(4.f,15.f,6.f,19.f);
path.AddLine(6.f,19.f,11.f,19.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Pencil:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.f,15.f,15.f,5.f);
path.AddLine(15.f,5.f,17.f,5.f);
path.AddLine(17.f,5.f,19.f,7.f);
path.AddLine(19.f,7.f,19.f,9.f);
path.AddLine(19.f,9.f,9.f,19.f);
path.AddLine(9.f,19.f,5.f,19.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(13.f,7.f,17.f,11.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Paintbrush:{
g.TranslateTransform(0.5f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,12.f,16.f,5.f);
path.AddLine(16.f,5.f,19.f,5.f);
path.AddLine(19.f,5.f,19.f,8.f);
path.AddLine(19.f,8.f,12.f,15.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(9.f,12.f,6.f,12.f);
path.AddLine(6.f,12.f,4.f,15.f);
path.AddLine(4.f,15.f,5.f,19.f);
path.AddLine(5.f,19.f,9.f,19.f);
path.AddLine(9.f,19.f,12.f,16.f);
path.AddLine(12.f,16.f,12.f,15.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::BoxSelect:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,5.f,5.f,5.f);
path.AddLine(5.f,5.f,5.f,9.f);
path.StartFigure();
path.AddLine(15.f,5.f,19.f,5.f);
path.AddLine(19.f,5.f,19.f,9.f);
path.StartFigure();
path.AddLine(19.f,15.f,19.f,19.f);
path.AddLine(19.f,19.f,15.f,19.f);
path.StartFigure();
path.AddLine(9.f,19.f,5.f,19.f);
path.AddLine(5.f,19.f,5.f,15.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Scissors:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(10.f,12.f,20.f,4.f);
path.StartFigure();
path.AddLine(10.f,12.f,20.f,20.f);
path.StartFigure();
path.AddLine(5.f,7.f,8.f,7.f);
path.AddLine(8.f,7.f,10.f,9.f);
path.AddLine(10.f,9.f,10.f,12.f);
path.AddLine(10.f,12.f,6.f,12.f);
path.AddLine(6.f,12.f,4.f,10.f);
path.AddLine(4.f,10.f,4.f,8.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(6.f,12.f,10.f,12.f);
path.AddLine(10.f,12.f,10.f,15.f);
path.AddLine(10.f,15.f,8.f,17.f);
path.AddLine(8.f,17.f,5.f,17.f);
path.AddLine(5.f,17.f,4.f,16.f);
path.AddLine(4.f,16.f,4.f,14.f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::VolumeX:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,10.f,7.f,10.f);
path.AddLine(7.f,10.f,12.f,5.f);
path.AddLine(12.f,5.f,12.f,19.f);
path.AddLine(12.f,19.f,7.f,14.f);
path.AddLine(7.f,14.f,3.f,14.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(16.f,9.f,21.f,15.f);
path.StartFigure();
path.AddLine(21.f,9.f,16.f,15.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ZoomIn:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(8.f,4.f,13.f,4.f);
path.AddLine(13.f,4.f,17.f,8.f);
path.AddLine(17.f,8.f,17.f,13.f);
path.AddLine(17.f,13.f,13.f,17.f);
path.AddLine(13.f,17.f,8.f,17.f);
path.AddLine(8.f,17.f,4.f,13.f);
path.AddLine(4.f,13.f,4.f,8.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(15.5f,15.5f,20.f,20.f);
path.StartFigure();
path.AddLine(8.f,10.5f,13.f,10.5f);
path.StartFigure();
path.AddLine(10.5f,8.f,10.5f,13.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Magnet:{
g.TranslateTransform(0.f,1.5f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,16.f,4.f,9.f);
path.AddLine(4.f,9.f,8.f,5.f);
path.AddLine(8.f,5.f,16.f,5.f);
path.AddLine(16.f,5.f,20.f,9.f);
path.AddLine(20.f,9.f,20.f,16.f);
path.AddLine(20.f,16.f,16.f,16.f);
path.AddLine(16.f,16.f,16.f,10.f);
path.AddLine(16.f,10.f,14.f,8.f);
path.AddLine(14.f,8.f,10.f,8.f);
path.AddLine(10.f,8.f,8.f,10.f);
path.AddLine(8.f,10.f,8.f,16.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(4.f,13.f,8.f,13.f);
path.StartFigure();
path.AddLine(16.f,13.f,20.f,13.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Save:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.f,4.f,17.f,4.f);
path.AddLine(17.f,4.f,20.f,7.f);
path.AddLine(20.f,7.f,20.f,20.f);
path.AddLine(20.f,20.f,4.f,20.f);
path.AddLine(4.f,20.f,4.f,5.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(8.f,4.f,8.f,10.f);
path.AddLine(8.f,10.f,15.f,10.f);
path.AddLine(15.f,10.f,15.f,4.f);
path.StartFigure();
path.AddLine(8.f,20.f,8.f,14.f);
path.AddLine(8.f,14.f,16.f,14.f);
path.AddLine(16.f,14.f,16.f,20.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::FolderOpen:{
g.TranslateTransform(0.f,-0.5f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,17.f,3.f,6.f);
path.AddLine(3.f,6.f,9.f,6.f);
path.AddLine(9.f,6.f,12.f,9.f);
path.AddLine(12.f,9.f,19.f,9.f);
path.StartFigure();
path.AddLine(3.f,18.f,7.f,12.f);
path.AddLine(7.f,12.f,21.f,12.f);
path.AddLine(21.f,12.f,18.f,19.f);
path.AddLine(18.f,19.f,5.f,19.f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Repeat2:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,9.f,7.f,5.f);
path.AddLine(7.f,5.f,18.f,5.f);
path.AddLine(18.f,5.f,21.f,8.f);
path.StartFigure();
path.AddLine(17.f,8.f,21.f,8.f);
path.AddLine(21.f,8.f,21.f,4.f);
path.StartFigure();
path.AddLine(20.f,15.f,17.f,19.f);
path.AddLine(17.f,19.f,6.f,19.f);
path.AddLine(6.f,19.f,3.f,16.f);
path.StartFigure();
path.AddLine(7.f,16.f,3.f,16.f);
path.AddLine(3.f,16.f,3.f,20.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::MoveHorizontal:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,12.f,20.f,12.f);
path.StartFigure();
path.AddLine(8.f,8.f,4.f,12.f);
path.AddLine(4.f,12.f,8.f,16.f);
path.StartFigure();
path.AddLine(16.f,8.f,20.f,12.f);
path.AddLine(20.f,12.f,16.f,16.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Headphones:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,14.f,4.f,9.f);
path.AddLine(4.f,9.f,8.f,5.f);
path.AddLine(8.f,5.f,16.f,5.f);
path.AddLine(16.f,5.f,20.f,9.f);
path.AddLine(20.f,9.f,20.f,14.f);
path.StartFigure();
path.AddLine(4.f,12.f,8.f,12.f);
path.AddLine(8.f,12.f,8.f,19.f);
path.AddLine(8.f,19.f,4.f,19.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(16.f,12.f,20.f,12.f);
path.AddLine(20.f,12.f,20.f,19.f);
path.AddLine(20.f,19.f,16.f,19.f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Power:{
g.TranslateTransform(0.f,1.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,3.f,12.f,10.f);
path.StartFigure();
path.AddLine(7.f,6.f,4.f,9.f);
path.AddLine(4.f,9.f,4.f,15.f);
path.AddLine(4.f,15.f,8.f,19.f);
path.AddLine(8.f,19.f,16.f,19.f);
path.AddLine(16.f,19.f,20.f,15.f);
path.AddLine(20.f,15.f,20.f,9.f);
path.AddLine(20.f,9.f,17.f,6.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Snowflake:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,3.f,12.f,21.f);
path.StartFigure();
path.AddLine(4.f,7.f,20.f,17.f);
path.StartFigure();
path.AddLine(4.f,17.f,20.f,7.f);
path.StartFigure();
path.AddLine(9.f,5.f,12.f,8.f);
path.AddLine(12.f,8.f,15.f,5.f);
path.StartFigure();
path.AddLine(9.f,19.f,12.f,16.f);
path.AddLine(12.f,16.f,15.f,19.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ArrowUpRight:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,18.f,18.f,6.f);
path.StartFigure();
path.AddLine(10.f,6.f,18.f,6.f);
path.AddLine(18.f,6.f,18.f,14.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ListMusic:{
g.TranslateTransform(0.f,-0.5f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,5.f,20.f,5.f);
path.StartFigure();
path.AddLine(4.f,10.f,20.f,10.f);
path.StartFigure();
path.AddLine(4.f,15.f,11.f,15.f);
path.StartFigure();
path.AddLine(4.f,20.f,11.f,20.f);
path.StartFigure();
path.AddLine(15.f,14.f,20.f,17.f);
path.AddLine(20.f,17.f,15.f,20.f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Piano:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,4.f,18.f,4.f);
path.AddLine(18.f,4.f,20.f,6.f);
path.AddLine(20.f,6.f,20.f,18.f);
path.AddLine(20.f,18.f,18.f,20.f);
path.AddLine(18.f,20.f,6.f,20.f);
path.AddLine(6.f,20.f,4.f,18.f);
path.AddLine(4.f,18.f,4.f,6.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(9.f,12.f,9.f,20.f);
path.StartFigure();
path.AddLine(15.f,12.f,15.f,20.f);
path.StartFigure();
path.AddLine(8.f,4.f,8.f,12.f);
path.AddLine(8.f,12.f,10.f,12.f);
path.AddLine(10.f,12.f,10.f,4.f);
path.StartFigure();
path.AddLine(14.f,4.f,14.f,12.f);
path.AddLine(14.f,12.f,16.f,12.f);
path.AddLine(16.f,12.f,16.f,4.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Grid3x3:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.f,4.f,19.f,4.f);
path.AddLine(19.f,4.f,20.f,5.f);
path.AddLine(20.f,5.f,20.f,19.f);
path.AddLine(20.f,19.f,19.f,20.f);
path.AddLine(19.f,20.f,5.f,20.f);
path.AddLine(5.f,20.f,4.f,19.f);
path.AddLine(4.f,19.f,4.f,5.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(9.5f,4.f,9.5f,20.f);
path.StartFigure();
path.AddLine(14.5f,4.f,14.5f,20.f);
path.StartFigure();
path.AddLine(4.f,9.5f,20.f,9.5f);
path.StartFigure();
path.AddLine(4.f,14.5f,20.f,14.5f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Waypoints:{
g.TranslateTransform(0.f,-1.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,16.f,8.f,16.f);
path.AddLine(8.f,16.f,8.f,20.f);
path.AddLine(8.f,20.f,4.f,20.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(10.f,6.f,14.f,6.f);
path.AddLine(14.f,6.f,14.f,10.f);
path.AddLine(14.f,10.f,10.f,10.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(16.f,12.f,20.f,12.f);
path.AddLine(20.f,12.f,20.f,16.f);
path.AddLine(20.f,16.f,16.f,16.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(7.f,16.f,11.f,10.f);
path.StartFigure();
path.AddLine(14.f,9.f,17.f,12.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Settings2:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,7.f,9.f,7.f);
path.StartFigure();
path.AddLine(14.f,7.f,20.f,7.f);
path.StartFigure();
path.AddLine(11.5f,4.5f,11.5f,9.5f);
path.StartFigure();
path.AddLine(4.f,17.f,13.f,17.f);
path.StartFigure();
path.AddLine(18.f,17.f,20.f,17.f);
path.StartFigure();
path.AddLine(15.5f,14.5f,15.5f,19.5f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Ellipsis:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.f,12.f,6.f,12.f);
path.StartFigure();
path.AddLine(11.5f,12.f,12.5f,12.f);
path.StartFigure();
path.AddLine(18.f,12.f,19.f,12.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::GripVertical:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,6.f,9.5f,6.f);
path.StartFigure();
path.AddLine(14.5f,6.f,15.f,6.f);
path.StartFigure();
path.AddLine(9.f,12.f,9.5f,12.f);
path.StartFigure();
path.AddLine(14.5f,12.f,15.f,12.f);
path.StartFigure();
path.AddLine(9.f,18.f,9.5f,18.f);
path.StartFigure();
path.AddLine(14.5f,18.f,15.f,18.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::AudioLines:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,12.f,6.f,12.f);
path.AddLine(6.f,12.f,9.f,6.f);
path.AddLine(9.f,6.f,13.f,18.f);
path.AddLine(13.f,18.f,16.f,9.f);
path.AddLine(16.f,9.f,19.f,12.f);
path.AddLine(19.f,12.f,21.f,12.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::SlidersHorizontal:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,6.f,8.f,6.f);
path.StartFigure();
path.AddLine(13.f,6.f,20.f,6.f);
path.StartFigure();
path.AddLine(10.5f,4.f,10.5f,8.f);
path.StartFigure();
path.AddLine(4.f,12.f,13.f,12.f);
path.StartFigure();
path.AddLine(18.f,12.f,20.f,12.f);
path.StartFigure();
path.AddLine(15.5f,10.f,15.5f,14.f);
path.StartFigure();
path.AddLine(4.f,18.f,6.f,18.f);
path.StartFigure();
path.AddLine(11.f,18.f,20.f,18.f);
path.StartFigure();
path.AddLine(8.5f,16.f,8.5f,20.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Trash2:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,7.f,20.f,7.f);
path.StartFigure();
path.AddLine(9.f,7.f,9.f,4.f);
path.AddLine(9.f,4.f,15.f,4.f);
path.AddLine(15.f,4.f,15.f,7.f);
path.StartFigure();
path.AddLine(6.f,7.f,7.5f,20.f);
path.AddLine(7.5f,20.f,16.5f,20.f);
path.AddLine(16.5f,20.f,18.f,7.f);
path.StartFigure();
path.AddLine(10.f,11.f,10.f,16.f);
path.StartFigure();
path.AddLine(14.f,11.f,14.f,16.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::RefreshCw:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,11.f,6.f,7.f);
path.AddLine(6.f,7.f,10.f,5.f);
path.AddLine(10.f,5.f,15.f,5.f);
path.AddLine(15.f,5.f,20.f,9.f);
path.StartFigure();
path.AddLine(16.f,9.f,20.f,9.f);
path.AddLine(20.f,9.f,20.f,5.f);
path.StartFigure();
path.AddLine(20.f,13.f,18.f,17.f);
path.AddLine(18.f,17.f,14.f,19.f);
path.AddLine(14.f,19.f,9.f,19.f);
path.AddLine(9.f,19.f,4.f,15.f);
path.StartFigure();
path.AddLine(8.f,15.f,4.f,15.f);
path.AddLine(4.f,15.f,4.f,19.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Search:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(8.f,4.f,13.f,4.f);
path.AddLine(13.f,4.f,17.f,8.f);
path.AddLine(17.f,8.f,17.f,13.f);
path.AddLine(17.f,13.f,13.f,17.f);
path.AddLine(13.f,17.f,8.f,17.f);
path.AddLine(8.f,17.f,4.f,13.f);
path.AddLine(4.f,13.f,4.f,8.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(15.5f,15.5f,20.f,20.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Eye:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,12.f,7.f,7.f);
path.AddLine(7.f,7.f,17.f,7.f);
path.AddLine(17.f,7.f,21.f,12.f);
path.AddLine(21.f,12.f,17.f,17.f);
path.AddLine(17.f,17.f,7.f,17.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(10.f,10.f,14.f,10.f);
path.AddLine(14.f,10.f,14.f,14.f);
path.AddLine(14.f,14.f,10.f,14.f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::EyeOff:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,12.f,7.f,7.f);
path.AddLine(7.f,7.f,10.f,7.f);
path.StartFigure();
path.AddLine(14.f,7.f,17.f,7.f);
path.AddLine(17.f,7.f,21.f,12.f);
path.AddLine(21.f,12.f,18.f,16.f);
path.StartFigure();
path.AddLine(14.f,17.f,7.f,17.f);
path.AddLine(7.f,17.f,3.f,12.f);
path.StartFigure();
path.AddLine(4.f,4.f,20.f,20.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Ghost:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.f,19.f,5.f,10.f);
path.AddLine(5.f,10.f,9.f,5.f);
path.AddLine(9.f,5.f,15.f,5.f);
path.AddLine(15.f,5.f,19.f,10.f);
path.AddLine(19.f,10.f,19.f,19.f);
path.AddLine(19.f,19.f,15.5f,16.f);
path.AddLine(15.5f,16.f,12.f,19.f);
path.AddLine(12.f,19.f,8.5f,16.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(9.5f,11.f,9.5f,12.f);
path.StartFigure();
path.AddLine(14.5f,11.f,14.5f,12.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Music2:{
g.TranslateTransform(0.5f,0.5f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(10.f,17.f,10.f,6.f);
path.AddLine(10.f,6.f,19.f,4.f);
path.AddLine(19.f,4.f,19.f,15.f);
path.StartFigure();
path.AddLine(10.f,9.f,19.f,7.f);
path.StartFigure();
path.AddLine(10.f,15.f,6.f,15.f);
path.AddLine(6.f,15.f,4.f,17.f);
path.AddLine(4.f,17.f,4.f,19.f);
path.AddLine(4.f,19.f,8.f,19.f);
path.AddLine(8.f,19.f,10.f,17.f);
path.StartFigure();
path.AddLine(19.f,13.f,15.f,13.f);
path.AddLine(15.f,13.f,13.f,15.f);
path.AddLine(13.f,15.f,13.f,17.f);
path.AddLine(13.f,17.f,17.f,17.f);
path.AddLine(17.f,17.f,19.f,15.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Stamp:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.f,15.f,8.f,12.f);
path.AddLine(8.f,12.f,16.f,12.f);
path.AddLine(16.f,12.f,19.f,15.f);
path.AddLine(19.f,15.f,19.f,17.f);
path.AddLine(19.f,17.f,5.f,17.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(9.f,12.f,9.f,7.f);
path.AddLine(9.f,7.f,11.f,4.f);
path.AddLine(11.f,4.f,13.f,4.f);
path.AddLine(13.f,4.f,15.f,7.f);
path.AddLine(15.f,7.f,15.f,12.f);
path.StartFigure();
path.AddLine(6.f,20.f,18.f,20.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Library:{
g.TranslateTransform(-1.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,5.f,7.f,5.f);
path.AddLine(7.f,5.f,7.f,19.f);
path.AddLine(7.f,19.f,4.f,19.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(10.f,5.f,13.f,5.f);
path.AddLine(13.f,5.f,13.f,19.f);
path.AddLine(13.f,19.f,10.f,19.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(15.5f,6.f,18.5f,5.f);
path.AddLine(18.5f,5.f,22.f,18.f);
path.AddLine(22.f,18.f,19.f,19.f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Plug:{
g.TranslateTransform(0.f,-0.5f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(8.f,4.f,8.f,9.f);
path.StartFigure();
path.AddLine(16.f,4.f,16.f,9.f);
path.StartFigure();
path.AddLine(5.f,9.f,19.f,9.f);
path.StartFigure();
path.AddLine(7.f,9.f,7.f,14.f);
path.AddLine(7.f,14.f,10.f,17.f);
path.AddLine(10.f,17.f,14.f,17.f);
path.AddLine(14.f,17.f,17.f,14.f);
path.AddLine(17.f,14.f,17.f,9.f);
path.StartFigure();
path.AddLine(12.f,17.f,12.f,21.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Settings:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(10.f,3.f,14.f,3.f);
path.AddLine(14.f,3.f,15.f,6.f);
path.AddLine(15.f,6.f,18.f,6.f);
path.AddLine(18.f,6.f,21.f,10.f);
path.AddLine(21.f,10.f,19.f,12.f);
path.AddLine(19.f,12.f,21.f,14.f);
path.AddLine(21.f,14.f,18.f,18.f);
path.AddLine(18.f,18.f,15.f,18.f);
path.AddLine(15.f,18.f,14.f,21.f);
path.AddLine(14.f,21.f,10.f,21.f);
path.AddLine(10.f,21.f,9.f,18.f);
path.AddLine(9.f,18.f,6.f,18.f);
path.AddLine(6.f,18.f,3.f,14.f);
path.AddLine(3.f,14.f,5.f,12.f);
path.AddLine(5.f,12.f,3.f,10.f);
path.AddLine(3.f,10.f,6.f,6.f);
path.AddLine(6.f,6.f,9.f,6.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(10.f,10.f,14.f,10.f);
path.AddLine(14.f,10.f,14.f,14.f);
path.AddLine(14.f,14.f,10.f,14.f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Upload:{
g.TranslateTransform(0.f,0.5f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,14.f,4.f,19.f);
path.AddLine(4.f,19.f,20.f,19.f);
path.AddLine(20.f,19.f,20.f,14.f);
path.StartFigure();
path.AddLine(12.f,16.f,12.f,4.f);
path.StartFigure();
path.AddLine(8.f,8.f,12.f,4.f);
path.AddLine(12.f,4.f,16.f,8.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Download:{
g.TranslateTransform(0.f,0.5f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,14.f,4.f,19.f);
path.AddLine(4.f,19.f,20.f,19.f);
path.AddLine(20.f,19.f,20.f,14.f);
path.StartFigure();
path.AddLine(12.f,4.f,12.f,15.f);
path.StartFigure();
path.AddLine(8.f,11.f,12.f,15.f);
path.AddLine(12.f,15.f,16.f,11.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Eraser:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,13.f,12.f,5.f);
path.AddLine(12.f,5.f,15.f,5.f);
path.AddLine(15.f,5.f,20.f,10.f);
path.AddLine(20.f,10.f,20.f,13.f);
path.AddLine(20.f,13.f,14.f,19.f);
path.AddLine(14.f,19.f,10.f,19.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(8.f,9.f,16.f,17.f);
path.StartFigure();
path.AddLine(14.f,19.f,20.f,19.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Spline:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(5.f,17.f,10.f,17.f,10.f,6.f,18.f,7.f);
path.StartFigure();
path.AddLine(4.f,15.f,7.f,15.f);
path.AddLine(7.f,15.f,7.f,19.f);
path.AddLine(7.f,19.f,4.f,19.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(17.f,5.f,20.f,5.f);
path.AddLine(20.f,5.f,20.f,9.f);
path.AddLine(20.f,9.f,17.f,9.f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::PenLine:{
g.TranslateTransform(-0.5f,-0.5f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.f,17.f,9.f,9.f);
path.AddLine(9.f,9.f,18.f,6.f);
path.AddLine(18.f,6.f,15.f,15.f);
path.AddLine(15.f,15.f,7.f,19.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(6.f,18.f,13.f,11.f);
path.StartFigure();
path.AddLine(12.f,11.f,14.f,11.f);
path.StartFigure();
path.AddLine(13.f,19.f,20.f,19.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::MousePointer2:{
g.TranslateTransform(-0.5f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,4.f,19.f,13.f);
path.AddLine(19.f,13.f,13.5f,14.f);
path.AddLine(13.5f,14.f,11.f,20.f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ListFilter:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,6.f,20.f,6.f);
path.StartFigure();
path.AddLine(7.f,12.f,17.f,12.f);
path.StartFigure();
path.AddLine(10.f,18.f,14.f,18.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ArrowUpToLine:{
g.TranslateTransform(0.f,-0.5f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,5.f,18.f,5.f);
path.StartFigure();
path.AddLine(8.f,12.f,12.f,8.f);
path.AddLine(12.f,8.f,16.f,12.f);
path.StartFigure();
path.AddLine(12.f,8.f,12.f,20.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ArrowDownToLine:{
g.TranslateTransform(0.f,0.5f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,19.f,18.f,19.f);
path.StartFigure();
path.AddLine(8.f,12.f,12.f,16.f);
path.AddLine(12.f,16.f,16.f,12.f);
path.StartFigure();
path.AddLine(12.f,4.f,12.f,16.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Minimize2:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,9.f,9.f,9.f);
path.AddLine(9.f,9.f,9.f,4.f);
path.StartFigure();
path.AddLine(20.f,9.f,15.f,9.f);
path.AddLine(15.f,9.f,15.f,4.f);
path.StartFigure();
path.AddLine(15.f,20.f,15.f,15.f);
path.AddLine(15.f,15.f,20.f,15.f);
path.StartFigure();
path.AddLine(9.f,20.f,9.f,15.f);
path.AddLine(9.f,15.f,4.f,15.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Moon:{
g.TranslateTransform(0.5f,0.5f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(19.f,15.f,16.f,19.f);
path.AddLine(16.f,19.f,9.f,19.f);
path.AddLine(9.f,19.f,4.f,14.f);
path.AddLine(4.f,14.f,4.f,8.f);
path.AddLine(4.f,8.f,8.f,4.f);
path.AddLine(8.f,4.f,11.f,4.f);
path.AddLine(11.f,4.f,9.f,8.f);
path.AddLine(9.f,8.f,9.f,12.f);
path.AddLine(9.f,12.f,12.f,15.f);
path.AddLine(12.f,15.f,16.f,16.f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::FolderPlus:{
g.TranslateTransform(0.f,-0.5f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,6.f,10.f,6.f);
path.AddLine(10.f,6.f,13.f,9.f);
path.AddLine(13.f,9.f,20.f,9.f);
path.AddLine(20.f,9.f,20.f,19.f);
path.AddLine(20.f,19.f,4.f,19.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(9.f,14.f,15.f,14.f);
path.StartFigure();
path.AddLine(12.f,11.f,12.f,17.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::PlusCircle:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(8.f,4.f,16.f,4.f);
path.AddLine(16.f,4.f,20.f,8.f);
path.AddLine(20.f,8.f,20.f,16.f);
path.AddLine(20.f,16.f,16.f,20.f);
path.AddLine(16.f,20.f,8.f,20.f);
path.AddLine(8.f,20.f,4.f,16.f);
path.AddLine(4.f,16.f,4.f,8.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(8.5f,12.f,15.5f,12.f);
path.StartFigure();
path.AddLine(12.f,8.5f,12.f,15.5f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Timer:{
g.TranslateTransform(0.f,0.5f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,3.f,15.f,3.f);
path.StartFigure();
path.AddLine(12.f,3.f,12.f,6.f);
path.StartFigure();
path.AddLine(8.f,6.f,16.f,6.f);
path.AddLine(16.f,6.f,20.f,10.f);
path.AddLine(20.f,10.f,20.f,16.f);
path.AddLine(20.f,16.f,16.f,20.f);
path.AddLine(16.f,20.f,8.f,20.f);
path.AddLine(8.f,20.f,4.f,16.f);
path.AddLine(4.f,16.f,4.f,10.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(12.f,9.f,12.f,13.f);
path.AddLine(12.f,13.f,15.f,15.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Volume2:{
g.TranslateTransform(-0.5f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,10.f,7.f,10.f);
path.AddLine(7.f,10.f,12.f,5.f);
path.AddLine(12.f,5.f,12.f,19.f);
path.AddLine(12.f,19.f,7.f,14.f);
path.AddLine(7.f,14.f,3.f,14.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(16.f,9.f,18.f,11.f);
path.AddLine(18.f,11.f,18.f,13.f);
path.AddLine(18.f,13.f,16.f,15.f);
path.StartFigure();
path.AddLine(19.f,6.f,22.f,10.f);
path.AddLine(22.f,10.f,22.f,14.f);
path.AddLine(22.f,14.f,19.f,18.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Metronome:{
g.TranslateTransform(0.f,0.5f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(10.f,4.f,14.f,4.f);
path.AddLine(14.f,4.f,20.f,19.f);
path.AddLine(20.f,19.f,4.f,19.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(10.f,16.f,17.f,8.f);
path.StartFigure();
path.AddLine(15.5f,7.f,18.5f,9.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Microphone:{
g.TranslateTransform(0.f,-0.5f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(10.f,4.f,14.f,4.f);
path.AddLine(14.f,4.f,16.f,6.f);
path.AddLine(16.f,6.f,16.f,12.f);
path.AddLine(16.f,12.f,14.f,14.f);
path.AddLine(14.f,14.f,10.f,14.f);
path.AddLine(10.f,14.f,8.f,12.f);
path.AddLine(8.f,12.f,8.f,6.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(5.f,11.f,5.f,14.f);
path.AddLine(5.f,14.f,9.f,18.f);
path.AddLine(9.f,18.f,15.f,18.f);
path.AddLine(15.f,18.f,19.f,14.f);
path.AddLine(19.f,14.f,19.f,11.f);
path.StartFigure();
path.AddLine(12.f,18.f,12.f,21.f);
path.StartFigure();
path.AddLine(9.f,21.f,15.f,21.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::USB:{
g.TranslateTransform(-0.25f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,4.f,12.f,20.f);
path.StartFigure();
path.AddLine(9.f,7.f,12.f,4.f);
path.AddLine(12.f,4.f,15.f,7.f);
path.StartFigure();
path.AddLine(5.f,10.f,5.f,13.f);
path.AddLine(5.f,13.f,12.f,16.f);
path.StartFigure();
path.AddLine(19.f,9.f,19.f,12.f);
path.AddLine(19.f,12.f,12.f,15.f);
path.StartFigure();
path.AddLine(17.5f,5.5f,20.5f,5.5f);
path.AddLine(20.5f,5.5f,20.5f,9.f);
path.AddLine(20.5f,9.f,17.5f,9.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(4.f,8.f,6.f,8.f);
path.AddLine(6.f,8.f,6.f,10.f);
path.AddLine(6.f,10.f,4.f,10.f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::CPU:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(7.f,6.f,17.f,6.f);
path.AddLine(17.f,6.f,19.f,8.f);
path.AddLine(19.f,8.f,19.f,16.f);
path.AddLine(19.f,16.f,17.f,18.f);
path.AddLine(17.f,18.f,7.f,18.f);
path.AddLine(7.f,18.f,5.f,16.f);
path.AddLine(5.f,16.f,5.f,8.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(9.f,10.f,15.f,10.f);
path.AddLine(15.f,10.f,15.f,14.f);
path.AddLine(15.f,14.f,9.f,14.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(8.f,3.f,8.f,6.f);
path.StartFigure();
path.AddLine(16.f,3.f,16.f,6.f);
path.StartFigure();
path.AddLine(8.f,18.f,8.f,21.f);
path.StartFigure();
path.AddLine(16.f,18.f,16.f,21.f);
path.StartFigure();
path.AddLine(2.f,9.f,5.f,9.f);
path.StartFigure();
path.AddLine(2.f,15.f,5.f,15.f);
path.StartFigure();
path.AddLine(19.f,9.f,22.f,9.f);
path.StartFigure();
path.AddLine(19.f,15.f,22.f,15.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Route:{
g.TranslateTransform(0.f,1.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,18.f,8.f,18.f);
path.AddLine(8.f,18.f,15.f,8.f);
path.AddLine(15.f,8.f,20.f,8.f);
path.StartFigure();
path.AddLine(16.f,4.f,20.f,8.f);
path.AddLine(20.f,8.f,16.f,12.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Sidechain:{
g.TranslateTransform(0.f,1.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,18.f,8.f,18.f);
path.AddLine(8.f,18.f,11.f,14.f);
path.StartFigure();
path.AddLine(13.f,11.f,15.f,8.f);
path.AddLine(15.f,8.f,20.f,8.f);
path.StartFigure();
path.AddLine(16.f,4.f,20.f,8.f);
path.AddLine(20.f,8.f,16.f,12.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Star:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,3.f,15.f,9.f);
path.AddLine(15.f,9.f,21.f,10.f);
path.AddLine(21.f,10.f,16.5f,14.5f);
path.AddLine(16.5f,14.5f,17.5f,21.f);
path.AddLine(17.5f,21.f,12.f,18.f);
path.AddLine(12.f,18.f,6.5f,21.f);
path.AddLine(6.5f,21.f,7.5f,14.5f);
path.AddLine(7.5f,14.5f,3.f,10.f);
path.AddLine(3.f,10.f,9.f,9.f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Drum:{
g.TranslateTransform(0.f,0.5f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.f,10.f,8.f,7.f);
path.AddLine(8.f,7.f,16.f,7.f);
path.AddLine(16.f,7.f,19.f,10.f);
path.AddLine(19.f,10.f,19.f,16.f);
path.AddLine(19.f,16.f,16.f,19.f);
path.AddLine(16.f,19.f,8.f,19.f);
path.AddLine(8.f,19.f,5.f,16.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(5.f,10.f,8.f,13.f);
path.AddLine(8.f,13.f,16.f,13.f);
path.AddLine(16.f,13.f,19.f,10.f);
path.StartFigure();
path.AddLine(7.f,5.f,15.f,9.f);
path.StartFigure();
path.AddLine(17.f,4.f,12.f,9.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Equalizer:{
g.TranslateTransform(0.f,-2.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,16.f,8.f,16.f);
path.AddLine(8.f,16.f,11.f,8.f);
path.AddLine(11.f,8.f,14.f,13.f);
path.AddLine(14.f,13.f,17.f,10.f);
path.AddLine(17.f,10.f,20.f,10.f);
path.StartFigure();
path.AddLine(4.f,20.f,20.f,20.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Compressor:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,19.f,20.f,19.f);
path.StartFigure();
path.AddLine(4.f,19.f,4.f,5.f);
path.StartFigure();
path.AddLine(7.f,16.f,12.f,10.f);
path.AddLine(12.f,10.f,20.f,7.f);
path.StartFigure();
path.AddLine(16.f,11.f,16.f,16.f);
path.StartFigure();
path.AddLine(14.f,13.f,16.f,11.f);
path.AddLine(16.f,11.f,18.f,13.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Delay:{
g.TranslateTransform(-1.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(8.f,5.f,16.f,5.f);
path.AddLine(16.f,5.f,20.f,9.f);
path.AddLine(20.f,9.f,20.f,16.f);
path.AddLine(20.f,16.f,16.f,20.f);
path.AddLine(16.f,20.f,8.f,20.f);
path.AddLine(8.f,20.f,4.f,16.f);
path.AddLine(4.f,16.f,4.f,9.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(12.f,8.f,12.f,12.f);
path.AddLine(12.f,12.f,16.f,14.f);
path.StartFigure();
path.AddLine(20.f,4.f,22.f,6.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Reverb:{
g.TranslateTransform(0.5f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,7.f,9.f,12.f);
path.AddLine(9.f,12.f,4.f,17.f);
path.StartFigure();
path.AddLine(9.f,7.f,14.f,12.f);
path.AddLine(14.f,12.f,9.f,17.f);
path.StartFigure();
path.AddLine(14.f,7.f,19.f,12.f);
path.AddLine(19.f,12.f,14.f,17.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::WaveSaw:{
g.TranslateTransform(0.f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,17.f,9.f,7.f);
path.AddLine(9.f,7.f,9.f,17.f);
path.AddLine(9.f,17.f,15.f,7.f);
path.AddLine(15.f,7.f,15.f,17.f);
path.AddLine(15.f,17.f,21.f,7.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Wind:{
g.TranslateTransform(0.f,-1.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,8.f,15.f,8.f);
path.AddLine(15.f,8.f,18.f,5.f);
path.AddLine(18.f,5.f,20.f,7.f);
path.AddLine(20.f,7.f,20.f,9.f);
path.AddLine(20.f,9.f,17.f,12.f);
path.AddLine(17.f,12.f,4.f,12.f);
path.StartFigure();
path.AddLine(4.f,16.f,14.f,16.f);
path.AddLine(14.f,16.f,17.f,19.f);
path.AddLine(17.f,19.f,15.f,21.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Sparkles:{
g.TranslateTransform(0.5f,0.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(10.f,4.f,12.f,9.f);
path.AddLine(12.f,9.f,17.f,11.f);
path.AddLine(17.f,11.f,12.f,13.f);
path.AddLine(12.f,13.f,10.f,18.f);
path.AddLine(10.f,18.f,8.f,13.f);
path.AddLine(8.f,13.f,3.f,11.f);
path.AddLine(3.f,11.f,8.f,9.f);
path.CloseFigure();
path.StartFigure();
path.AddLine(18.f,4.f,18.f,8.f);
path.StartFigure();
path.AddLine(16.f,6.f,20.f,6.f);
path.StartFigure();
path.AddLine(18.f,16.f,18.f,20.f);
path.StartFigure();
path.AddLine(16.f,18.f,20.f,18.f);
g.DrawPath(&pen,&path);}
break;}
default:break;}
g.Restore(saved);
}
}
