// Windows screensaver (.scr) front end for the fish scenes.
//   /s        full screen, across every monitor
//   /p HWND   the small preview in Screen Saver Settings
//   /c[:HWND] the settings dialog; also what an empty command line opens
// Settings are kept per scene under HKEY_CURRENT_USER\Software\Fish Screensavers.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <wincodec.h>
#include <GL/gl.h>
#include "glload.hpp"
#include <GL/wglext.h>
// Leftovers from 16-bit Windows that clash with the scenes' camera fields.
#undef near
#undef far
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "resource.h"
#include "pace.hpp"

#ifdef SCENE_FILE
#include SCENE_FILE
#elif defined(KOI_POND)
#include "pond/scene.hpp"
#else
#include "3d/scene.hpp"
#endif

using Clock=std::chrono::steady_clock;
using Seconds=std::chrono::duration<double>;

// PNG artwork for Fish Tank, Koi Pond and Reef 3D, through Windows Imaging Component.
static std::vector<unsigned char> decodePNG(const unsigned char *data,size_t size,bool rgba,unsigned& w,unsigned& h) {
    IWICImagingFactory *factory=nullptr;
    IWICStream *stream=nullptr;
    IWICBitmapDecoder *decoder=nullptr;
    IWICBitmapFrameDecode *frame=nullptr;
    IWICFormatConverter *converter=nullptr;
    std::vector<unsigned char> pixels;
    HRESULT hr=CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,
                                IID_IWICImagingFactory,reinterpret_cast<void**>(&factory));
    if(SUCCEEDED(hr)) hr=factory->CreateStream(&stream);
    if(SUCCEEDED(hr)) hr=stream->InitializeFromMemory(const_cast<BYTE*>(data),DWORD(size));
    if(SUCCEEDED(hr)) hr=factory->CreateDecoderFromStream(stream,nullptr,WICDecodeMetadataCacheOnDemand,&decoder);
    if(SUCCEEDED(hr)) hr=decoder->GetFrame(0,&frame);
    if(SUCCEEDED(hr)) hr=factory->CreateFormatConverter(&converter);
    // Straight (not premultiplied) BGRA is the one format every version converts to.
    if(SUCCEEDED(hr)) hr=converter->Initialize(frame,GUID_WICPixelFormat32bppBGRA,WICBitmapDitherTypeNone,
                                               nullptr,0.,WICBitmapPaletteTypeCustom);
    if(SUCCEEDED(hr)) hr=converter->GetSize(&w,&h);
    if(SUCCEEDED(hr)) {
        pixels.resize(size_t(w)*h*4);
        hr=converter->CopyPixels(nullptr,w*4,UINT(pixels.size()),pixels.data());
    }
    for(IUnknown *p:std::initializer_list<IUnknown*>{converter,frame,decoder,stream,factory}) if(p) p->Release();
    if(FAILED(hr)) throw std::runtime_error("Unable to decode the scene artwork.");
    const size_t n=size_t(w)*h;
    if(rgba) {
        for(size_t i=0;i<n;++i) std::swap(pixels[i*4],pixels[i*4+2]);
    } else {
        for(size_t i=0;i<n;++i) {
            unsigned char b=pixels[i*4],g=pixels[i*4+1],r=pixels[i*4+2];
            pixels[i*3]=r; pixels[i*3+1]=g; pixels[i*3+2]=b;
        }
        pixels.resize(n*3);
    }
    return pixels;
}

