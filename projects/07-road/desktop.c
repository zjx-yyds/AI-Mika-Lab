/* Native offline preview. No hardware or persistent storage. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include "race.h"

static uint8_t mem[256],pressed,held;
static int tilt,deflect;
static DWORD rgb[64][128];
static BITMAPINFO dib;
static HFONT large,small;
static HBRUSH bg;
static bool check;
static int checkResult=3;
bool nv_read(uint8_t a,uint8_t *p){
    if(a!=48&&a!=112)return false;
    memcpy(p,&mem[a],16);return true;
}
bool nv_write(uint8_t a,const uint8_t *p){
    if(a!=48&&a!=112)return false;
    memcpy(&mem[a],p,16);return true;
}
static void pixels(void){
    render();
    for(int y=0;y<64;y++)for(int x=0;x<128;x++)
        rgb[y][x]=(panel[y>>3][x]&(1u<<(y&7)))?0xc6f6ff:0x030912;
}
static void word(HDC dc,int x,int y,const wchar_t *txt,COLORREF color,HFONT font){
    SelectObject(dc,font);SetTextColor(dc,color);TextOutW(dc,x,y,txt,lstrlenW(txt));
}
static void paint(HDC dc){
    RECT r={0,0,704,502};
    COLORREF hi=RGB(82,238,199),fg=RGB(223,243,255),low=RGB(160,184,205);
    FillRect(dc,&r,bg);SetBkMode(dc,TRANSPARENT);
    word(dc,32,13,L"极速公路    /    RUSH 64",fg,large);
    word(dc,477,21,L"AI 米卡    ·    电脑试玩版",low,small);
    SetStretchBltMode(dc,COLORONCOLOR);
    StretchDIBits(dc,32,58,640,320,0,0,128,64,rgb,&dib,DIB_RGB_COLORS,SRCCOPY);
    const wchar_t *msg=L"回车开始锦标赛，Esc 自动演示。左右切换操控，↑ 单站练习，↓ 帮助。";
    switch(g.scene){
        case STILL:msg=L"松开 A 和 D，等待校准。";break;
        case LEAN:msg=L"按住 D 模拟向右倾斜，出现赛道名后松开。";break;
        case SELECT:msg=L"单站练习    /    左右选赛道，回车出发，Esc 返回。";break;
        case GRID:msg=L"准备发车    /    自动油门，拾取 N 补充氮气，十字补充耐久。";break;
        case RUN:msg=g.autopilot?L"自动演示中    /    按任意方向键接管，演示局不会刷新纪录。":
                 L"↑ 或 Esc 氮气    /    ↓ 刹车    /    回车暂停    /    小心长时间压路肩。";break;
        case PAUSE:msg=L"已暂停    /    回车继续    /    Esc 返回主菜单";break;
        case FLAG:msg=L"通过终点线！";break;
        case RESULT:msg=L"回车返回主菜单。电脑试玩版纪录在关闭窗口时清空。";break;
        case HELP:msg=L"擦身超车有额外分数，撞车打断连击。回车返回。";break;
    }
    word(dc,32,397,msg,fg,small);
    word(dc,32,441,g.autopilot?L"自动驾驶    /    演示路线":g.mode?L"按键模式    /    ← → 转向":L"体感模式    /    A D 模拟倾斜",hi,small);
    word(dc,32,471,L"↑ ↓ ← → = 五向键     Enter = 中键     Esc = AN3",low,small);
    RECT bar={462,452,598,455},marker={526+tilt/14,447,534+tilt/14,460};
    FillRect(dc,&bar,(HBRUSH)GetStockObject(GRAY_BRUSH));
    FillRect(dc,&marker,(HBRUSH)GetStockObject(WHITE_BRUSH));
}
static void frame(HWND w){
    int t=deflect==1?-840:deflect==2?840:0;
    tilt+=(t-tilt)/2;
    step(pressed,held,true,(int16_t)tilt,0);
    pressed=0;pixels();InvalidateRect(w,NULL,FALSE);
}
static void handle(WPARAM vk,bool on){
    unsigned char k=0;
    switch(vk){
        case VK_RETURN:case VK_SPACE:k=K_OK;break;
        case VK_LEFT:k=K_LEFT;break;
        case VK_RIGHT:k=K_RIGHT;break;
        case VK_UP:k=K_UP;break;
        case VK_DOWN:k=K_DOWN;break;
        case VK_ESCAPE:k=K_BACK;break;
        case 'A':if(on)deflect|=1;else deflect&=~1;return;
        case 'D':if(on)deflect|=2;else deflect&=~2;return;
    }
    if(on){if(!(held&k))pressed|=k;held|=k;}
    else held&=(uint8_t)~k;
}
static LRESULT CALLBACK events(HWND w,UINT m,WPARAM wp,LPARAM lp){
    switch(m){
        case WM_KEYDOWN:case WM_KEYUP:handle(wp,m==WM_KEYDOWN);return 0;
        case WM_KILLFOCUS:
            held=pressed=0;deflect=0;
            if(g.scene==RUN)g.scene=PAUSE;
            return 0;
        case WM_TIMER:frame(w);return 0;
        case WM_PAINT:{
            PAINTSTRUCT ps;HDC d=BeginPaint(w,&ps);HDC back=CreateCompatibleDC(d);
            HBITMAP bm=CreateCompatibleBitmap(d,704,502);
            HGDIOBJ old=SelectObject(back,bm);
            paint(back);BitBlt(d,0,0,704,502,back,0,0,SRCCOPY);
            SelectObject(back,old);DeleteObject(bm);DeleteDC(back);EndPaint(w,&ps);return 0;
        }
        case WM_DESTROY:KillTimer(w,1);PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(w,m,wp,lp);
}
static void selftest(HWND w){
    handle(VK_ESCAPE,true);frame(w);handle(VK_ESCAPE,false);
    for(int i=0;i<675;i++)frame(w);
    if(g.scene!=RESULT||!g.won||high||g.hit)return;
    handle(VK_RETURN,true);frame(w);handle(VK_RETURN,false);
    handle(VK_RIGHT,true);frame(w);handle(VK_RIGHT,false);
    handle(VK_RETURN,true);frame(w);handle(VK_RETURN,false);
    for(int i=0;i<20;i++)frame(w);
    if(g.scene!=LEAN)return;
    handle('D',true);for(int i=0;i<10;i++)frame(w);handle('D',false);
    if(g.scene!=GRID)return;
    for(int i=0;i<42;i++)frame(w);
    handle('A',true);for(int i=0;i<6;i++)frame(w);handle('A',false);
    if(g.scene!=RUN||g.x>=0)return;
    handle(VK_RETURN,true);frame(w);
    if(g.scene!=PAUSE)return;
    HDC screen=GetDC(w),dc=CreateCompatibleDC(screen);
    HBITMAP bmp=CreateCompatibleBitmap(screen,704,502);
    HGDIOBJ old=SelectObject(dc,bmp);paint(dc);
    int ok=1,lit=0;
    for(int y=0;y<64;y++)for(int x=0;x<128;x++){
        int bit=panel[y/8][x]&(1u<<(y%8));
        lit+=!!bit;
        if(GetPixel(dc,32+5*x+2,58+5*y+2)!=(bit?RGB(198,246,255):RGB(3,9,18)))ok=0;
    }
    if(ok&&lit>30)checkResult=0;
    SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);ReleaseDC(w,screen);
}
int WINAPI WinMain(HINSTANCE inst,HINSTANCE prev,LPSTR cmd,int show){
    (void)prev;check=strstr(cmd,"--selftest")!=NULL;
    memset(mem,255,sizeof mem);load_book();boot_game();pixels();
    dib.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    dib.bmiHeader.biWidth=128;dib.bmiHeader.biHeight=-64;
    dib.bmiHeader.biPlanes=1;dib.bmiHeader.biBitCount=32;
    bg=CreateSolidBrush(RGB(13,23,38));
    large=CreateFontW(-25,0,0,0,700,0,0,0,DEFAULT_CHARSET,0,0,0,0,L"Microsoft YaHei UI");
    small=CreateFontW(-17,0,0,0,400,0,0,0,DEFAULT_CHARSET,0,0,0,0,L"Microsoft YaHei UI");
    WNDCLASSW wc={0};wc.hInstance=inst;wc.lpszClassName=L"AI_Mika_Rush64";
    wc.lpfnWndProc=events;wc.hCursor=LoadCursor(NULL,IDC_ARROW);
    if(!RegisterClassW(&wc))return 2;
    DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;RECT r={0,0,704,502};
    AdjustWindowRect(&r,style,FALSE);
    HWND w=CreateWindowW(wc.lpszClassName,L"极速公路   /   四站锦标赛",style,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,NULL,NULL,inst,NULL);
    if(!w)return 1;
    if(check){selftest(w);DestroyWindow(w);}
    else{ShowWindow(w,show);SetTimer(w,1,50,NULL);}
    MSG m;while(GetMessageW(&m,NULL,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}
    DeleteObject(large);DeleteObject(small);DeleteObject(bg);return check?checkResult:0;
}
