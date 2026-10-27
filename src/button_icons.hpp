#pragma once
#include <windows.h>
#include <gdiplus.h>
#include <algorithm>
// Lucide 1.8.0 (ISC / MIT). Exact vector outlines used by the approved preview.
// License and attribution: assets/Lucide-LICENSE.txt and THIRD_PARTY_NOTICES.txt.
namespace vamp::ui {
enum class ButtonIcon {None,Play,Pause,Square,Circle,Plus,Minus,X,ChevronLeft,ChevronRight,ChevronDown,ChevronUp,Maximize2,Undo2,Redo2,Pencil,Paintbrush,BoxSelect,Scissors,VolumeX,ZoomIn,Magnet,Save,FolderOpen,Repeat2,MoveHorizontal,Headphones,Power,Snowflake,ArrowUpRight,ListMusic,Piano,Grid3x3,Waypoints,Settings2,Ellipsis,GripVertical,AudioLines,SlidersHorizontal,Trash2,RefreshCw,Search,Eye,EyeOff,Ghost,Music2,Stamp,Library,Plug,Settings,Upload,Download,Eraser,Spline,PenLine,MousePointer2,ListFilter,ArrowUpToLine,ArrowDownToLine,Minimize2,Moon,FolderPlus,PlusCircle,Timer,Volume2};
inline void drawPreviewIcon(Gdiplus::Graphics&g,Gdiplus::RectF rect,ButtonIcon icon,COLORREF ink,float requested=15){
if(icon==ButtonIcon::None||rect.Width<=0||rect.Height<=0)return;
auto saved=g.Save();float size=std::min({requested,rect.Width,rect.Height});g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
g.TranslateTransform(rect.X+(rect.Width-size)*.5f,rect.Y+(rect.Height-size)*.5f);g.ScaleTransform(size/24,size/24);
Gdiplus::Pen pen(Gdiplus::Color(255,GetRValue(ink),GetGValue(ink),GetBValue(ink)),1.7f);pen.SetStartCap(Gdiplus::LineCapRound);pen.SetEndCap(Gdiplus::LineCapRound);pen.SetLineJoin(Gdiplus::LineJoinRound);
switch(icon){
case ButtonIcon::Play:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(5.f,5.f,4.99979f,4.28371f,5.38265f,3.622f,6.00375f,3.2652f);
path.AddBezier(6.00375f,3.2652f,6.62485f,2.90839f,7.38934f,2.91099f,8.008f,3.272f);
path.AddLine(8.008f,3.272f,20.005f,10.27f);
path.AddBezier(20.005f,10.27f,20.62114f,10.62752f,21.00062f,11.28578f,21.00124f,11.99814f);
path.AddBezier(21.00124f,11.99814f,21.00185f,12.71049f,20.62352f,13.36941f,20.008f,13.728f);
path.AddLine(20.008f,13.728f,8.008f,20.728f);
path.AddBezier(8.008f,20.728f,7.38934f,21.08901f,6.62485f,21.09161f,6.00375f,20.7348f);
path.AddBezier(6.00375f,20.7348f,5.38265f,20.378f,4.99979f,19.71629f,5.f,19.f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Pause:{
{Gdiplus::GraphicsPath path;
path.AddArc(14.f,3.f,2.f,2.f,180.f,90.f);
path.AddArc(17.f,3.f,2.f,2.f,270.f,90.f);
path.AddArc(17.f,19.f,2.f,2.f,0.f,90.f);
path.AddArc(14.f,19.f,2.f,2.f,90.f,90.f);
path.CloseFigure();g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.AddArc(5.f,3.f,2.f,2.f,180.f,90.f);
path.AddArc(8.f,3.f,2.f,2.f,270.f,90.f);
path.AddArc(8.f,19.f,2.f,2.f,0.f,90.f);
path.AddArc(5.f,19.f,2.f,2.f,90.f,90.f);
path.CloseFigure();g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Square:{
{Gdiplus::GraphicsPath path;
path.AddArc(3.f,3.f,4.f,4.f,180.f,90.f);
path.AddArc(17.f,3.f,4.f,4.f,270.f,90.f);
path.AddArc(17.f,17.f,4.f,4.f,0.f,90.f);
path.AddArc(3.f,17.f,4.f,4.f,90.f,90.f);
path.CloseFigure();g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Circle:{
g.DrawEllipse(&pen,2.f,2.f,20.f,20.f);
break;}
case ButtonIcon::Plus:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.f,12.f,19.f,12.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,5.f,12.f,19.f);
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
path.AddLine(15.f,18.f,9.f,12.f);
path.AddLine(9.f,12.f,15.f,6.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ChevronRight:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,18.f,15.f,12.f);
path.AddLine(15.f,12.f,9.f,6.f);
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
path.AddLine(18.f,15.f,12.f,9.f);
path.AddLine(12.f,9.f,6.f,15.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Maximize2:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(15.f,3.f,21.f,3.f);
path.AddLine(21.f,3.f,21.f,9.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(21.f,3.f,14.f,10.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,21.f,10.f,14.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,21.f,3.f,21.f);
path.AddLine(3.f,21.f,3.f,15.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Undo2:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,14.f,4.f,9.f);
path.AddLine(4.f,9.f,9.f,4.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,9.f,14.5f,9.f);
path.AddBezier(14.5f,9.f,17.53757f,9.f,20.f,11.46243f,20.f,14.5f);
path.AddBezier(20.f,14.5f,20.f,17.53757f,17.53757f,20.f,14.5f,20.f);
path.AddLine(14.5f,20.f,11.f,20.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Redo2:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(15.f,14.f,20.f,9.f);
path.AddLine(20.f,9.f,15.f,4.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(20.f,9.f,9.5f,9.f);
path.AddBezier(9.5f,9.f,6.46243f,9.f,4.f,11.46243f,4.f,14.5f);
path.AddBezier(4.f,14.5f,4.f,17.53757f,6.46243f,20.f,9.5f,20.f);
path.AddLine(9.5f,20.f,13.f,20.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Pencil:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(21.174f,6.812f,22.27498f,5.7113f,22.2752f,3.92648f,21.1745f,2.8255f);
path.AddBezier(21.1745f,2.8255f,20.0738f,1.72452f,18.28898f,1.7243f,17.188f,2.825f);
path.AddLine(17.188f,2.825f,3.842f,16.174f);
path.AddBezier(3.842f,16.174f,3.60982f,16.4055f,3.43811f,16.69053f,3.342f,17.004f);
path.AddLine(3.342f,17.004f,2.021f,21.356f);
path.AddBezier(2.021f,21.356f,1.96835f,21.5322f,2.01666f,21.72307f,2.1468f,21.853f);
path.AddBezier(2.1468f,21.853f,2.27693f,21.98293f,2.46789f,22.03094f,2.644f,21.978f);
path.AddLine(2.644f,21.978f,6.997f,20.658f);
path.AddBezier(6.997f,20.658f,7.31017f,20.56275f,7.59517f,20.39209f,7.827f,20.161f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(15.f,5.f,19.f,9.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Paintbrush:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(14.622f,17.897f,3.942f,14.984f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(18.376f,2.622f,18.91226f,2.08574f,19.69387f,1.87631f,20.4264f,2.0726f);
path.AddBezier(20.4264f,2.0726f,21.15894f,2.26888f,21.73112f,2.84106f,21.9274f,3.5736f);
path.AddBezier(21.9274f,3.5736f,22.12369f,4.30613f,21.91426f,5.08774f,21.378f,5.624f);
path.AddLine(21.378f,5.624f,17.36f,9.643f);
path.AddBezier(17.36f,9.643f,17.16481f,9.83825f,17.16481f,10.15475f,17.36f,10.35f);
path.AddLine(17.36f,10.35f,18.304f,11.294f);
path.AddBezier(18.304f,11.294f,19.24499f,12.23513f,19.24499f,13.76087f,18.304f,14.702f);
path.AddLine(18.304f,14.702f,17.36f,15.646f);
path.AddBezier(17.36f,15.646f,17.16475f,15.84119f,16.84825f,15.84119f,16.653f,15.646f);
path.AddLine(16.653f,15.646f,8.354f,7.348f);
path.AddBezier(8.354f,7.348f,8.15881f,7.15275f,8.15881f,6.83625f,8.354f,6.641f);
path.AddLine(8.354f,6.641f,9.298f,5.697f);
path.AddBezier(9.298f,5.697f,10.23913f,4.75601f,11.76487f,4.75601f,12.706f,5.697f);
path.AddLine(12.706f,5.697f,13.65f,6.641f);
path.AddBezier(13.65f,6.641f,13.84525f,6.83619f,14.16175f,6.83619f,14.357f,6.641f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(9.f,8.f,7.196f,10.71f,5.03f,11.46f,2.417f,11.948f);
path.AddBezier(2.417f,11.948f,2.24064f,11.9802f,2.09439f,12.10314f,2.03237f,12.27135f);
path.AddBezier(2.03237f,12.27135f,1.97034f,12.43956f,2.00176f,12.62801f,2.115f,12.767f);
path.AddLine(2.115f,12.767f,9.435f,21.65f);
path.AddBezier(9.435f,21.65f,9.74044f,21.97441f,10.22366f,22.05759f,10.62f,21.854f);
path.AddBezier(10.62f,21.854f,12.735f,20.405f,16.f,16.792f,16.f,15.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::BoxSelect:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(5.f,3.f,3.89543f,3.f,3.f,3.89543f,3.f,5.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(19.f,3.f,20.10457f,3.f,21.f,3.89543f,21.f,5.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(21.f,19.f,21.f,20.10457f,20.10457f,21.f,19.f,21.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(5.f,21.f,3.89543f,21.f,3.f,20.10457f,3.f,19.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,3.f,10.f,3.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,21.f,10.f,21.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(14.f,3.f,15.f,3.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(14.f,21.f,15.f,21.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,9.f,3.f,10.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(21.f,9.f,21.f,10.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,14.f,3.f,15.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(21.f,14.f,21.f,15.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Scissors:{
g.DrawEllipse(&pen,3.f,3.f,6.f,6.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(8.12f,8.12f,12.f,12.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(20.f,4.f,8.12f,15.88f);
g.DrawPath(&pen,&path);}
g.DrawEllipse(&pen,3.f,15.f,6.f,6.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(14.8f,14.8f,20.f,20.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::VolumeX:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(11.f,4.702f,10.99959f,4.41717f,10.82783f,4.16057f,10.56465f,4.05163f);
path.AddBezier(10.56465f,4.05163f,10.30148f,3.94268f,9.99861f,4.0028f,9.797f,4.204f);
path.AddLine(9.797f,4.204f,6.413f,7.587f);
path.AddBezier(6.413f,7.587f,6.14921f,7.85237f,5.79017f,8.0011f,5.416f,8.f);
path.AddLine(5.416f,8.f,3.f,8.f);
path.AddBezier(3.f,8.f,2.44772f,8.f,2.f,8.44772f,2.f,9.f);
path.AddLine(2.f,9.f,2.f,15.f);
path.AddBezier(2.f,15.f,2.f,15.55228f,2.44772f,16.f,3.f,16.f);
path.AddLine(3.f,16.f,5.416f,16.f);
path.AddBezier(5.416f,16.f,5.79017f,15.9989f,6.14921f,16.14763f,6.413f,16.413f);
path.AddLine(6.413f,16.413f,9.796f,19.797f);
path.AddBezier(9.796f,19.797f,9.99765f,19.99904f,10.30123f,20.05955f,10.56492f,19.95026f);
path.AddBezier(10.56492f,19.95026f,10.82862f,19.84097f,11.0004f,19.58345f,11.f,19.298f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
g.DrawLine(&pen,22.f,9.f,16.f,15.f);
g.DrawLine(&pen,16.f,9.f,22.f,15.f);
break;}
case ButtonIcon::ZoomIn:{
g.DrawEllipse(&pen,3.f,3.f,16.f,16.f);
g.DrawLine(&pen,21.f,21.f,16.65f,16.65f);
g.DrawLine(&pen,11.f,8.f,11.f,14.f);
g.DrawLine(&pen,8.f,11.f,14.f,11.f);
break;}
case ButtonIcon::Magnet:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,15.f,16.f,19.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(2.352f,10.648f,1.8815f,11.11857f,1.8815f,11.88143f,2.352f,12.352f);
path.AddLine(2.352f,12.352f,4.648f,14.648f);
path.AddBezier(4.648f,14.648f,5.11857f,15.1185f,5.88143f,15.1185f,6.352f,14.648f);
path.AddLine(6.352f,14.648f,12.381f,8.619f);
path.AddBezier(12.381f,8.619f,13.20943f,7.79057f,14.55257f,7.79057f,15.381f,8.619f);
path.AddBezier(15.381f,8.619f,16.20943f,9.44743f,16.20943f,10.79057f,15.381f,11.619f);
path.AddLine(15.381f,11.619f,9.352f,17.648f);
path.AddBezier(9.352f,17.648f,8.8815f,18.11857f,8.8815f,18.88143f,9.352f,19.352f);
path.AddLine(9.352f,19.352f,11.648f,21.648f);
path.AddBezier(11.648f,21.648f,12.11857f,22.1185f,12.88143f,22.1185f,13.352f,21.648f);
path.AddLine(13.352f,21.648f,19.717f,15.281f);
path.AddBezier(19.717f,15.281f,22.75429f,12.24316f,22.75384f,7.31829f,19.716f,4.281f);
path.AddBezier(19.716f,4.281f,16.67816f,1.24371f,11.75329f,1.24416f,8.716f,4.282f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.f,8.f,9.f,12.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Save:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(15.2f,3.f,15.72754f,3.00751f,16.23074f,3.22317f,16.6f,3.6f);
path.AddLine(16.6f,3.6f,20.4f,7.4f);
path.AddBezier(20.4f,7.4f,20.77683f,7.76926f,20.99249f,8.27246f,21.f,8.8f);
path.AddLine(21.f,8.8f,21.f,19.f);
path.AddBezier(21.f,19.f,21.f,20.10457f,20.10457f,21.f,19.f,21.f);
path.AddLine(19.f,21.f,5.f,21.f);
path.AddBezier(5.f,21.f,3.89543f,21.f,3.f,20.10457f,3.f,19.f);
path.AddLine(3.f,19.f,3.f,5.f);
path.AddBezier(3.f,5.f,3.f,3.89543f,3.89543f,3.f,5.f,3.f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(17.f,21.f,17.f,14.f);
path.AddBezier(17.f,14.f,17.f,13.44772f,16.55228f,13.f,16.f,13.f);
path.AddLine(16.f,13.f,8.f,13.f);
path.AddBezier(8.f,13.f,7.44772f,13.f,7.f,13.44772f,7.f,14.f);
path.AddLine(7.f,14.f,7.f,21.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(7.f,3.f,7.f,7.f);
path.AddBezier(7.f,7.f,7.f,7.55228f,7.44772f,8.f,8.f,8.f);
path.AddLine(8.f,8.f,15.f,8.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::FolderOpen:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,14.f,7.5f,11.1f);
path.AddBezier(7.5f,11.1f,7.83229f,10.44008f,8.50134f,10.01711f,9.24f,10.f);
path.AddLine(9.24f,10.f,20.f,10.f);
path.AddBezier(20.f,10.f,20.61919f,9.99891f,21.20397f,10.28468f,21.58357f,10.77387f);
path.AddBezier(21.58357f,10.77387f,21.96318f,11.26305f,22.0948f,11.90047f,21.94f,12.5f);
path.AddLine(21.94f,12.5f,20.4f,18.5f);
path.AddBezier(20.4f,18.5f,20.17076f,19.38793f,19.36702f,20.00619f,18.45f,20.f);
path.AddLine(18.45f,20.f,4.f,20.f);
path.AddBezier(4.f,20.f,2.89543f,20.f,2.f,19.10457f,2.f,18.f);
path.AddLine(2.f,18.f,2.f,5.f);
path.AddBezier(2.f,5.f,2.f,3.89543f,2.89543f,3.f,4.f,3.f);
path.AddLine(4.f,3.f,7.9f,3.f);
path.AddBezier(7.9f,3.f,8.57967f,2.99334f,9.2162f,3.33232f,9.59f,3.9f);
path.AddLine(9.59f,3.9f,10.4f,5.1f);
path.AddBezier(10.4f,5.1f,10.76992f,5.66172f,11.39741f,5.99989f,12.07f,6.f);
path.AddLine(12.07f,6.f,18.f,6.f);
path.AddBezier(18.f,6.f,19.10457f,6.f,20.f,6.89543f,20.f,8.f);
path.AddLine(20.f,8.f,20.f,10.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Repeat2:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(2.f,9.f,5.f,6.f);
path.AddLine(5.f,6.f,8.f,9.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(13.f,18.f,7.f,18.f);
path.AddBezier(7.f,18.f,5.89543f,18.f,5.f,17.10457f,5.f,16.f);
path.AddLine(5.f,16.f,5.f,6.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(22.f,15.f,19.f,18.f);
path.AddLine(19.f,18.f,16.f,15.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(11.f,6.f,17.f,6.f);
path.AddBezier(17.f,6.f,18.10457f,6.f,19.f,6.89543f,19.f,8.f);
path.AddLine(19.f,8.f,19.f,18.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::MoveHorizontal:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(18.f,8.f,22.f,12.f);
path.AddLine(22.f,12.f,18.f,16.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(2.f,12.f,22.f,12.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,8.f,2.f,12.f);
path.AddLine(2.f,12.f,6.f,16.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Headphones:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,14.f,6.f,14.f);
path.AddBezier(6.f,14.f,7.10457f,14.f,8.f,14.89543f,8.f,16.f);
path.AddLine(8.f,16.f,8.f,19.f);
path.AddBezier(8.f,19.f,8.f,20.10457f,7.10457f,21.f,6.f,21.f);
path.AddLine(6.f,21.f,5.f,21.f);
path.AddBezier(5.f,21.f,3.89543f,21.f,3.f,20.10457f,3.f,19.f);
path.AddLine(3.f,19.f,3.f,12.f);
path.AddBezier(3.f,12.f,3.f,7.02944f,7.02944f,3.f,12.f,3.f);
path.AddBezier(12.f,3.f,16.97056f,3.f,21.f,7.02944f,21.f,12.f);
path.AddLine(21.f,12.f,21.f,19.f);
path.AddBezier(21.f,19.f,21.f,20.10457f,20.10457f,21.f,19.f,21.f);
path.AddLine(19.f,21.f,18.f,21.f);
path.AddBezier(18.f,21.f,16.89543f,21.f,16.f,20.10457f,16.f,19.f);
path.AddLine(16.f,19.f,16.f,16.f);
path.AddBezier(16.f,16.f,16.f,14.89543f,16.89543f,14.f,18.f,14.f);
path.AddLine(18.f,14.f,21.f,14.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Power:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,2.f,12.f,12.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(18.4f,6.6f,21.90858f,10.10987f,21.91382f,15.79751f,18.41171f,19.31384f);
path.AddBezier(18.41171f,19.31384f,14.90961f,22.83017f,9.222f,22.84798f,5.69793f,19.35366f);
path.AddBezier(5.69793f,19.35366f,2.17387f,15.85934f,2.14348f,10.17178f,5.63f,6.64f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Snowflake:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(10.f,20.f,8.75f,17.5f);
path.AddLine(8.75f,17.5f,6.f,18.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(10.f,4.f,8.75f,6.5f);
path.AddLine(8.75f,6.5f,6.f,6.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(14.f,20.f,15.25f,17.5f);
path.AddLine(15.25f,17.5f,18.f,18.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(14.f,4.f,15.25f,6.5f);
path.AddLine(15.25f,6.5f,18.f,6.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(17.f,21.f,14.f,15.f);
path.AddLine(14.f,15.f,10.f,15.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(17.f,3.f,14.f,9.f);
path.AddLine(14.f,9.f,15.5f,12.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(2.f,12.f,8.5f,12.f);
path.AddLine(8.5f,12.f,10.f,9.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(20.f,10.f,18.5f,12.f);
path.AddLine(18.5f,12.f,20.f,14.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(22.f,12.f,15.5f,12.f);
path.AddLine(15.5f,12.f,14.f,15.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,10.f,5.5f,12.f);
path.AddLine(5.5f,12.f,4.f,14.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(7.f,21.f,10.f,15.f);
path.AddLine(10.f,15.f,8.5f,12.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(7.f,3.f,10.f,9.f);
path.AddLine(10.f,9.f,14.f,9.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ArrowUpRight:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(7.f,7.f,17.f,7.f);
path.AddLine(17.f,7.f,17.f,17.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(7.f,17.f,17.f,7.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ListMusic:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(16.f,5.f,3.f,5.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(11.f,12.f,3.f,12.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(11.f,19.f,3.f,19.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(21.f,16.f,21.f,5.f);
g.DrawPath(&pen,&path);}
g.DrawEllipse(&pen,15.f,13.f,6.f,6.f);
break;}
case ButtonIcon::Piano:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(18.5f,8.f,17.1f,8.f,15.9f,7.2f,15.3f,6.f);
path.AddBezier(15.3f,6.f,14.12467f,2.74034f,10.70579f,0.86619f,7.32563f,1.62863f);
path.AddBezier(7.32563f,1.62863f,3.94547f,2.39107f,1.6622f,5.55142f,2.f,9.f);
path.AddLine(2.f,9.f,2.f,20.f);
path.AddBezier(2.f,20.f,2.f,21.10457f,2.89543f,22.f,4.f,22.f);
path.AddLine(4.f,22.f,20.f,22.f);
path.AddBezier(20.f,22.f,21.10457f,22.f,22.f,21.10457f,22.f,20.f);
path.AddLine(22.f,20.f,22.f,11.5f);
path.AddBezier(22.f,11.5f,22.f,9.6f,20.4f,8.f,18.5f,8.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(2.f,14.f,22.f,14.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,14.f,6.f,18.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(10.f,14.f,10.f,18.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(14.f,14.f,14.f,18.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(18.f,14.f,18.f,18.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Grid3x3:{
{Gdiplus::GraphicsPath path;
path.AddArc(3.f,3.f,4.f,4.f,180.f,90.f);
path.AddArc(17.f,3.f,4.f,4.f,270.f,90.f);
path.AddArc(17.f,17.f,4.f,4.f,0.f,90.f);
path.AddArc(3.f,17.f,4.f,4.f,90.f,90.f);
path.CloseFigure();g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,9.f,21.f,9.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,15.f,21.f,15.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,3.f,9.f,21.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(15.f,3.f,15.f,21.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Waypoints:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(10.586f,5.414f,5.414f,10.586f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(18.586f,13.414f,13.414f,18.586f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,12.f,18.f,12.f);
g.DrawPath(&pen,&path);}
g.DrawEllipse(&pen,10.f,18.f,4.f,4.f);
g.DrawEllipse(&pen,10.f,2.f,4.f,4.f);
g.DrawEllipse(&pen,18.f,10.f,4.f,4.f);
g.DrawEllipse(&pen,2.f,10.f,4.f,4.f);
break;}
case ButtonIcon::Settings2:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(14.f,17.f,5.f,17.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(19.f,7.f,10.f,7.f);
g.DrawPath(&pen,&path);}
g.DrawEllipse(&pen,14.f,14.f,6.f,6.f);
g.DrawEllipse(&pen,4.f,4.f,6.f,6.f);
break;}
case ButtonIcon::Ellipsis:{
g.DrawEllipse(&pen,11.f,11.f,2.f,2.f);
g.DrawEllipse(&pen,18.f,11.f,2.f,2.f);
g.DrawEllipse(&pen,4.f,11.f,2.f,2.f);
break;}
case ButtonIcon::GripVertical:{
g.DrawEllipse(&pen,8.f,11.f,2.f,2.f);
g.DrawEllipse(&pen,8.f,4.f,2.f,2.f);
g.DrawEllipse(&pen,8.f,18.f,2.f,2.f);
g.DrawEllipse(&pen,14.f,11.f,2.f,2.f);
g.DrawEllipse(&pen,14.f,4.f,2.f,2.f);
g.DrawEllipse(&pen,14.f,18.f,2.f,2.f);
break;}
case ButtonIcon::AudioLines:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(2.f,10.f,2.f,13.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,6.f,6.f,17.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(10.f,3.f,10.f,21.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(14.f,8.f,14.f,15.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(18.f,5.f,18.f,18.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(22.f,10.f,22.f,13.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::SlidersHorizontal:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(10.f,5.f,3.f,5.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,19.f,3.f,19.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(14.f,3.f,14.f,7.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(16.f,17.f,16.f,21.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(21.f,12.f,12.f,12.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(21.f,19.f,16.f,19.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(21.f,5.f,14.f,5.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(8.f,10.f,8.f,14.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(8.f,12.f,3.f,12.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Trash2:{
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
path.AddLine(19.f,6.f,19.f,20.f);
path.AddBezier(19.f,20.f,19.f,21.10457f,18.10457f,22.f,17.f,22.f);
path.AddLine(17.f,22.f,7.f,22.f);
path.AddBezier(7.f,22.f,5.89543f,22.f,5.f,21.10457f,5.f,20.f);
path.AddLine(5.f,20.f,5.f,6.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,6.f,21.f,6.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(8.f,6.f,8.f,4.f);
path.AddBezier(8.f,4.f,8.f,2.89543f,8.89543f,2.f,10.f,2.f);
path.AddLine(10.f,2.f,14.f,2.f);
path.AddBezier(14.f,2.f,15.10457f,2.f,16.f,2.89543f,16.f,4.f);
path.AddLine(16.f,4.f,16.f,6.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::RefreshCw:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(3.f,12.f,3.f,7.02944f,7.02944f,3.f,12.f,3.f);
path.AddBezier(12.f,3.f,14.51605f,3.00947f,16.93103f,3.99122f,18.74f,5.74f);
path.AddLine(18.74f,5.74f,21.f,8.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(21.f,3.f,21.f,8.f);
path.AddLine(21.f,8.f,16.f,8.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(21.f,12.f,21.f,16.97056f,16.97056f,21.f,12.f,21.f);
path.AddBezier(12.f,21.f,9.48395f,20.99053f,7.06897f,20.00878f,5.26f,18.26f);
path.AddLine(5.26f,18.26f,3.f,16.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(8.f,16.f,3.f,16.f);
path.AddLine(3.f,16.f,3.f,21.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Search:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(21.f,21.f,16.66f,16.66f);
g.DrawPath(&pen,&path);}
g.DrawEllipse(&pen,3.f,3.f,16.f,16.f);
break;}
case ButtonIcon::Eye:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(2.062f,12.348f,1.97866f,12.12348f,1.97866f,11.87652f,2.062f,11.652f);
path.AddBezier(2.062f,11.652f,3.72202f,7.62691f,7.64603f,5.00062f,12.f,5.00062f);
path.AddBezier(12.f,5.00062f,16.35397f,5.00062f,20.27798f,7.62691f,21.938f,11.652f);
path.AddBezier(21.938f,11.652f,22.02134f,11.87652f,22.02134f,12.12348f,21.938f,12.348f);
path.AddBezier(21.938f,12.348f,20.27798f,16.37309f,16.35397f,18.99938f,12.f,18.99938f);
path.AddBezier(12.f,18.99938f,7.64603f,18.99938f,3.72202f,16.37309f,2.062f,12.348f);
g.DrawPath(&pen,&path);}
g.DrawEllipse(&pen,9.f,9.f,6.f,6.f);
break;}
case ButtonIcon::EyeOff:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(10.733f,5.076f,15.52014f,4.50551f,20.10117f,7.19362f,21.938f,11.651f);
path.AddBezier(21.938f,11.651f,22.02134f,11.87552f,22.02134f,12.12248f,21.938f,12.347f);
path.AddBezier(21.938f,12.347f,21.5705f,13.238f,21.08481f,14.07551f,20.494f,14.837f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(14.084f,14.158f,12.90686f,15.29492f,11.03575f,15.27866f,9.87854f,14.12146f);
path.AddBezier(9.87854f,14.12146f,8.72134f,12.96425f,8.70508f,11.09314f,9.842f,9.916f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(17.479f,17.499f,14.79491f,19.08895f,11.55251f,19.43448f,8.59363f,18.44588f);
path.AddBezier(8.59363f,18.44588f,5.63475f,17.45729f,3.25127f,15.23208f,2.062f,12.348f);
path.AddBezier(2.062f,12.348f,1.97866f,12.12348f,1.97866f,11.87652f,2.062f,11.652f);
path.AddBezier(2.062f,11.652f,2.94863f,9.50186f,4.50867f,7.69725f,6.508f,6.509f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(2.f,2.f,22.f,22.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Ghost:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,10.f,9.01f,10.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(15.f,10.f,15.01f,10.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(12.f,2.f,7.58172f,2.f,4.f,5.58172f,4.f,10.f);
path.AddLine(4.f,10.f,4.f,22.f);
path.AddLine(4.f,22.f,7.f,19.f);
path.AddLine(7.f,19.f,9.5f,21.5f);
path.AddLine(9.5f,21.5f,12.f,19.f);
path.AddLine(12.f,19.f,14.5f,21.5f);
path.AddLine(14.5f,21.5f,17.f,19.f);
path.AddLine(17.f,19.f,20.f,22.f);
path.AddLine(20.f,22.f,20.f,10.f);
path.AddBezier(20.f,10.f,20.f,5.58172f,16.41828f,2.f,12.f,2.f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Music2:{
g.DrawEllipse(&pen,4.f,14.f,8.f,8.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,18.f,12.f,2.f);
path.AddLine(12.f,2.f,19.f,6.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Stamp:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(14.f,13.f,14.f,8.5f);
path.AddBezier(14.f,8.5f,14.f,7.f,15.f,7.f,15.f,5.f);
path.AddBezier(15.f,5.f,15.f,3.34315f,13.65685f,2.f,12.f,2.f);
path.AddBezier(12.f,2.f,10.34315f,2.f,9.f,3.34315f,9.f,5.f);
path.AddBezier(9.f,5.f,9.f,7.f,10.f,7.f,10.f,8.5f);
path.AddLine(10.f,8.5f,10.f,13.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(20.f,15.5f,20.f,14.11929f,18.88071f,13.f,17.5f,13.f);
path.AddLine(17.5f,13.f,6.5f,13.f);
path.AddBezier(6.5f,13.f,5.11929f,13.f,4.f,14.11929f,4.f,15.5f);
path.AddLine(4.f,15.5f,4.f,17.f);
path.AddBezier(4.f,17.f,4.f,17.55228f,4.44772f,18.f,5.f,18.f);
path.AddLine(5.f,18.f,19.f,18.f);
path.AddBezier(19.f,18.f,19.55228f,18.f,20.f,17.55228f,20.f,17.f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.f,22.f,19.f,22.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Library:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(16.f,6.f,20.f,20.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,6.f,12.f,20.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(8.f,8.f,8.f,20.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,4.f,4.f,20.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Plug:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,22.f,12.f,17.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(15.f,8.f,15.f,2.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(17.f,8.f,17.55228f,8.f,18.f,8.44772f,18.f,9.f);
path.AddLine(18.f,9.f,18.f,13.f);
path.AddBezier(18.f,13.f,18.f,15.20914f,16.20914f,17.f,14.f,17.f);
path.AddLine(14.f,17.f,10.f,17.f);
path.AddBezier(10.f,17.f,7.79086f,17.f,6.f,15.20914f,6.f,13.f);
path.AddLine(6.f,13.f,6.f,9.f);
path.AddBezier(6.f,9.f,6.f,8.44772f,6.44772f,8.f,7.f,8.f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,8.f,9.f,2.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Settings:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(9.671f,4.136f,9.78517f,2.93484f,10.79393f,2.01743f,12.0005f,2.01743f);
path.AddBezier(12.0005f,2.01743f,13.20707f,2.01743f,14.21583f,2.93484f,14.33f,4.136f);
path.AddBezier(14.33f,4.136f,14.39721f,4.89594f,14.83066f,5.57541f,15.49146f,5.95668f);
path.AddBezier(15.49146f,5.95668f,16.15227f,6.33795f,16.95745f,6.37315f,17.649f,6.051f);
path.AddBezier(17.649f,6.051f,18.74525f,5.55329f,20.04025f,5.96863f,20.64252f,7.0111f);
path.AddBezier(20.64252f,7.0111f,21.24479f,8.05357f,20.95775f,9.38291f,19.979f,10.084f);
path.AddBezier(19.979f,10.084f,19.3547f,10.52205f,18.98305f,11.23685f,18.98305f,11.9995f);
path.AddBezier(18.98305f,11.9995f,18.98305f,12.76215f,19.3547f,13.47695f,19.979f,13.915f);
path.AddBezier(19.979f,13.915f,20.95775f,14.61609f,21.24479f,15.94543f,20.64252f,16.9879f);
path.AddBezier(20.64252f,16.9879f,20.04025f,18.03037f,18.74525f,18.44571f,17.649f,17.948f);
path.AddBezier(17.649f,17.948f,16.95745f,17.62585f,16.15227f,17.66105f,15.49146f,18.04232f);
path.AddBezier(15.49146f,18.04232f,14.83066f,18.42359f,14.39721f,19.10306f,14.33f,19.863f);
path.AddBezier(14.33f,19.863f,14.21583f,21.06416f,13.20707f,21.98157f,12.0005f,21.98157f);
path.AddBezier(12.0005f,21.98157f,10.79393f,21.98157f,9.78517f,21.06416f,9.671f,19.863f);
path.AddBezier(9.671f,19.863f,9.60391f,19.10278f,9.17032f,18.42304f,8.50923f,18.04172f);
path.AddBezier(8.50923f,18.04172f,7.84815f,17.66041f,7.04265f,17.62543f,6.351f,17.948f);
path.AddBezier(6.351f,17.948f,5.25475f,18.44571f,3.95975f,18.03037f,3.35748f,16.9879f);
path.AddBezier(3.35748f,16.9879f,2.75521f,15.94543f,3.04225f,14.61609f,4.021f,13.915f);
path.AddBezier(4.021f,13.915f,4.6453f,13.47695f,5.01695f,12.76215f,5.01695f,11.9995f);
path.AddBezier(5.01695f,11.9995f,5.01695f,11.23685f,4.6453f,10.52205f,4.021f,10.084f);
path.AddBezier(4.021f,10.084f,3.04368f,9.3826f,2.7574f,8.05445f,3.35898f,7.01271f);
path.AddBezier(3.35898f,7.01271f,3.96057f,5.97098f,5.25401f,5.55509f,6.35f,6.051f);
path.AddBezier(6.35f,6.051f,7.04155f,6.37315f,7.84673f,6.33795f,8.50754f,5.95668f);
path.AddBezier(8.50754f,5.95668f,9.16834f,5.57541f,9.60179f,4.89594f,9.669f,4.136f);
g.DrawPath(&pen,&path);}
g.DrawEllipse(&pen,9.f,9.f,6.f,6.f);
break;}
case ButtonIcon::Upload:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,3.f,12.f,15.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(17.f,8.f,12.f,3.f);
path.AddLine(12.f,3.f,7.f,8.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(21.f,15.f,21.f,19.f);
path.AddBezier(21.f,19.f,21.f,20.10457f,20.10457f,21.f,19.f,21.f);
path.AddLine(19.f,21.f,5.f,21.f);
path.AddBezier(5.f,21.f,3.89543f,21.f,3.f,20.10457f,3.f,19.f);
path.AddLine(3.f,19.f,3.f,15.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Download:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,15.f,12.f,3.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(21.f,15.f,21.f,19.f);
path.AddBezier(21.f,19.f,21.f,20.10457f,20.10457f,21.f,19.f,21.f);
path.AddLine(19.f,21.f,5.f,21.f);
path.AddBezier(5.f,21.f,3.89543f,21.f,3.f,20.10457f,3.f,19.f);
path.AddLine(3.f,19.f,3.f,15.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(7.f,10.f,12.f,15.f);
path.AddLine(12.f,15.f,17.f,10.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Eraser:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(21.f,21.f,8.f,21.f);
path.AddBezier(8.f,21.f,7.46739f,21.00122f,6.95629f,20.78994f,6.58f,20.413f);
path.AddLine(6.58f,20.413f,2.586f,16.414f);
path.AddBezier(2.586f,16.414f,1.80524f,15.633f,1.80524f,14.367f,2.586f,13.586f);
path.AddLine(2.586f,13.586f,12.586f,3.586f);
path.AddBezier(12.586f,3.586f,12.9611f,3.21075f,13.46993f,2.99993f,14.0005f,2.99993f);
path.AddBezier(14.0005f,2.99993f,14.53107f,2.99993f,15.0399f,3.21075f,15.415f,3.586f);
path.AddLine(15.415f,3.586f,21.414f,9.586f);
path.AddBezier(21.414f,9.586f,22.19476f,10.367f,22.19476f,11.633f,21.414f,12.414f);
path.AddLine(21.414f,12.414f,12.834f,21.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.082f,11.09f,13.91f,19.918f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Spline:{
g.DrawEllipse(&pen,17.f,3.f,4.f,4.f);
g.DrawEllipse(&pen,3.f,17.f,4.f,4.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(5.f,17.f,5.f,10.37258f,10.37258f,5.f,17.f,5.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::PenLine:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(13.f,21.f,21.f,21.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(21.174f,6.812f,22.27498f,5.7113f,22.2752f,3.92648f,21.1745f,2.8255f);
path.AddBezier(21.1745f,2.8255f,20.0738f,1.72452f,18.28898f,1.7243f,17.188f,2.825f);
path.AddLine(17.188f,2.825f,3.842f,16.174f);
path.AddBezier(3.842f,16.174f,3.60982f,16.4055f,3.43811f,16.69053f,3.342f,17.004f);
path.AddLine(3.342f,17.004f,2.021f,21.356f);
path.AddBezier(2.021f,21.356f,1.96835f,21.5322f,2.01666f,21.72307f,2.1468f,21.853f);
path.AddBezier(2.1468f,21.853f,2.27693f,21.98293f,2.46789f,22.03094f,2.644f,21.978f);
path.AddLine(2.644f,21.978f,6.997f,20.658f);
path.AddBezier(6.997f,20.658f,7.31017f,20.56275f,7.59517f,20.39209f,7.827f,20.161f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::MousePointer2:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(4.037f,4.688f,3.95624f,4.50162f,3.99754f,4.28481f,4.14118f,4.14118f);
path.AddBezier(4.14118f,4.14118f,4.28481f,3.99754f,4.50162f,3.95624f,4.688f,4.037f);
path.AddLine(4.688f,4.037f,20.688f,10.537f);
path.AddBezier(20.688f,10.537f,20.88753f,10.61829f,21.01255f,10.81826f,20.99825f,11.03324f);
path.AddBezier(20.99825f,11.03324f,20.98395f,11.24821f,20.83354f,11.42986f,20.625f,11.484f);
path.AddLine(20.625f,11.484f,14.501f,13.064f);
path.AddBezier(14.501f,13.064f,13.79633f,13.24516f,13.24563f,13.79471f,13.063f,14.499f);
path.AddLine(13.063f,14.499f,11.484f,20.625f);
path.AddBezier(11.484f,20.625f,11.42986f,20.83354f,11.24821f,20.98395f,11.03324f,20.99825f);
path.AddBezier(11.03324f,20.99825f,10.81826f,21.01255f,10.61829f,20.88753f,10.537f,20.688f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ListFilter:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(2.f,5.f,22.f,5.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,12.f,18.f,12.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,19.f,15.f,19.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ArrowUpToLine:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(5.f,3.f,19.f,3.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(18.f,13.f,12.f,7.f);
path.AddLine(12.f,7.f,6.f,13.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,7.f,12.f,21.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::ArrowDownToLine:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,17.f,12.f,3.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(6.f,11.f,12.f,17.f);
path.AddLine(12.f,17.f,18.f,11.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(19.f,21.f,5.f,21.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Minimize2:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(14.f,10.f,21.f,3.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(20.f,10.f,14.f,10.f);
path.AddLine(14.f,10.f,14.f,4.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(3.f,21.f,10.f,14.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(4.f,14.f,10.f,14.f);
path.AddLine(10.f,14.f,10.f,20.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Moon:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(20.985f,12.486f,20.72386f,17.3235f,16.68038f,21.08633f,11.83662f,20.99942f);
path.AddBezier(11.83662f,20.99942f,6.99286f,20.9125f,3.08698f,17.00703f,2.99955f,12.16328f);
path.AddBezier(2.99955f,12.16328f,2.91213f,7.31953f,6.67453f,3.27565f,11.512f,3.014f);
path.AddBezier(11.512f,3.014f,11.917f,2.992f,12.129f,3.474f,11.914f,3.817f);
path.AddBezier(11.914f,3.817f,10.43319f,6.18626f,10.7837f,9.26405f,12.75932f,11.23968f);
path.AddBezier(12.75932f,11.23968f,14.73495f,13.2153f,17.81274f,13.56581f,20.182f,12.085f);
path.AddBezier(20.182f,12.085f,20.526f,11.87f,21.007f,12.081f,20.985f,12.486f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::FolderPlus:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,10.f,12.f,16.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(9.f,13.f,15.f,13.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(20.f,20.f,21.10457f,20.f,22.f,19.10457f,22.f,18.f);
path.AddLine(22.f,18.f,22.f,8.f);
path.AddBezier(22.f,8.f,22.f,6.89543f,21.10457f,6.f,20.f,6.f);
path.AddLine(20.f,6.f,12.1f,6.f);
path.AddBezier(12.1f,6.f,11.42033f,6.00666f,10.7838f,5.66768f,10.41f,5.1f);
path.AddLine(10.41f,5.1f,9.6f,3.9f);
path.AddBezier(9.6f,3.9f,9.23008f,3.33828f,8.60259f,3.00011f,7.93f,3.f);
path.AddLine(7.93f,3.f,4.f,3.f);
path.AddBezier(4.f,3.f,2.89543f,3.f,2.f,3.89543f,2.f,5.f);
path.AddLine(2.f,5.f,2.f,18.f);
path.AddBezier(2.f,18.f,2.f,19.10457f,2.89543f,20.f,4.f,20.f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::PlusCircle:{
g.DrawEllipse(&pen,2.f,2.f,20.f,20.f);
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(8.f,12.f,16.f,12.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddLine(12.f,8.f,12.f,16.f);
g.DrawPath(&pen,&path);}
break;}
case ButtonIcon::Timer:{
g.DrawLine(&pen,10.f,2.f,14.f,2.f);
g.DrawLine(&pen,12.f,14.f,15.f,11.f);
g.DrawEllipse(&pen,4.f,6.f,16.f,16.f);
break;}
case ButtonIcon::Volume2:{
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(11.f,4.702f,10.99959f,4.41717f,10.82783f,4.16057f,10.56465f,4.05163f);
path.AddBezier(10.56465f,4.05163f,10.30148f,3.94268f,9.99861f,4.0028f,9.797f,4.204f);
path.AddLine(9.797f,4.204f,6.413f,7.587f);
path.AddBezier(6.413f,7.587f,6.14921f,7.85237f,5.79017f,8.0011f,5.416f,8.f);
path.AddLine(5.416f,8.f,3.f,8.f);
path.AddBezier(3.f,8.f,2.44772f,8.f,2.f,8.44772f,2.f,9.f);
path.AddLine(2.f,9.f,2.f,15.f);
path.AddBezier(2.f,15.f,2.f,15.55228f,2.44772f,16.f,3.f,16.f);
path.AddLine(3.f,16.f,5.416f,16.f);
path.AddBezier(5.416f,16.f,5.79017f,15.9989f,6.14921f,16.14763f,6.413f,16.413f);
path.AddLine(6.413f,16.413f,9.796f,19.797f);
path.AddBezier(9.796f,19.797f,9.99765f,19.99904f,10.30123f,20.05955f,10.56492f,19.95026f);
path.AddBezier(10.56492f,19.95026f,10.82862f,19.84097f,11.0004f,19.58345f,11.f,19.298f);
path.CloseFigure();
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(16.f,9.f,17.33333f,10.77778f,17.33333f,13.22222f,16.f,15.f);
g.DrawPath(&pen,&path);}
{Gdiplus::GraphicsPath path;
path.StartFigure();
path.AddBezier(19.364f,18.364f,21.05185f,16.67617f,22.00008f,14.38697f,22.00008f,12.f);
path.AddBezier(22.00008f,12.f,22.00008f,9.61303f,21.05185f,7.32383f,19.364f,5.636f);
g.DrawPath(&pen,&path);}
break;}
default:break;}
g.Restore(saved);
}
}