namespace {

enum Lighting : DWORD {FollowClock=0,AlwaysDay=1,AlwaysNight=2};
const DWORD rates[]={20,30,60};
const char *const qualityText[]={"Efficient: for old or busy graphics cards","Balanced: drawn fish, smooth edges",
                                 "Realistic: fish from photographs","Ultra: for fast graphics cards"};
const char keyPath[]="Software\\Fish Screensavers\\" SAVER_NAME;

struct Settings {
    DWORD lighting=FollowClock,fps=30,look=DWORD(quality);
    void load() {
        DWORD v,size=sizeof v;
        if(RegGetValueA(HKEY_CURRENT_USER,keyPath,"Lighting",RRF_RT_REG_DWORD,nullptr,&v,&size)==ERROR_SUCCESS && v<=2)
            lighting=v;
        size=sizeof v;
        if(RegGetValueA(HKEY_CURRENT_USER,keyPath,"FPS",RRF_RT_REG_DWORD,nullptr,&v,&size)==ERROR_SUCCESS && v>=10 && v<=60)
            fps=v;
        size=sizeof v;
        if(RegGetValueA(HKEY_CURRENT_USER,keyPath,"Quality",RRF_RT_REG_DWORD,nullptr,&v,&size)==ERROR_SUCCESS && v<DWORD(qualityCount))
            look=v;
    }
    void save() const {
        HKEY key;
        if(RegCreateKeyExA(HKEY_CURRENT_USER,keyPath,0,nullptr,0,KEY_SET_VALUE,nullptr,&key,nullptr)!=ERROR_SUCCESS) return;
        RegSetValueExA(key,"Lighting",0,REG_DWORD,reinterpret_cast<const BYTE*>(&lighting),sizeof lighting);
        RegSetValueExA(key,"FPS",0,REG_DWORD,reinterpret_cast<const BYTE*>(&fps),sizeof fps);
        RegSetValueExA(key,"Quality",0,REG_DWORD,reinterpret_cast<const BYTE*>(&look),sizeof look);
        RegCloseKey(key);
    }
    bool night() const {
        if(lighting!=FollowClock) return lighting==AlwaysNight;
        SYSTEMTIME t;
        GetLocalTime(&t);
        return t.wHour<6 || t.wHour>=19;
    }
};

enum class Run {Full,Preview,Capture};

struct App {
    Run run=Run::Full;
    HINSTANCE instance=nullptr;
    HWND gl=nullptr;
    HDC dc=nullptr;
    HGLRC context=nullptr;
    Clock::time_point start=Clock::now();
    POINT mouse{};
    bool quit=false,paused=false;
    bool moved=false;       // the monitors changed
    bool nextQuality=false; // G was pressed
    double settled=.33;     // the pointer may jump by itself before then
    double elapsed() const {return Seconds(Clock::now()-start).count();}
} app;

LRESULT CALLBACK saverProc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    const bool full=app.run==Run::Full;
    switch(msg) {
    case WM_SETCURSOR:
        if(full) {SetCursor(nullptr); return TRUE;}
        break;
    case WM_MOUSEMOVE:
        if(full) {
            // Windows sends a move or two as the window opens.
            POINT p;
            GetCursorPos(&p);
            if(app.elapsed()<app.settled) app.mouse=p;
            else if(std::abs(p.x-app.mouse.x)+std::abs(p.y-app.mouse.y)>6) app.quit=true;
        }
        break;
    case WM_KEYDOWN:
        if(full && wp=='G') {
            if(!(lp&(1<<30))) app.nextQuality=true; // not when held down
            break;
        }
        [[fallthrough]];
    case WM_SYSKEYDOWN:
    case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: case WM_MBUTTONDOWN: case WM_XBUTTONDOWN:
    case WM_MOUSEWHEEL: case WM_MOUSEHWHEEL:
        if(full) app.quit=true;
        break;
    case WM_ACTIVATEAPP:
        if(full && !wp) app.quit=true;
        break;
    case WM_SYSCOMMAND:
        if(full && ((wp&0xFFF0)==SC_SCREENSAVE || (wp&0xFFF0)==SC_CLOSE)) return 0;
        break;
    case WM_DISPLAYCHANGE:
        // A monitor came, went or turned. The scene moves over to fit.
        if(full) {app.moved=true; app.settled=app.elapsed()+2;}
        break;
    case WM_POWERBROADCAST:
        if(wp==PBT_POWERSETTINGCHANGE) {
            // Stop drawing while the monitors are off.
            auto *s=reinterpret_cast<POWERBROADCAST_SETTING*>(lp);
            if(IsEqualGUID(s->PowerSetting,GUID_CONSOLE_DISPLAY_STATE) && s->DataLength>=sizeof(DWORD))
                app.paused=*reinterpret_cast<const DWORD*>(s->Data)==0;
            return TRUE;
        }
        break;
    case WM_ERASEBKGND:
        if(w==app.gl) return 1;
        break;
    case WM_PAINT:
        if(w==app.gl) {ValidateRect(w,nullptr); return 0;}
        break;
    case WM_CLOSE:
        app.quit=true;
        return 0;
    case WM_DESTROY:
        // In the preview, Screen Saver Settings destroys our window with its own.
        if(w==app.gl) {app.gl=nullptr; app.quit=true;}
        break;
    }
    return DefWindowProcA(w,msg,wp,lp);
}

