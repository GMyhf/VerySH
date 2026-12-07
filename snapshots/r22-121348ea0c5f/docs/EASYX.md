# EasyX 脚本接口

后端为官方 EasyX 26.9.25，使用项目本地下载的官方 MSVC 2015+ x86/x64 静态库，按目标独立构建。窗口与 HDC 句柄使用 Long。
原有 `initg`、`closeg`、`colorpoint`、`clearcolor`、`clearg`、`makergbcolor` 六个名称继续可用。

语言仍使用 Bool、Char、Int、Double、String。IMAGE、POINT 列表、RECT、LOGFONT、LINESTYLE、FILLSTYLE、ExMessage、MOUSEMSG、HRGN 和缓冲区通过 Int 句柄操作。
句柄由 teasyx 拥有，用 ReleaseObject 显式释放；closegraph、closeg 或 DLL 卸载会在关闭 SDK 上下文前释放所有剩余对象，并使这些句柄失效。
0 在图像参数中表示屏幕；有些要求实际 IMAGE 的函数不接受 0。缓冲区会保留对应 IMAGE；屏幕缓冲区在窗口关闭或重新初始化后失效。
快照对象修改后需调用对应 setter 生效。消息字段只应按 message 类型读取。GetHWnd/GetImageHDC 返回借用的 Win32 句柄，不属于受管理对象，不能传给 ReleaseObject。

C++ 的默认参数和重载通过基本名称与 `_ex`、`_full`、`_object` 等明确名称提供，参数数量固定；下表列出实际签名。
原生 void 函数的 Bool 返回值按原插件约定为 False，应忽略；旧六个函数保留原有结果约定。下表示例假定已加载 console 和 teasyx，并初始化绘图设备。
颜色参数使用 Windows COLORREF（0x00BBGGRR）；GetImageBuffer 的原始 DWORD 像素为 0x00RRGGBB。
函数、参数说明和原生类型也可以离线查询：`vwtcc --help teasyx circle` 或 `Do Call Help ( & "circle" )`。

## 示例

```text
Prefix
Do Call Load ( & "teasyx" )
Do Call initg ( 320 240 )
Do Call setfillcolor ( Call RGB ( 255 0 0 ) )
Do Call solidcircle ( 160 120 40 )
Do Call saveimage ( & "circle.png" 0 )
Do Call closeg ()
Exit
```

## 类型与字段

- RECT：left、top、right、bottom。
- LINESTYLE：style、thickness、count（只读）；LineStyleBuffer/LineStyleSetPattern 读写自定义线型。
- FILLSTYLE：style、hatch；FillStyleImage 返回图案 IMAGE 的副本。
- LOGFONT：height、width、escapement、orientation、weight、italic、underline、strikeout、charset、outprecision、clipprecision、quality、pitchandfamily；GetFontFace/SetFontFace 管理字体名。
- ExMessage：message、x、y、wheel、ctrl、shift、lbutton、mbutton、rbutton、vkcode、scancode、extended、prevdown、ch、wParam、lParam。
- MOUSEMSG：message、x、y、wheel、ctrl、shift、lbutton、mbutton、rbutton。
- CreatePoints/SetPoint 管理 POINT 列表；CreateBuffer/BufferGet/BufferSet 管理 DWORD 数组。
- SDK 的颜色、线型、填充、消息、光栅操作等常量在 Load 后注册。形如 CROSS_FILL 的旧复合填充宏通过 LegacyFillStyle("CROSS_FILL") 设置。

## 接口清单

