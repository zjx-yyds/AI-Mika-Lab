/* Native offline preview. No hardware access. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include <stdio.h>
#include <wchar.h>
#include "chrono.h"

static uint8_t mem[256],pressed,held;
static wchar_t savepath[MAX_PATH];
static DWORD rgb[64][128];
static BITMAPINFO dib;
static HFONT large,small;
static HBRUSH bg;
static bool check;
static int checkResult=3;
static void open_save(void){
    DWORD n=GetModuleFileNameW(NULL,savepath,MAX_PATH);
    memset(mem,255,sizeof mem);
    if(check)return;
    if(!n||n>=MAX_PATH-20){savepath[0]=0;return;}
    wchar_t *sep=wcsrchr(savepath,L'\\');
    if(!sep){savepath[0]=0;return;}
    wcscpy(sep+1,L"Chrono08.sav");
    FILE *f=_wfopen(savepath,L"rb");
    if(!f)return;
    if(fread(mem,1,sizeof mem,f)!=sizeof mem||fgetc(f)!=EOF||memcmp(mem,"MKA08",5)){
        memset(mem,255,sizeof mem);savepath[0]=0;
    }
    fclose(f);
}
bool nv_read(uint8_t a,uint8_t *p){
    if((a!=8&&a!=72)||(!check&&!savepath[0]))return false;
    memcpy(p,mem+a,BANK);return true;
}
bool nv_write(uint8_t a,const uint8_t *p){
    if(a!=8&&a!=72)return false;
    if(!check){
        DWORD n=0;
        char sig[5];
        HANDLE f=CreateFileW(savepath,GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
        if(f==INVALID_HANDLE_VALUE)return false;
        if(GetLastError()!=ERROR_ALREADY_EXISTS){
            memcpy(mem,"MKA08",5);
            if(!WriteFile(f,mem,sizeof mem,&n,NULL)||n!=sizeof mem){CloseHandle(f);return false;}
        }
        bool ok=GetFileSize(f,NULL)==sizeof mem && SetFilePointer(f,0,NULL,FILE_BEGIN)==0 &&
            ReadFile(f,sig,5,&n,NULL)&&n==5&&!memcmp(sig,"MKA08",5)&&
            SetFilePointer(f,a,NULL,FILE_BEGIN)==a&&WriteFile(f,p,BANK,&n,NULL)&&n==BANK&&
            FlushFileBuffers(f)&&SetFilePointer(f,a,NULL,FILE_BEGIN)==a&&
            ReadFile(f,mem+a,BANK,&n,NULL)&&n==BANK&&!memcmp(mem+a,p,BANK);
        CloseHandle(f);
        return ok;
    }
    memcpy(mem+a,p,BANK);return true;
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
    word(dc,32,13,L"时空仓库    ·    中文版",fg,large);
    word(dc,477,21,L"米卡    ·    电脑试玩版",low,small);
    SetStretchBltMode(dc,COLORONCOLOR);
    StretchDIBits(dc,32,58,640,320,0,0,128,64,rgb,&dib,DIB_RGB_COLORS,SRCCOPY);
    const wchar_t *msg=L"左右选关，↑ 切章节，↓ 看帮助。回车开局，副键自动演示。";
    const wchar_t *status=L"01 废弃仓库     02 极寒基地     03 量子实验室     04 时空核心";
    static const wchar_t *items[]={L"提示下一步",L"继续游戏",L"重开本关",L"观看本关自动解法",L"返回选关"};
    static const wchar_t *tips[]={L"把所有带叉的箱子推到菱形目标上。",L"只有箱子会在冰面滑行，遇到障碍或离开冰面才停。",L"箱子进入圆形传送门，会从另一扇门出现。",L"用箱子压住三角形踏板开门，踏板也是一个目标。"};
    static const wchar_t *arrows[]={L"提示    ↑  向上走一步",L"提示    ↓  向下走一步",L"提示    ←  向左走一步",L"提示    →  向右走一步"};
    switch(g.scene){
        case PLAY:
          msg=g.demo?L"自动演示中，回车从头挑战本关，副键退出。":L"方向键移动推箱，长按副键倒带。回车打开菜单，连按两次看提示。";
          status=g.dead?L"死局  /  已无解，按副键倒带到上一步。":
                 g.hint<4?arrows[g.hint]:g.reverse&&g.anim?L"倒带中  /  正在还原人物、货箱和机关":tips[g.stage/6];break;
        case GUIDE:msg=L"左右翻页，回车返回。三星要求不看提示，推数和步数都达到参考值。";
          status=L"带叉方块是箱子，菱形是目标，小机器人是你。";break;
        case OPTIONS:msg=L"上下选择，回车确认，副键返回游戏。";status=g.dead && !g.menu?L"当前无解，请返回游戏后按副键倒带。":items[g.menu];break;
        case CLEAR_ROOM:msg=g.demo?L"演示通关，副键返回选关。":L"通关！回车进入下一关，左键重试，副键选关。";
          status=g.demo?L"演示不保存成绩，下一关即将开始。":volatile_only?L"无法写入存档，本次成绩保留在内存。":L"成绩已记录。返回选关查看星级。";break;
    }
    word(dc,32,397,msg,fg,small);
    word(dc,32,435,status,hi,small);
    word(dc,32,470,L"方向键移动           回车键对应中键           键盘左上角的退出键对应副键",low,small);
}
static void frame(HWND w){
    step(pressed,held);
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
    }
    if(on){if(!(held&k))pressed|=k;held|=k;}
    else held&=(uint8_t)~k;
}
static LRESULT CALLBACK events(HWND w,UINT m,WPARAM wp,LPARAM lp){
    switch(m){
        case WM_KEYDOWN:case WM_KEYUP:handle(wp,m==WM_KEYDOWN);return 0;
        case WM_KILLFOCUS:
            held=pressed=0;
            if(g.scene==PLAY&&!g.demo){g.scene=OPTIONS;g.menu=1;}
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
    if(!g.demo)return;
    for(int i=0;i<36;i++)frame(w);
    if(g.scene!=CLEAR_ROOM||g.moves!=3||total_stars())return;
    handle(VK_ESCAPE,true);frame(w);handle(VK_ESCAPE,false);
    handle(VK_RETURN,true);frame(w);handle(VK_RETURN,false);
    handle(VK_RIGHT,true);frame(w);handle(VK_RIGHT,false);
    for(int i=0;i<4;i++)frame(w);
    if(g.scene!=PLAY||g.moves!=1)return;
    handle(VK_ESCAPE,true);frame(w);handle(VK_ESCAPE,false);
    for(int i=0;i<6;i++)frame(w);
    if(g.moves)return;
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
    open_save();load_book();boot_game();pixels();
    dib.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    dib.bmiHeader.biWidth=128;dib.bmiHeader.biHeight=-64;
    dib.bmiHeader.biPlanes=1;dib.bmiHeader.biBitCount=32;
    bg=CreateSolidBrush(RGB(13,23,38));
    large=CreateFontW(-25,0,0,0,700,0,0,0,DEFAULT_CHARSET,0,0,0,0,L"Microsoft YaHei UI");
    small=CreateFontW(-17,0,0,0,400,0,0,0,DEFAULT_CHARSET,0,0,0,0,L"Microsoft YaHei UI");
    WNDCLASSW wc={0};wc.hInstance=inst;wc.lpszClassName=L"AI_Mika_Chrono08";
    wc.lpfnWndProc=events;wc.hCursor=LoadCursor(NULL,IDC_ARROW);
    if(!RegisterClassW(&wc))return 2;
    DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;RECT r={0,0,704,502};
    AdjustWindowRect(&r,style,FALSE);
    HWND w=CreateWindowW(wc.lpszClassName,L"时空仓库  ·  米卡   /   24 间时空仓",style,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,NULL,NULL,inst,NULL);
    if(!w)return 1;
    if(check){selftest(w);DestroyWindow(w);}
    else{ShowWindow(w,show);SetTimer(w,1,50,NULL);}
    MSG m;while(GetMessageW(&m,NULL,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}
    DeleteObject(large);DeleteObject(small);DeleteObject(bg);return check?checkResult:0;
}