void registerClasses() {
    WNDCLASSA c{};
    c.style=CS_OWNDC;
    c.lpfnWndProc=saverProc;
    c.hInstance=app.instance;
    c.lpszClassName="FishScreensaver";
    RegisterClassA(&c);
    // For blanking the screen when OpenGL can't start.
    c.style=0;
    c.hbrBackground=static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    c.lpszClassName="FishScreensaverBlank";
    RegisterClassA(&c);
}

void createContext() {
    app.dc=GetDC(app.gl);
    PIXELFORMATDESCRIPTOR pfd{};
    pfd.nSize=sizeof pfd;
    pfd.nVersion=1;
    pfd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;
    pfd.iPixelType=PFD_TYPE_RGBA;
    pfd.cColorBits=32;
    pfd.cDepthBits=24;
    pfd.iLayerType=PFD_MAIN_PLANE;
    int format=ChoosePixelFormat(app.dc,&pfd);
    if(!format || !SetPixelFormat(app.dc,format,&pfd)) throw std::runtime_error("No OpenGL pixel format.");
    HGLRC legacy=wglCreateContext(app.dc);
    if(!legacy || !wglMakeCurrent(app.dc,legacy)) throw std::runtime_error("Can't start OpenGL.");
    app.context=legacy;
    // Ask for 3.3 with the compatibility profile, as Linux drivers provide.
    auto create=reinterpret_cast<PFNWGLCREATECONTEXTATTRIBSARBPROC>(reinterpret_cast<void(*)()>(wglGetProcAddress("wglCreateContextAttribsARB")));
    if(create) {
        const int attributes[]={WGL_CONTEXT_MAJOR_VERSION_ARB,3,WGL_CONTEXT_MINOR_VERSION_ARB,3,
            WGL_CONTEXT_PROFILE_MASK_ARB,WGL_CONTEXT_COMPATIBILITY_PROFILE_BIT_ARB,0};
        if(HGLRC modern=create(app.dc,nullptr,attributes)) {
            wglMakeCurrent(app.dc,modern);
            wglDeleteContext(legacy);
            app.context=modern;
        }
    }
    GLint major=0,minor=0;
    glGetIntegerv(GL_MAJOR_VERSION,&major);
    glGetIntegerv(GL_MINOR_VERSION,&minor);
    if(major*10+minor<33) throw std::runtime_error("This screensaver needs OpenGL 3.3 or later.");
    if(const char *missing=loadGL())
        throw std::runtime_error(std::string("The graphics driver lacks ")+missing+".");
    if(auto interval=reinterpret_cast<PFNWGLSWAPINTERVALEXTPROC>(reinterpret_cast<void(*)()>(wglGetProcAddress("wglSwapIntervalEXT"))))
        interval(1);
}

void destroyContext() {
    if(app.context) {
        wglMakeCurrent(nullptr,nullptr);
        wglDeleteContext(app.context);
        app.context=nullptr;
    }
    if(app.dc && app.gl) ReleaseDC(app.gl,app.dc);
    app.dc=nullptr;
}

BOOL CALLBACK addMonitor(HMONITOR m,HDC,LPRECT,LPARAM all) {
    MONITORINFO info{};
    info.cbSize=sizeof info;
    RECT *area=reinterpret_cast<RECT*>(all);
    if(GetMonitorInfoA(m,&info)) {
        const RECT before=*area;
        UnionRect(area,&before,&info.rcMonitor);
    }
    return TRUE;
}