| 脚本函数 | 参数类型 → 返回类型 | 说明 |
|---|---|---|
| `loadimage_resource_ids` | Int, Int, Int, Int, Int, Bool → Int | loadimage_resource_ids(image,typeId,nameId,width,height,resize): Win32 integer resource identifiers. |
| `loadimage_resource_type_id` | Int, Int, String, Int, Int, Bool → Int | loadimage_resource_type_id(image,typeId,name,width,height,resize). |
| `loadimage_resource_name_id` | Int, String, Int, Int, Int, Bool → Int | loadimage_resource_name_id(image,type,nameId,width,height,resize). |
| `initgraph` | Int, Int → Int | initgraph(width,height) -> window handle; preserves the console. |
| `initgraph_ex` | Int, Int, Int → Int | initgraph_ex(width,height,flags) -> window handle. |
| `closegraph` | 无 → Bool | closegraph(): release this graphics session's managed objects, then close the graphics window. Handles from the closed session become invalid. |
| `cleardevice` | 无 → Bool | cleardevice(). Example: Do Call cleardevice () |
| `clearcliprgn` | 无 → Bool | clearcliprgn(). Example: Do Call clearcliprgn () |
| `setorigin` | Int, Int → Bool | setorigin(x, y). Example: Do Call setorigin ( 0 0 ) |
| `setaspectratio` | Double, Double → Bool | setaspectratio(xasp, yasp). Example: Do Call setaspectratio ( 1.0 1.0 ) |
| `setrop2` | Int → Bool | setrop2(mode). Example: Do Call setrop2 ( R2_COPYPEN ) |
| `setpolyfillmode` | Int → Bool | setpolyfillmode(mode). Example: Do Call setpolyfillmode ( WINDING ) |
| `graphdefaults` | 无 → Bool | graphdefaults(). Example: Do Call graphdefaults () |
| `setlinecolor` | Int → Bool | setlinecolor(color). Example: Do Call setlinecolor ( Call RGB ( 255 0 0 ) ) |
| `settextcolor` | Int → Bool | settextcolor(color). Example: Do Call settextcolor ( Call RGB ( 255 0 0 ) ) |
| `setfillcolor` | Int → Bool | setfillcolor(color). Example: Do Call setfillcolor ( Call RGB ( 255 0 0 ) ) |
| `setbkcolor` | Int → Bool | setbkcolor(color). Example: Do Call setbkcolor ( Call RGB ( 255 0 0 ) ) |
| `setbkmode` | Int → Bool | setbkmode(mode). Example: Do Call setbkmode ( OPAQUE ) |
| `putpixel` | Int, Int, Int → Bool | putpixel(x, y, color). Example: Do Call putpixel ( 0 0 Call RGB ( 255 0 0 ) ) |
| `line` | Int, Int, Int, Int → Bool | line(x1, y1, x2, y2). Example: Do Call line ( 0 0 100 100 ) |
| `BeginBatchDraw` | 无 → Bool | BeginBatchDraw(). Example: Do Call BeginBatchDraw () |
| `FlushBatchDraw` | 无 → Bool | FlushBatchDraw(). Example: Do Call FlushBatchDraw () |
| `EndBatchDraw` | 无 → Bool | EndBatchDraw(). Example: Do Call EndBatchDraw () |
| `setcapture` | 无 → Bool | setcapture(). Example: Do Call setcapture () |
| `releasecapture` | 无 → Bool | releasecapture(). Example: Do Call releasecapture () |
| `getrop2` | 无 → Int | getrop2(). Example: Do Call Echo ( $ Call getrop2 () ) |
| `getpolyfillmode` | 无 → Int | getpolyfillmode(). Example: Do Call Echo ( $ Call getpolyfillmode () ) |
| `getlinecolor` | 无 → Int | getlinecolor(). Example: Do Call Echo ( $ Call getlinecolor () ) |
| `gettextcolor` | 无 → Int | gettextcolor(). Example: Do Call Echo ( $ Call gettextcolor () ) |
| `getfillcolor` | 无 → Int | getfillcolor(). Example: Do Call Echo ( $ Call getfillcolor () ) |
| `getbkcolor` | 无 → Int | getbkcolor(). Example: Do Call Echo ( $ Call getbkcolor () ) |
| `getbkmode` | 无 → Int | getbkmode(). Example: Do Call Echo ( $ Call getbkmode () ) |
| `getpixel` | Int, Int → Int | getpixel(x, y). Example: Do Call Echo ( $ Call getpixel ( 0 0 ) ) |
| `getwidth` | 无 → Int | getwidth(). Example: Do Call Echo ( $ Call getwidth () ) |
| `getheight` | 无 → Int | getheight(). Example: Do Call Echo ( $ Call getheight () ) |
| `RGBtoGRAY` | Int → Int | RGBtoGRAY(rgb). Example: Do Call Echo ( $ Call RGBtoGRAY ( Call RGB ( 255 0 0 ) ) ) |
| `HSLtoRGB` | Double, Double, Double → Int | HSLtoRGB(H, S, L). Example: Do Call Echo ( $ Call HSLtoRGB ( 0.5 0.5 0.5 ) ) |
| `HSVtoRGB` | Double, Double, Double → Int | HSVtoRGB(H, S, V). Example: Do Call Echo ( $ Call HSVtoRGB ( 0.5 0.5 0.5 ) ) |
| `textwidth` | String → Int | textwidth(str). Example: Do Call Echo ( $ Call textwidth ( & "Hello" ) ) |
| `textheight` | String → Int | textheight(str). Example: Do Call Echo ( $ Call textheight ( & "Hello" ) ) |
| `RGB` | Int, Int, Int → Int | RGB(red,green,blue) -> Windows COLORREF (0x00BBGGRR). |
| `BGR` | Int → Int | BGR(arg1). Example: Do Call Echo ( $ Call BGR ( 0 ) ) |
| `GetRValue` | Int → Int | GetRValue(arg1). Example: Do Call Echo ( $ Call GetRValue ( 0 ) ) |
| `GetGValue` | Int → Int | GetGValue(arg1). Example: Do Call Echo ( $ Call GetGValue ( 0 ) ) |
| `GetBValue` | Int → Int | GetBValue(arg1). Example: Do Call Echo ( $ Call GetBValue ( 0 ) ) |
| `rectangle` | Int, Int, Int, Int → Bool | rectangle(left, top, right, bottom). Example: Do Call rectangle ( 0 0 100 100 ) |
| `fillrectangle` | Int, Int, Int, Int → Bool | fillrectangle(left, top, right, bottom). Example: Do Call fillrectangle ( 0 0 100 100 ) |
| `solidrectangle` | Int, Int, Int, Int → Bool | solidrectangle(left, top, right, bottom). Example: Do Call solidrectangle ( 0 0 100 100 ) |
| `clearrectangle` | Int, Int, Int, Int → Bool | clearrectangle(left, top, right, bottom). Example: Do Call clearrectangle ( 0 0 100 100 ) |
| `circle` | Int, Int, Int → Bool | circle(x, y, radius). Example: Do Call circle ( 0 0 20 ) |
| `fillcircle` | Int, Int, Int → Bool | fillcircle(x, y, radius). Example: Do Call fillcircle ( 0 0 20 ) |
| `solidcircle` | Int, Int, Int → Bool | solidcircle(x, y, radius). Example: Do Call solidcircle ( 0 0 20 ) |
| `clearcircle` | Int, Int, Int → Bool | clearcircle(x, y, radius). Example: Do Call clearcircle ( 0 0 20 ) |
| `ellipse` | Int, Int, Int, Int → Bool | ellipse(left, top, right, bottom). Example: Do Call ellipse ( 0 0 100 100 ) |
| `fillellipse` | Int, Int, Int, Int → Bool | fillellipse(left, top, right, bottom). Example: Do Call fillellipse ( 0 0 100 100 ) |
| `solidellipse` | Int, Int, Int, Int → Bool | solidellipse(left, top, right, bottom). Example: Do Call solidellipse ( 0 0 100 100 ) |
| `clearellipse` | Int, Int, Int, Int → Bool | clearellipse(left, top, right, bottom). Example: Do Call clearellipse ( 0 0 100 100 ) |
| `roundrect` | Int, Int, Int, Int, Int, Int → Bool | roundrect(left, top, right, bottom, ellipsewidth, ellipseheight). Example: Do Call roundrect ( 0 0 100 100 40 40 ) |
| `fillroundrect` | Int, Int, Int, Int, Int, Int → Bool | fillroundrect(left, top, right, bottom, ellipsewidth, ellipseheight). Example: Do Call fillroundrect ( 0 0 100 100 40 40 ) |
| `solidroundrect` | Int, Int, Int, Int, Int, Int → Bool | solidroundrect(left, top, right, bottom, ellipsewidth, ellipseheight). Example: Do Call solidroundrect ( 0 0 100 100 40 40 ) |
| `clearroundrect` | Int, Int, Int, Int, Int, Int → Bool | clearroundrect(left, top, right, bottom, ellipsewidth, ellipseheight). Example: Do Call clearroundrect ( 0 0 100 100 40 40 ) |
| `pie` | Int, Int, Int, Int, Double, Double → Bool | pie(left, top, right, bottom, stangle, endangle). Example: Do Call pie ( 0 0 100 100 0.5 0.5 ) |
| `fillpie` | Int, Int, Int, Int, Double, Double → Bool | fillpie(left, top, right, bottom, stangle, endangle). Example: Do Call fillpie ( 0 0 100 100 0.5 0.5 ) |
| `solidpie` | Int, Int, Int, Int, Double, Double → Bool | solidpie(left, top, right, bottom, stangle, endangle). Example: Do Call solidpie ( 0 0 100 100 0.5 0.5 ) |
| `clearpie` | Int, Int, Int, Int, Double, Double → Bool | clearpie(left, top, right, bottom, stangle, endangle). Example: Do Call clearpie ( 0 0 100 100 0.5 0.5 ) |
| `arc` | Int, Int, Int, Int, Double, Double → Bool | arc(left, top, right, bottom, stangle, endangle). Example: Do Call arc ( 0 0 100 100 0.5 0.5 ) |
| `getaspectratio` | Double&, Double& → Bool | getaspectratio(Double& x,Double& y): read coordinate scale. |
| `RGBtoHSL` | Int, Double&, Double&, Double& → Bool | RGBtoHSL(color,Double& h,Double& s,Double& component). |
| `RGBtoHSV` | Int, Double&, Double&, Double& → Bool | RGBtoHSV(color,Double& h,Double& s,Double& component). |
| `polyline` | Int → Bool | polyline(pointsHandle): draw all managed POINTs; polybezier requires 3*n+1 points. |
| `polyline_ex` | Int, Int → Bool | polyline_ex(pointsHandle,count): draw a prefix of the managed POINT list. |
| `polygon` | Int → Bool | polygon(pointsHandle): draw all managed POINTs; polybezier requires 3*n+1 points. |
| `polygon_ex` | Int, Int → Bool | polygon_ex(pointsHandle,count): draw a prefix of the managed POINT list. |
| `fillpolygon` | Int → Bool | fillpolygon(pointsHandle): draw all managed POINTs; polybezier requires 3*n+1 points. |
| `fillpolygon_ex` | Int, Int → Bool | fillpolygon_ex(pointsHandle,count): draw a prefix of the managed POINT list. |
| `solidpolygon` | Int → Bool | solidpolygon(pointsHandle): draw all managed POINTs; polybezier requires 3*n+1 points. |
| `solidpolygon_ex` | Int, Int → Bool | solidpolygon_ex(pointsHandle,count): draw a prefix of the managed POINT list. |
| `clearpolygon` | Int → Bool | clearpolygon(pointsHandle): draw all managed POINTs; polybezier requires 3*n+1 points. |
| `clearpolygon_ex` | Int, Int → Bool | clearpolygon_ex(pointsHandle,count): draw a prefix of the managed POINT list. |
| `polybezier` | Int → Bool | polybezier(pointsHandle): draw all managed POINTs; polybezier requires 3*n+1 points. |
| `polybezier_ex` | Int, Int → Bool | polybezier_ex(pointsHandle,count): draw a prefix of the managed POINT list. |
| `floodfill` | Int, Int, Int → Bool | floodfill(arg1, arg2, arg3). Example: Do Call floodfill ( 0 0 0 ) |
| `floodfill_ex` | Int, Int, Int, Int → Bool | floodfill_ex(x, y, color, filltype). Example: Do Call floodfill_ex ( 0 0 Call RGB ( 255 0 0 ) 0 ) |
| `outtextxy` | Int, Int, String → Bool | outtextxy(x, y, str). Example: Do Call outtextxy ( 0 0 & "Hello" ) |
| `outtextxy_char` | Int, Int, Char → Bool | outtextxy_char(x, y, str). Example: Do Call outtextxy_char ( 0 0 Char 65 ) |
| `textwidth_char` | Char → Int | textwidth_char(str). Example: Do Call Echo ( $ Call textwidth_char ( Char 65 ) ) |
| `textheight_char` | Char → Int | textheight_char(str). Example: Do Call Echo ( $ Call textheight_char ( Char 65 ) ) |
| `drawtext` | String, Int, Int → Int | drawtext(text,rectHandle,format) -> text height; updates the rectangle for DT_CALCRECT. |
| `drawtext_char` | Char, Int, Int → Int | drawtext_char(Char value,rectHandle,format) -> text height. |
| `settextstyle` | Int, Int, String → Bool | settextstyle(height,width,fontFace): set font; width 0 preserves proportions. |
| `settextstyle_full` | Int, Int, String, Int, Int, Int, Bool, Bool, Bool, Int, Int, Int, Int, Int → Bool | settextstyle_full(height,width,face,escapement,orientation,weight,italic,underline,strikeout,charset,outprecision,clipprecision,quality,pitchandfamily). |
| `settextstyle_font` | Int → Bool | settextstyle_font(fontHandle): apply every LOGFONT field. |
| `gettextstyle` | 无 → Int | gettextstyle() -> owned LOGFONT snapshot. Use GetObjectInt/SetObjectInt and GetFontFace/SetFontFace, then settextstyle_font. |
| `getlinestyle` | 无 → Int | getlinestyle() -> owned LINESTYLE snapshot. Fields: style, thickness, count. |
| `setlinestyle` | Int → Bool | setlinestyle(pstyle). Example: Do Call setlinestyle ( 0 ) |
| `setlinestyle_width` | Int, Int → Bool | setlinestyle_width(arg1, arg2). Example: Do Call setlinestyle_width ( 0 0 ) |
| `setlinestyle_object` | Int → Bool | setlinestyle_object(styleHandle): apply a LINESTYLE snapshot. |
| `setlinestyle_ex` | Int, Int, Int, Int → Bool | setlinestyle_ex(style,thickness,bufferHandle,count): custom DWORD dash pattern. |
| `getfillstyle` | 无 → Int | getfillstyle() -> owned FILLSTYLE snapshot. Fields: style, hatch; FillStyleImage returns a pattern image copy. |
| `setfillstyle` | Int → Bool | setfillstyle(pstyle). Example: Do Call setfillstyle ( 0 ) |
| `setfillstyle_hatch` | Int, Int → Bool | setfillstyle_hatch(arg1, arg2). Example: Do Call setfillstyle_hatch ( 0 0 ) |
| `setfillstyle_ex` | Int, Int, Int → Bool | setfillstyle_ex(style,hatch,imageHandle): BS_DIBPATTERN tiles image colors; BS_PATTERN treats black as background and other pixels as a mask colored by settextcolor. The IMAGE is retained while in use. |
| `setfillstyle_object` | Int → Bool | setfillstyle_object(styleHandle): apply a FILLSTYLE snapshot. |
| `setfillstyle_pattern` | Int → Bool | setfillstyle_pattern(bufferHandle): eight low bytes define the 8x8 monochrome pattern. |
| `setcliprgn` | Int → Bool | setcliprgn(regionHandle): set a managed GDI clipping region; 0 clears it. |
| `ImageCreate` | Int, Int → Int | ImageCreate(width,height) -> owned IMAGE handle. 0x0 is allowed before loadimage. |
| `ImageCopy` | Int → Int | ImageCopy(imageHandle) -> deep IMAGE copy. |
| `ImageAssign` | Int, Int → Bool | ImageAssign(destination,source): deep IMAGE assignment. |
| `loadimage` | Int, String → Int | loadimage(imageHandle,file) -> SDK status; 0 targets the screen. |
| `loadimage_ex` | Int, String, Int, Int, Bool → Int | loadimage_ex(image,file,width,height,resize) -> SDK status; zero dimensions preserve source size. |
| `loadimage_resource` | Int, String, String, Int, Int, Bool → Int | loadimage_resource(image,resourceType,resourceName,width,height,resize) -> SDK status. |
| `saveimage` | String, Int → Bool | saveimage(file,imageHandle): save bmp/gif/jpg/png/tif; 0 saves the screen. |
| `getimage` | Int, Int, Int, Int, Int → Bool | getimage(destination,x,y,width,height): capture the current device into an IMAGE. |
| `putimage` | Int, Int, Int → Bool | putimage(x,y,imageHandle): draw with SRCCOPY. |
| `putimage_rop` | Int, Int, Int, Int → Bool | putimage_rop(x,y,imageHandle,rop): draw with a ternary raster operation. |
| `putimage_region` | Int, Int, Int, Int, Int, Int, Int, Int → Bool | putimage_region(x,y,width,height,image,sourceX,sourceY,rop): draw an image region. |
| `rotateimage` | Int, Int, Double → Bool | rotateimage(destination,source,radians): rotate with default black background. |
| `rotateimage_ex` | Int, Int, Double, Int, Bool, Bool → Bool | rotateimage_ex(destination,source,radians,background,autosize,highquality). |
| `Resize` | Int, Int, Int → Bool | Resize(imageHandle,width,height): resize an IMAGE or the screen (0). |
| `GetImageBuffer` | Int → Int | GetImageBuffer(imageHandle) -> managed DWORD buffer, not a raw pointer. 0 means screen; image buffers retain their IMAGE. |
| `GetWorkingImage` | 无 → Int | GetWorkingImage() -> current owned IMAGE handle or 0 for screen. |
| `SetWorkingImage` | Int → Bool | SetWorkingImage(imageHandle): select drawing target; 0 selects screen. |
| `GetImageHDC` | Int → Int | GetImageHDC(imageHandle) -> borrowed Win32 HDC; 0 selects screen. Do not delete the HDC. |
| `FlushBatchDraw_region` | Int, Int, Int, Int → Bool | FlushBatchDraw_region(left, top, right, bottom). Example: Do Call FlushBatchDraw_region ( 0 0 100 100 ) |
| `EndBatchDraw_region` | Int, Int, Int, Int → Bool | EndBatchDraw_region(left, top, right, bottom). Example: Do Call EndBatchDraw_region ( 0 0 100 100 ) |
| `GetHWnd` | 无 → Int | GetHWnd() -> borrowed graphics window HWND. |
| `GetEasyXVer` | 无 → String | GetEasyXVer() -> actual official EasyX SDK version. |
| `InputBox` | String&, Int, String → Bool | InputBox(String& output,capacity,prompt) -> Bool; preserve output when cancelled. |
| `InputBox_ex` | String&, Int, String, String, String, Int, Int, Bool → Bool | InputBox_ex(String& output,capacity,prompt,title,initial,width,height,onlyOK) -> Bool. |
| `getmessage` | 无 → Int | getmessage() -> owned ExMessage handle; blocks until a message arrives. |
| `getmessage_filter` | Int → Int | getmessage_filter(filter) -> owned ExMessage handle. |
| `getmessage_into` | Int, Int → Bool | getmessage_into(messageHandle,filter): blocking message retrieval into an existing object. |
| `peekmessage` | Int → Bool | peekmessage(messageHandle) -> Bool; remove a queued event if present. |
| `peekmessage_ex` | Int, Int, Bool → Bool | peekmessage_ex(messageHandle,filter,remove) -> Bool; preserves object if no event is present. |
| `flushmessage` | 无 → Bool | flushmessage(). Example: Do Call flushmessage () |
| `flushmessage_filter` | Int → Bool | flushmessage_filter(filter). Example: Do Call flushmessage_filter ( 0 ) |
| `ReleaseObject` | Int → Bool | ReleaseObject(handle): invalidate a managed object handle. Handles are not reused during this DLL session. |
| `CreatePoints` | Int → Int | CreatePoints(count) -> owned POINT list; fill with SetPoint. |
| `SetPoint` | Int, Int, Int, Int → Bool | SetPoint(pointsHandle,index,x,y): set one POINT. |
| `GetPointX` | Int, Int → Int | GetPointX(pointsHandle,index). |
| `GetPointY` | Int, Int → Int | GetPointY(pointsHandle,index). |
| `CreateRect` | Int, Int, Int, Int → Int | CreateRect(left,top,right,bottom) -> owned RECT. |
| `CreateMessage` | 无 → Int | CreateMessage() -> empty owned ExMessage; use peekmessage/getmessage_into. |
| `CreateMouseMessage` | 无 → Int | CreateMouseMessage() -> empty legacy MOUSEMSG. |
| `CreateBuffer` | Int → Int | CreateBuffer(count) -> zero-initialized owned DWORD buffer. |
| `BufferSize` | Int → Int | BufferSize(bufferHandle) -> number of DWORD elements. |
| `BufferGet` | Int, Int → Int | BufferGet(bufferHandle,index): raw DWORD, including image buffers in EasyX 0x00RRGGBB layout. |
| `BufferSet` | Int, Int, Int → Bool | BufferSet(bufferHandle,index,value): update a raw DWORD; flush batch drawing to display raw pixel changes. |
| `GetObjectInt` | Int, String → Int | GetObjectInt(handle,field): RECT left/top/right/bottom; IMAGE width/height; LINESTYLE style/thickness/count; FILLSTYLE style/hatch; LOGFONT numeric fields; ExMessage/MOUSEMSG event fields. |
| `SetObjectInt` | Int, String, Int → Bool | SetObjectInt(handle,field,value): edit RECT, LINESTYLE, FILLSTYLE or LOGFONT snapshots; apply using the matching setter. Image/message fields are read-only. |
| `GetFontFace` | Int → String | GetFontFace(fontHandle) -> LOGFONT face name. |
| `SetFontFace` | Int, String → Bool | SetFontFace(fontHandle,name): set LOGFONT face, respecting LF_FACESIZE. |
| `LineStyleBuffer` | Int → Int | LineStyleBuffer(styleHandle) -> owned copy of the custom DWORD dash array. |
| `LineStyleSetPattern` | Int, Int, Int → Bool | LineStyleSetPattern(styleHandle,bufferHandle,count): replace the snapshot custom dash pattern. |
| `FillStyleImage` | Int → Int | FillStyleImage(styleHandle) -> owned copy of its pattern IMAGE, or 0 when no pattern exists. |
| `CreateRectRegion` | Int, Int, Int, Int → Int | CreateRectRegion(left,top,right,bottom) -> owned HRGN. |
| `CreateEllipseRegion` | Int, Int, Int, Int → Int | CreateEllipseRegion(left,top,right,bottom) -> owned HRGN. |
| `CreatePolygonRegion` | Int, Int → Int | CreatePolygonRegion(pointsHandle,fillMode) -> owned HRGN. |
| `CombineRegion` | Int, Int, Int, Int → Int | CombineRegion(destination,source1,source2,mode) -> GDI region result. |
| `GetRegionBox` | Int → Int | GetRegionBox(regionHandle) -> owned RECT snapshot. |
| `bar` | Int, Int, Int, Int → Bool | bar(left, top, right, bottom). Example: Do Call bar ( 0 0 100 100 ) |
| `bar3d` | Int, Int, Int, Int, Int, Bool → Bool | bar3d(left, top, right, bottom, depth, topflag). Example: Do Call bar3d ( 0 0 100 100 0 True ) |
| `getmaxx` | 无 → Int | getmaxx(). Example: Do Call Echo ( $ Call getmaxx () ) |
| `getmaxy` | 无 → Int | getmaxy(). Example: Do Call Echo ( $ Call getmaxy () ) |
| `getcolor` | 无 → Int | getcolor(). Example: Do Call Echo ( $ Call getcolor () ) |
| `setcolor` | Int → Bool | setcolor(color). Example: Do Call setcolor ( Call RGB ( 255 0 0 ) ) |
| `setwritemode` | Int → Bool | setwritemode(mode). Example: Do Call setwritemode ( OPAQUE ) |
| `getx` | 无 → Int | getx(). Example: Do Call Echo ( $ Call getx () ) |
| `gety` | 无 → Int | gety(). Example: Do Call Echo ( $ Call gety () ) |
| `moveto` | Int, Int → Bool | moveto(x, y). Example: Do Call moveto ( 0 0 ) |
| `moverel` | Int, Int → Bool | moverel(dx, dy). Example: Do Call moverel ( 0 0 ) |
| `lineto` | Int, Int → Bool | lineto(x, y). Example: Do Call lineto ( 0 0 ) |
| `linerel` | Int, Int → Bool | linerel(dx, dy). Example: Do Call linerel ( 0 0 ) |
| `outtext` | String → Bool | outtext(str). Example: Do Call outtext ( & "Hello" ) |
| `outtext_char` | Char → Bool | outtext_char(str). Example: Do Call outtext_char ( Char 65 ) |
| `drawpoly` | Int → Bool | drawpoly(pointsHandle): legacy polygon outline. |
| `fillpoly` | Int → Bool | fillpoly(pointsHandle): legacy filled polygon. |
| `setfont` | Int, Int, String → Bool | setfont(nHeight, nWidth, lpszFace). Example: Do Call setfont ( 40 40 & "Arial" ) |
| `setfont_full` | Int, Int, String, Int, Int, Int, Bool, Bool, Bool, Int, Int, Int, Int, Int → Bool | setfont_full(nHeight, nWidth, lpszFace, nEscapement, nOrientation, nWeight, bItalic, bUnderline, bStrikeOut, fbCharSet, fbOutPrecision, fbClipPrecision, fbQuality, fbPitchAndFamily). Example: Do Call setfont_full ( 40 40 & "Arial" 0 0 0 True True True 0 0 0 0 0 ) |
| `setfont_object` | Int → Bool | setfont_object(fontHandle): legacy LOGFONT setter. |
| `getfont` | 无 → Int | getfont() -> owned legacy LOGFONT snapshot. |
| `MouseHit` | 无 → Bool | MouseHit() -> whether the legacy mouse queue has a message. |
| `GetMouseMsg` | 无 → Int | GetMouseMsg() -> owned MOUSEMSG handle; blocks for input. |
| `PeekMouseMsg` | Int → Bool | PeekMouseMsg(mouseMessageHandle) -> Bool; remove a message if present. |
| `PeekMouseMsg_ex` | Int, Bool → Bool | PeekMouseMsg_ex(mouseMessageHandle,remove) -> Bool. |
| `FlushMouseMsgBuffer` | 无 → Bool | FlushMouseMsgBuffer(). Example: Do Call FlushMouseMsgBuffer () |
| `LegacyFillStyle` | String → Bool | LegacyFillStyle(name): apply a legacy composite or 8x8 fill macro by name, e.g. CROSS_FILL or DOT3_FILL. |
| `settextstyle_style` | Int, Int, String, Int, Int, Int, Bool, Bool, Bool → Bool | settextstyle_style(height,width,face,escapement,orientation,weight,italic,underline,strikeout). |
| `setfont_style` | Int, Int, String, Int, Int, Int, Bool, Bool, Bool → Bool | setfont_style(height,width,face,escapement,orientation,weight,italic,underline,strikeout). |

## 来源与覆盖

通过官方 SDK 的两个头文件提取全局函数名，并与本表的原生函数映射核对；缺失映射会使校验失败。
这项检查证明接口名覆盖及全部包装的编译/链接，不等于所有交互式参数组合均已运行测试。实际运行覆盖见测试记录。
官方资料：[参考手册](https://docs.easyx.cn/zh-cn/intro)、[手动安装与工具链](https://docs.easyx.cn/zh-cn/manual-setup)、[版权声明](https://easyx.cn/copyright)。
SDK 下载 URL、归档和各文件 SHA-256 保存在本地 `third_party/easyx/provenance.json`，由 `tools/fetch_easyx.py` 固定版本校验。