// The scene spans every monitor, however they are arranged, as on Linux.
RECT chooseArea() {
    RECT area{0,0,0,0};
    EnumDisplayMonitors(nullptr,nullptr,addMonitor,reinterpret_cast<LPARAM>(&area));
    if(IsRectEmpty(&area)) return {0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN)};
    return area;
}

void pump() {
    MSG m;
    while(PeekMessageA(&m,nullptr,0,0,PM_REMOVE)) {
        if(m.message==WM_QUIT) app.quit=true;
        TranslateMessage(&m);
        DispatchMessageA(&m);
    }
}

void writeBMP(const char *path,int w,int h) {
    const int stride=(w*3+3)&~3;
    std::vector<unsigned char> pixels(size_t(stride)*h);
    glPixelStorei(GL_PACK_ALIGNMENT,4);
    glReadPixels(0,0,w,h,GL_BGR,GL_UNSIGNED_BYTE,pixels.data());
    BITMAPFILEHEADER file{};
    BITMAPINFOHEADER info{};
    file.bfType=0x4D42;
    file.bfOffBits=sizeof file+sizeof info;
    file.bfSize=DWORD(file.bfOffBits+pixels.size());
    info.biSize=sizeof info;
    info.biWidth=w;
    info.biHeight=h;
    info.biPlanes=1;
    info.biBitCount=24;
    FILE *f=fopen(path,"wb");
    if(!f) throw std::runtime_error("Can't write the capture.");
    fwrite(&file,sizeof file,1,f);
    fwrite(&info,sizeof info,1,f);
    fwrite(pixels.data(),1,pixels.size(),f);
    fclose(f);
}

struct Capture {int w=0,h=0; double t=0; const char *path=nullptr;};

int runSaver(HWND parent,const Capture& capture) {
    Settings settings;
    settings.load();
    quality=int(settings.look);
    registerClasses();
    RECT area{0,0,capture.w,capture.h};
    if(app.run==Run::Full) {
        // Physical pixels on every monitor, whatever the scaling.
        using SetContext=BOOL (WINAPI*)(HANDLE);
        HMODULE user=GetModuleHandleA("user32.dll");
        if(auto set=reinterpret_cast<SetContext>(reinterpret_cast<void(*)()>(GetProcAddress(user,"SetProcessDpiAwarenessContext"))))
            set(reinterpret_cast<HANDLE>(-4)); // per monitor, version 2
        else SetProcessDPIAware();
        area=chooseArea();
        app.gl=CreateWindowExA(WS_EX_TOPMOST|WS_EX_TOOLWINDOW,"FishScreensaver",SAVER_NAME,WS_POPUP,
                               area.left,area.top,area.right-area.left,area.bottom-area.top,
                               nullptr,nullptr,app.instance,nullptr);
    } else if(app.run==Run::Preview) {
        GetClientRect(parent,&area);
        app.gl=CreateWindowExA(0,"FishScreensaver",SAVER_NAME,WS_CHILD|WS_VISIBLE,0,0,area.right,area.bottom,
                               parent,nullptr,app.instance,nullptr);
    } else {
        app.gl=CreateWindowExA(0,"FishScreensaver",SAVER_NAME,WS_POPUP,0,0,capture.w,capture.h,
                               nullptr,nullptr,app.instance,nullptr);
    }
    if(!app.gl) return 1;
    int w=area.right-area.left,h=area.bottom-area.top;
    HPOWERNOTIFY power=nullptr;
    std::unique_ptr<Scene> scene;
    Pace pace;
    try {
        createContext();
        glClearColor(0,0,0,1);
        glClear(GL_COLOR_BUFFER_BIT);
        SwapBuffers(app.dc);
        if(app.run!=Run::Preview) {
            ShowWindow(app.gl,SW_SHOW);
            SetForegroundWindow(app.gl);
            SetFocus(app.gl);
        }
        if(app.run==Run::Full) {
            GetCursorPos(&app.mouse);
            power=RegisterPowerSettingNotification(app.gl,&GUID_CONSOLE_DISPLAY_STATE,DEVICE_NOTIFY_WINDOW_HANDLE);
        }
        pump();
        auto built=Clock::now();
        scene.reset(new Scene(w,h));
        if(app.run==Run::Capture) {
            fprintf(stderr,"%s: %s, %d x %d, built in %.2f s\n",SAVER_NAME,glGetString(GL_RENDERER),w,h,
                    Seconds(Clock::now()-built).count());
            scene->setNight(settings.night(),true);
            scene->render(capture.t);
            writeBMP(capture.path,w,h);
            GLenum error=glGetError();
            scene.reset();
            destroyContext();
            DestroyWindow(app.gl);
            return error!=GL_NO_ERROR;
        }
    } catch(const std::exception& e) {
        // Without OpenGL 3.3 the screensaver still blanks the screen.
        if(app.run==Run::Capture) fprintf(stderr,"%s: %s\n",SAVER_NAME,e.what());
        scene.reset();
        destroyContext();
        if(app.run==Run::Capture) return 1;
        if(app.run==Run::Full) {
            DestroyWindow(app.gl);
            app.gl=CreateWindowExA(WS_EX_TOPMOST|WS_EX_TOOLWINDOW,"FishScreensaverBlank",SAVER_NAME,WS_POPUP|WS_VISIBLE,
                                   area.left,area.top,w,h,nullptr,nullptr,app.instance,nullptr);
            SetForegroundWindow(app.gl);
        }
    }
    bool night=settings.night();
    // Lights a new scene, and picks the resolution to draw it at.
    auto ready=[&] {
        scene->setNight(night,true);
        const float scale=pace.init(w,h,int(settings.fps));
        if(scale<1) scene->setScale(scale);
    };
    if(scene) ready();
    timeBeginPeriod(1);
    const auto tick=std::chrono::duration_cast<Clock::duration>(Seconds(1./settings.fps));
    const auto start=Clock::now();
    auto deadline=start;
    double nextClock=10;
    double missed=0; // the scene's clock stops while the monitors are off
    double shown=-1; // marks for the quality are on screen until then
    while(!app.quit) {
        pump();
        if(app.quit) break;
        if(app.run==Run::Preview && !IsWindow(parent)) break;
        auto now=Clock::now();
        double t=Seconds(now-start).count();
        if(t>=nextClock) {
            nextClock=t+10;
            night=settings.night();
        }
        if(app.nextQuality) {
            app.nextQuality=false;
            if(scene) {
                quality=(quality+1)%qualityCount;
                scene.reset();
                destroyContext();
                try {
                    createContext();
                    scene.reset(new Scene(w,h));
                } catch(const std::exception&) {break;}
                ready();
                deadline=Clock::now();
                missed=Seconds(deadline-start).count();
                shown=missed+2.5;
            }
            continue;
        }
        if(app.moved) {
            app.moved=false;
            const RECT next=chooseArea();
            if(!EqualRect(&next,&area)) {
                area=next;
                w=area.right-area.left; h=area.bottom-area.top;
                SetWindowPos(app.gl,HWND_TOPMOST,area.left,area.top,w,h,SWP_NOACTIVATE);
                if(scene) {
                    // Build the scene again to fit, in a new context.
                    scene.reset();
                    destroyContext();
                    try {
                        createContext();
                        scene.reset(new Scene(w,h));
                    } catch(const std::exception&) {break;}
                    ready();
                }
                deadline=Clock::now();
                missed=Seconds(deadline-start).count();
                continue;
            }
        }
        if(!scene || app.paused || now<deadline) {
            DWORD wait=250;
            if(scene && !app.paused)
                wait=DWORD(std::ceil(std::chrono::duration<double,std::milli>(deadline-now).count()));
            MsgWaitForMultipleObjects(0,nullptr,FALSE,wait,QS_ALLINPUT);
            if(app.paused) {
                deadline=Clock::now();
                missed+=Seconds(deadline-now).count();
            }
            continue;
        }
        scene->setNight(night);
        pace.begin();
        scene->render(t-missed);
        pace.end();
        if(t<shown) showQuality(w,h);
        SwapBuffers(app.dc);
        if(pace.update(t)) scene->setScale(pace.scale);
        deadline+=tick;
        if(deadline<=now) deadline=now+tick;
    }
    timeEndPeriod(1);
    if(power) UnregisterPowerSettingNotification(power);
    scene.reset();
    destroyContext();
    if(app.gl) DestroyWindow(app.gl);
    return 0;
}

INT_PTR CALLBACK configProc(HWND d,UINT msg,WPARAM wp,LPARAM) {
    if(msg==WM_INITDIALOG) {
        Settings s;
        s.load();
        SetWindowTextA(d,SAVER_NAME " settings");
        SetDlgItemTextA(d,IDC_TITLE,SAVER_NAME);
        CheckRadioButton(d,IDC_CLOCK,IDC_NIGHT,IDC_CLOCK+int(s.lighting));
        int chosen=1;
        for(int i=0;i<3;++i) {
            char text[48];
            snprintf(text,sizeof text,"%lu frames per second",static_cast<unsigned long>(rates[i]));
            SendDlgItemMessageA(d,IDC_FPS,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(text));
            if(rates[i]==s.fps) chosen=i;
        }
        SendDlgItemMessageA(d,IDC_FPS,CB_SETCURSEL,chosen,0);
        for(const char *text:qualityText) SendDlgItemMessageA(d,IDC_QUALITY,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(text));
        SendDlgItemMessageA(d,IDC_QUALITY,CB_SETCURSEL,s.look,0);
        return TRUE;
    }
    if(msg==WM_COMMAND && LOWORD(wp)==IDOK) {
        Settings s;
        s.lighting=IsDlgButtonChecked(d,IDC_DAY)?AlwaysDay:IsDlgButtonChecked(d,IDC_NIGHT)?AlwaysNight:FollowClock;
        LRESULT i=SendDlgItemMessageA(d,IDC_FPS,CB_GETCURSEL,0,0);
        s.fps=rates[i>=0 && i<3?i:1];
        i=SendDlgItemMessageA(d,IDC_QUALITY,CB_GETCURSEL,0,0);
        if(i>=0 && i<qualityCount) s.look=DWORD(i);
        s.save();
        EndDialog(d,IDOK);
        return TRUE;
    }
    if(msg==WM_COMMAND && LOWORD(wp)==IDCANCEL) {
        EndDialog(d,IDCANCEL);
        return TRUE;
    }
    return FALSE;
}

} // namespace

int WINAPI WinMain(HINSTANCE instance,HINSTANCE,LPSTR line,int) {
    app.instance=instance;
    CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    // Windows passes /s, /p 1234, /c:1234 or nothing, in either case and with - or /.
    const char *p=line;
    while(*p==' ' || *p=='\t') ++p;
    char mode='c';
    HWND window=nullptr;
    Capture capture;
    if(!strncmp(p,"/capture ",9)) {
        // Testing aid: /capture WIDTH HEIGHT SECONDS FILE.bmp renders one frame.
        char *end;
        capture.w=int(strtol(p+9,&end,10));
        capture.h=int(strtol(end,&end,10));
        capture.t=strtod(end,&end);
        while(*end==' ') ++end;
        capture.path=end;
        mode='x';
    } else if(*p=='/' || *p=='-') {
        mode=char(tolower(static_cast<unsigned char>(p[1])));
        p+=2;
        while(*p==':' || *p==' ') ++p;
        window=reinterpret_cast<HWND>(static_cast<uintptr_t>(_strtoui64(p,nullptr,10)));
    }
    int result=0;
    if(mode=='s') {
        app.run=Run::Full;
        result=runSaver(nullptr,capture);
    } else if(mode=='p') {
        if(!window || !IsWindow(window)) return 1;
        app.run=Run::Preview;
        result=runSaver(window,capture);
    } else if(mode=='x') {
        app.run=Run::Capture;
        if(capture.w<16 || capture.h<16 || !*capture.path) return 2;
        result=runSaver(nullptr,capture);
    } else if(mode=='c') {
        DialogBoxParamA(instance,MAKEINTRESOURCEA(IDD_CONFIG),window?window:GetForegroundWindow(),configProc,0);
    } else {
        // /a, the Windows 9x password option, has nothing to do.
    }
    CoUninitialize();
    return result;
}
