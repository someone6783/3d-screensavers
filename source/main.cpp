#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glx.h>
#include <X11/Xutil.h>
#include <X11/XKBlib.h>
#include <X11/keysym.h>
#include <X11/extensions/Xrandr.h>
#include <X11/extensions/dpms.h>
#include <X11/extensions/sync.h>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <poll.h>
#include <unistd.h>
#include <memory>
#ifdef SCENE_FILE
#include SCENE_FILE
constexpr char appName[]=SCENE_NAME;
#elif defined(KOI_POND)
#include "pond/scene.hpp"
#ifdef PONDSIDE
constexpr char appName[]="Pondside";
#else
constexpr char appName[]="Koi Pond";
#endif
#elif defined(REEF_3D)
#include "3d/scene.hpp"
#ifdef FISH_TANK
constexpr char appName[]="Fish Tank";
#else
constexpr char appName[]="Reef 3D";
#endif
#else
#include "aquarium.hpp"
constexpr char appName[]="Reef";
#endif
#include "pace.hpp"
#if defined(REEF_3D) && !defined(KOI_POND) && !defined(SCENE_FILE)
#define HAS_SUBMARINE
#endif
#ifdef REEF_3D
// Screensaver use: draw inside a window owned by xscreensaver, mate-screensaver,
// xfce4-screensaver or the Cinnamon screensaver.
#define SAVER_MODES
#endif
// Desktop: a window of our own that closes on input.
// Hosted: a child of another program's window, which gets the input.
enum class Mode {Desktop,Hosted};
static volatile sig_atomic_t stopSignal=0;

// Milliseconds since the last keyboard or mouse event, from the X server's
// IDLETIME counter. Grabs by other programs (a screen locker) don't hide input.
struct IdleClock {
    Display *d;
    XSyncCounter counter=None;
    explicit IdleClock(Display *display):d(display) {
        int event,error,major,minor,n=0;
        if(!XSyncQueryExtension(d,&event,&error) || !XSyncInitialize(d,&major,&minor)) return;
        XSyncSystemCounter *list=XSyncListSystemCounters(d,&n);
        for(int i=0;i<n;++i) if(!strcmp(list[i].name,"IDLETIME")) counter=list[i].counter;
        if(list) XSyncFreeSystemCounterList(list);
    }
    long long ms() const {
        XSyncValue v;
        if(counter==None || !XSyncQueryCounter(d,counter,&v)) return 0;
        return (long long)XSyncValueHigh32(v)<<32 | XSyncValueLow32(v);
    }
};

#ifdef SAVER_MODES
// The window's title, from _NET_WM_NAME or else WM_NAME.
static std::string windowTitle(Display *d,Window w) {
    std::string title;
    Atom type;
    int format;
    unsigned long count,rest;
    unsigned char *data=nullptr;
    if(XGetWindowProperty(d,w,XInternAtom(d,"_NET_WM_NAME",False),0,256,False,XInternAtom(d,"UTF8_STRING",False),
                          &type,&format,&count,&rest,&data)==Success && data && format==8)
        title.assign(reinterpret_cast<char*>(data),count);
    if(data) XFree(data);
    char *name=nullptr;
    if(title.empty() && XFetchName(d,w,&name) && name) title=name;
    if(name) XFree(name);
    return title;
}

static bool nightByClock() {
    time_t now=time(nullptr);
    tm local;
    localtime_r(&now,&local);
    return local.tm_hour<6 || local.tm_hour>=19;
}
#endif
using Clock=std::chrono::steady_clock;
using Seconds=std::chrono::duration<double>;

struct Bounds {
    int x,y,w,h,monitors;
};

Bounds desktop(Display *d,Window root) {
    int screen=DefaultScreen(d), maj=1,min=5;
    int width=DisplayWidth(d,screen),height=DisplayHeight(d,screen);
    Bounds all={0,0,width,height,1};
    if(!XRRQueryVersion(d,&maj,&min) || maj*100+min<105) return all;
    int n=0;
    XRRMonitorInfo *m=XRRGetMonitors(d,root,True,&n);
    if(!m || !n) return all;
    // The scene spans every monitor, however they are arranged.
    int x0=m[0].x,y0=m[0].y,x1=x0,y1=y0;
    for(int i=0;i<n;++i) {
        x0=std::min(x0,m[i].x); x1=std::max(x1,m[i].x+m[i].width);
        y0=std::min(y0,m[i].y); y1=std::max(y1,m[i].y+m[i].height);
    }
    Bounds result={x0,y0,x1-x0,y1-y0,n};
    XRRFreeMonitors(m);
    return result;
}

struct View {
    Display *d;
    Window root,window,previous=None;
    int focusMode=0,randrEvent=-1;
    GLXContext context=nullptr;
    GLXFBConfig config=nullptr;
    Bounds area;
    int mx=0,my=0;
    double nextCheck=2;
    bool dpms=false;
    bool night=false,summon=false,nDown=false;
    bool nextQuality=false;
    Mode mode;
    Window host;
    bool closeOnInput;      // close at any input, even input grabbed by the host
    IdleClock idle;
    long long lastIdle=0;
    bool paused=false;      // the display is asleep; skip drawing
    double resizedAt=-1;    // the window or the layout of the monitors changed at this time
    double settled=.33;     // the pointer may jump by itself before then
    View(Display* display,Mode m=Mode::Desktop,Window parent=None,bool wake=false)
        :d(display),root(DefaultRootWindow(d)),mode(m),host(parent?parent:root),closeOnInput(wake),idle(display) {
        if(mode==Mode::Hosted) {
            XWindowAttributes ha;
            if(!XGetWindowAttributes(d,host,&ha)) throw std::runtime_error("The screensaver window has gone.");
            area=hostArea(ha.width,ha.height);
        } else area=desktop(d,root);
        if(closeOnInput && idle.counter==None)
            throw std::runtime_error("The X server doesn't report idle time.");
        const int attributes[]={GLX_X_RENDERABLE,True,GLX_DRAWABLE_TYPE,GLX_WINDOW_BIT,
#ifdef REEF_3D
            GLX_DEPTH_SIZE,16,
#endif
            GLX_RENDER_TYPE,GLX_RGBA_BIT,GLX_DOUBLEBUFFER,True,GLX_RED_SIZE,8,GLX_GREEN_SIZE,8,
            GLX_BLUE_SIZE,8,GLX_CONFIG_CAVEAT,GLX_NONE,None};
        int n=0;
        int screen=DefaultScreen(d);
        GLXFBConfig *options=glXChooseFBConfig(d,screen,attributes,&n);
        if(!options || !n) throw std::runtime_error("No double-buffered OpenGL visual.");
        int index=0,score=100000;
        for(int i=0;i<n;++i) {
            auto attr=[&](int name) {
                int v=0; glXGetFBConfigAttrib(d,options[i],name,&v); return v;
            };
            int cost=attr(GLX_SAMPLES)*128+attr(GLX_DEPTH_SIZE)+attr(GLX_STENCIL_SIZE)
                     +attr(GLX_ALPHA_SIZE)+attr(GLX_STEREO)*128+abs(attr(GLX_RED_SIZE)-8)*256;
            if(cost<score) {index=i; score=cost;}
        }
        config=options[index];
        XVisualInfo *vi=glXGetVisualFromFBConfig(d,config);
        XFree(options);
        if(!vi) throw std::runtime_error("No matching X11 visual.");
        XSetWindowAttributes a{};
        a.colormap=XCreateColormap(d,root,vi->visual,AllocNone);
        a.override_redirect=True;
        a.background_pixel=0; a.border_pixel=0;
        unsigned long fields=CWColormap|CWBackPixel|CWBorderPixel|CWEventMask;
        if(mode==Mode::Hosted) {
            // A child window with our own visual, so any host window works.
            // Input reaches the host, which ends the screensaver.
            a.event_mask=0;
            if(host==root) fields|=CWOverrideRedirect;
            XSelectInput(d,host,StructureNotifyMask);
            window=XCreateWindow(d,host,area.x,area.y,area.w,area.h,0,vi->depth,InputOutput,vi->visual,fields,&a);
        } else {
            a.event_mask=KeyPressMask|KeyReleaseMask|ButtonPressMask|PointerMotionMask|FocusChangeMask|StructureNotifyMask;
            Bool repeat;
            XkbSetDetectableAutoRepeat(d,True,&repeat);
            Pixmap blank=XCreateBitmapFromData(d,root,"",1,1);
            XColor black{};
            a.cursor=XCreatePixmapCursor(d,blank,blank,&black,&black,0,0);
            XFreePixmap(d,blank);
            window=XCreateWindow(d,root,area.x,area.y,area.w,area.h,0,vi->depth,InputOutput,vi->visual,
                fields|CWOverrideRedirect|CWCursor,&a);
        }
        XFree(vi);
        XStoreName(d,window,appName);
        XClassHint hint{const_cast<char*>("reef"),const_cast<char*>("Reef")};
        XSetClassHint(d,window,&hint);
        int err,ev;
        dpms=DPMSQueryExtension(d,&ev,&err) && DPMSCapable(d);
        if(mode!=Mode::Hosted && XRRQueryExtension(d,&randrEvent,&err))
            XRRSelectInput(d,root,RRScreenChangeNotifyMask|RRCrtcChangeNotifyMask|
                                  RROutputChangeNotifyMask|RRResourceChangeNotifyMask);
        context=glXCreateNewContext(d,config,GLX_RGBA_TYPE,nullptr,True);
        if(!context || !glXMakeCurrent(d,window,context))
            throw std::runtime_error("Can't initialize the OpenGL context.");
        GLint major=0,minor=0;
        glGetIntegerv(GL_MAJOR_VERSION,&major); glGetIntegerv(GL_MINOR_VERSION,&minor);
        if(major*10+minor<33) throw std::runtime_error("OpenGL 3.3 is required.");
    }
    // A host covering the whole screen, like a screen locker's window, can be
    // larger than the monitors; leave out what none of them shows.
    Bounds hostArea(int w,int h) {
        int screen=DefaultScreen(d);
        if(w==DisplayWidth(d,screen) && h==DisplayHeight(d,screen)) return desktop(d,root);
        return {0,0,w,h,1};
    }
    // Releases every GPU resource of the old scene before a new size.
    void recreateContext() {
        glXMakeCurrent(d,None,nullptr);
        glXDestroyContext(d,context);
        context=glXCreateNewContext(d,config,GLX_RGBA_TYPE,nullptr,True);
        if(!context || !glXMakeCurrent(d,window,context))
            throw std::runtime_error("Can't initialize the OpenGL context.");
    }
    void show() {
        if(mode==Mode::Desktop) {
            XGetInputFocus(d,&previous,&focusMode);
            Window r,c; int x,y; unsigned mask;
            XQueryPointer(d,root,&r,&c,&mx,&my,&x,&y,&mask);
            XMapRaised(d,window);
            XSetInputFocus(d,window,RevertToPointerRoot,CurrentTime);
        } else XMapWindow(d,window);
        if(closeOnInput) lastIdle=idle.ms();
        XFlush(d);
    }
    bool relaid(const Bounds& b) const {return area.w!=b.w || area.h!=b.h || area.x!=b.x || area.y!=b.y;}
    bool done(double seconds) {
        if(stopSignal) return true;
        while(XPending(d)) {
            XEvent e;
            XNextEvent(d,&e);
            if(mode==Mode::Hosted) {
                if(e.xany.window!=host) continue;
                if(e.type==DestroyNotify) return true;
                if(e.type==ConfigureNotify) {
                    Bounds b=hostArea(e.xconfigure.width,e.xconfigure.height);
                    if(relaid(b)) {
                        area=b;
                        XMoveResizeWindow(d,window,area.x,area.y,area.w,area.h);
                        resizedAt=seconds;
                    }
                }
                continue;
            }
#ifdef REEF_3D
            if(e.type==KeyPress || e.type==KeyRelease) {
                KeySym key=XLookupKeysym(&e.xkey,0);
                if(key==XK_n) {
                    if(e.type==KeyPress && !nDown) night=!night;
                    nDown=e.type==KeyPress;
                    continue;
                }
                if(key==XK_g) {
                    if(e.type==KeyPress) nextQuality=true;
                    continue;
                }
#ifdef HAS_SUBMARINE
                if(key==XK_s) {
                    if(e.type==KeyPress) summon=true;
                    continue;
                }
#endif
            }
#endif
            if(e.type==KeyPress || e.type==ButtonPress || e.type==UnmapNotify) return true;
            if(e.type==FocusOut && e.xfocus.mode==NotifyNormal) {
                // Going from PointerRoot to an explicit focus can itself produce
                // a FocusOut/FocusIn pair as the window opens.
                Window focused; int mode;
                XGetInputFocus(d,&focused,&mode);
                if(focused!=window) return true;
            }
            if(e.type==MotionNotify) {
                int x=e.xmotion.x_root,y=e.xmotion.y_root;
                if(seconds<settled) {mx=x; my=y;}
                if(abs(x-mx)+abs(y-my)>6) {
#ifdef SAVER_MODES
                    // The server moves the pointer when the part of the desktop
                    // under it goes, and this can arrive before the news.
                    if(relaid(desktop(d,root))) {
                        mx=x; my=y;
                        settled=seconds+1;
                        nextCheck=0;
                        continue;
                    }
#endif
                    return true;
                }
            }
            if(randrEvent>=0 && (e.type==randrEvent+RRScreenChangeNotify || e.type==randrEvent+RRNotify)) {
                if(e.type==randrEvent+RRScreenChangeNotify) XRRUpdateConfiguration(&e);
                nextCheck=0;
            }
        }
        if(closeOnInput) {
            // Any key press or mouse movement, even into the host's grab.
            long long ms=idle.ms();
            if(ms<lastIdle) return true;
            lastIdle=ms;
        }
        // Logical monitors can disappear with no physical RandR change. Check
        // at low frequency and stop drawing when the display goes to sleep.
        if(seconds>=nextCheck) {
            nextCheck=seconds+2;
            if(mode!=Mode::Hosted) {
                auto b=desktop(d,root);
                if(relaid(b)) {
#ifdef SAVER_MODES
                    // A monitor came, went or turned: move over and fit the
                    // scene to the new layout.
                    area=b;
                    XMoveResizeWindow(d,window,area.x,area.y,area.w,area.h);
                    resizedAt=seconds;
                    settled=seconds+1;
#else
                    return true;
#endif
                }
            }
            CARD16 power; BOOL enabled;
            bool asleep=dpms && DPMSInfo(d,&power,&enabled) && enabled && power!=DPMSModeOn;
            // A screensaver host decides when to stop, so only pause.
            if(mode==Mode::Desktop && asleep) return true;
            paused=asleep;
        }
        return false;
    }
    ~View() {
        if(previous!=None) {
            Window current; int mode;
            XGetInputFocus(d,&current,&mode);
            if(current==window) {
                // The window that launched us might have disappeared meanwhile.
                auto old=XSetErrorHandler([](Display*,XErrorEvent*){return 0;});
                XSetInputFocus(d,previous,focusMode,CurrentTime);
                XSync(d,False);
                XSetErrorHandler(old);
            }
        }
        glXMakeCurrent(d,None,nullptr);
        glXDestroyContext(d,context);
        XDestroyWindow(d,window);
    }
};

#ifdef REEF_TEST
void capture(View &v,Scene &scene,double seconds,const char* path) {
    auto b=v.area;
    scene.render(seconds);
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    std::vector<unsigned char> rgb(b.w*b.h*3);
    glReadPixels(0,0,b.w,b.h,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());
    png_image png{};
    png.version=PNG_IMAGE_VERSION; png.width=b.w; png.height=b.h; png.format=PNG_FORMAT_RGB;
    if(!png_image_write_to_file(&png,path,0,rgb.data(),-b.w*3,nullptr))
        throw std::runtime_error(png.message);
}
#endif

int main(int argc,char **argv) try {
    int fps=30;
#ifdef REEF_3D
#ifdef REEF_NIGHT
    bool night=true;
#else
    bool night=false;
#endif
#endif
#ifdef REEF_TEST
    double duration=0;
    bool benchmark=false,paced=false; // --paced lets the resolution adapt
#else
    constexpr bool paced=true;
#endif
#ifdef SAVER_MODES
    Mode mode=Mode::Desktop;
    Window host=None;
    const char *inside=nullptr;
    bool clock=false,closeOnInput=false;
    double after=0;
#endif
#ifdef REEF_3D
    quality=savedQuality();
#endif
    for(int i=1;i<argc;++i) {
        if(!strcmp(argv[i],"--fps") && i+1<argc) {
            char *end;
            long n=strtol(argv[++i],&end,10);
            if(*end || n<10 || n>60) throw std::runtime_error("Choose a rate from 10 to 60 fps.");
            fps=(int)n;
        }
#ifdef REEF_3D
        else if(!strcmp(argv[i],"--night")) night=true;
        else if(!strcmp(argv[i],"--day")) night=false;
        else if(!strcmp(argv[i],"--quality") && i+1<argc) {
            quality=qualityNamed(argv[++i]);
            if(quality<0) throw std::runtime_error("Choose the quality: efficient, balanced, realistic or ultra.");
        }
#endif
#ifdef SAVER_MODES
        else if(!strcmp(argv[i],"--clock")) clock=true;
        else if(!strcmp(argv[i],"--root") || !strcmp(argv[i],"-root")) {
            // xscreensaver, mate-screensaver and xfce4-screensaver name their window here.
            mode=Mode::Hosted;
            if(const char *id=getenv("XSCREENSAVER_WINDOW")) host=strtoul(id,nullptr,0);
        } else if((!strcmp(argv[i],"--window-id") || !strcmp(argv[i],"-window-id")) && i+1<argc) {
            mode=Mode::Hosted;
            host=strtoul(argv[++i],nullptr,0);
            if(!host) throw std::runtime_error("Give the window ID in decimal or 0x hexadecimal.");
        } else if(!strcmp(argv[i],"--inside") && i+1<argc) {
            mode=Mode::Hosted;
            inside=argv[++i];
        } else if(!strcmp(argv[i],"--close-on-input")) closeOnInput=true;
        else if(!strcmp(argv[i],"--after") && i+1<argc) {
            char *end;
            after=strtod(argv[++i],&end);
            if(*end || after<0 || after>86400) throw std::runtime_error("Give --after in seconds.");
        }
#endif
#ifdef REEF_TEST
        else if(!strcmp(argv[i],"--capture")) break;
        else if(!strcmp(argv[i],"--paced")) paced=true;
        else if(!strcmp(argv[i],"--benchmark") && i+1<argc) {
            benchmark=true; duration=atof(argv[++i]);
        } else if(!strcmp(argv[i],"--duration") && i+1<argc) duration=atof(argv[++i]);
#endif
        else {
#ifdef REEF_3D
            printf("%s [--fps 10..60] [--quality efficient|balanced|realistic|ultra] [--night | --day]"
#ifdef SAVER_MODES
                   " [--clock]\n    [--root | --window-id ID | --inside TITLE] [--close-on-input] [--after SECONDS]\n"
                   "--clock follows the time of day, with night from 7 pm to 6 am.\n"
                   "--root draws in the window named by XSCREENSAVER_WINDOW, for xscreensaver,\n"
                   "  mate-screensaver and xfce4-screensaver. --window-id draws in any window, and\n"
                   "  --inside in the window with that title, such as a screen locker's.\n"
                   "--close-on-input closes at any key press or mouse movement, even when another\n"
                   "  program holds the input. --after first waits for that many idle seconds.\n"
#endif
                   "\nG steps through the four levels of quality, and N changes the lighting.\n"
#ifdef HAS_SUBMARINE
                   "S calls the submarine.\n"
#endif
                   "Move the mouse, click or press any other key to quit.\n",appName
                   );
#else
            printf("%s [--fps 10..60]\nStarts the aquarium across your monitors (default 30 fps).\n"
                   "Move the mouse, click, or press any key to quit.\n",appName);
#endif
            return strcmp(argv[i],"--help")!=0;
        }
    }
    std::unique_ptr<Display,decltype(&XCloseDisplay)> display(XOpenDisplay(nullptr),XCloseDisplay);
    if(!display) throw std::runtime_error("No X11 display. Start the aquarium from your desktop.");
#ifdef SAVER_MODES
    if(mode!=Mode::Desktop) {
        // The screensaver host stops us with a signal.
        struct sigaction stop{};
        stop.sa_handler=[](int) {stopSignal=1;};
        for(int s:{SIGTERM,SIGINT,SIGHUP}) sigaction(s,&stop,nullptr);
    }
    if(after>0) {
        IdleClock idle(display.get());
        if(idle.counter==None) throw std::runtime_error("The X server doesn't report idle time.");
        while(!stopSignal && idle.ms()<after*1000) {
            timespec quarter={0,250000000};
            nanosleep(&quarter,nullptr);
        }
        if(stopSignal) return 0;
    }
    if(inside) {
        // The window may still be on its way; give up quietly if it never comes.
        // Windows can also vanish while we look.
        host=None;
        auto quiet=XSetErrorHandler([](Display*,XErrorEvent*) {return 0;});
        for(int tries=0;tries<100 && !stopSignal && host==None;++tries) {
            Window r,p,*children=nullptr;
            unsigned n=0;
            if(XQueryTree(display.get(),DefaultRootWindow(display.get()),&r,&p,&children,&n)) {
                for(unsigned k=n;k-- && host==None;) {
                    XWindowAttributes wa;
                    if(XGetWindowAttributes(display.get(),children[k],&wa) && wa.map_state==IsViewable &&
                       windowTitle(display.get(),children[k])==inside)
                        host=children[k];
                }
                if(children) XFree(children);
            }
            if(host==None) {
                timespec tenth={0,100000000};
                nanosleep(&tenth,nullptr);
            }
        }
        XSetErrorHandler(quiet);
        if(host==None) return 0;
    }
    if(clock) night=nightByClock();
    bool clockNight=night;
    double nextClock=10;
    // The host destroys its window, and ours with it, when the screensaver ends.
    // Drawing can't continue then, and some drivers fail if asked to.
    if(mode==Mode::Hosted) XSetErrorHandler([](Display*,XErrorEvent*)->int {_exit(0);});
    View view(display.get(),mode,host,closeOnInput);
#else
    View view(display.get());
#endif
    std::unique_ptr<Scene> owner(new Scene(view.area.w,view.area.h));
    Scene *scene=owner.get();
    Pace pace;
    auto fit=[&] {
        float scale=pace.init(view.area.w,view.area.h,fps);
#ifdef REEF_TEST
        if(const char *s=getenv("SCALE")) scale=pace.scale=atof(s);
#endif
#ifdef REEF_3D
        scene->setScale(scale);
#else
        (void)scale;
#endif
    };
    fit();
#ifdef REEF_3D
    view.night=night;
    scene->setNight(night,true);
#endif
#ifdef REEF_TEST
    printf("%s, %d screens, %d x %d, %d fps\n",glGetString(GL_RENDERER),view.area.monitors,view.area.w,view.area.h,fps);
    for(int i=1;i<argc;i++) if(!strcmp(argv[i],"--capture")) {
        for(++i;i+1<argc;i+=2) capture(view,*scene,atof(argv[i]),argv[i+1]);
        return glGetError()!=GL_NO_ERROR;
    }
    GLuint timer[8]; glGenQueries(8,timer);
    unsigned frames=0,timed=0,samples=0; double total=0;
    if(!benchmark)
#endif
    view.show();
#ifdef SAVER_MODES
    // Tells a screensaver helper that the scene is now on screen.
    puts("showing");
    fflush(stdout);
#endif
    const auto tick=std::chrono::duration_cast<Clock::duration>(Seconds(1./fps));
    auto start=Clock::now(),deadline=start;
    pollfd fd{ConnectionNumber(view.d),POLLIN,0};
    double missed=0; // the scene's clock stops while the display sleeps
#ifdef REEF_3D
    double shown=-1; // marks for the quality are on screen until then
    // Builds the scene again, for another size or quality.
    auto rebuild=[&] {
        owner.reset();
        view.recreateContext();
        owner.reset(new Scene(view.area.w,view.area.h));
        scene=owner.get();
        scene->setNight(view.night,true);
        fit();
#ifdef REEF_TEST
        glGenQueries(8,timer); // the old ones went with their context
        timed=0;
#endif
    };
#endif
    for(;;) {
        auto now=Clock::now();
        double time=Seconds(now-start).count();
        if(view.done(time)) break;
#ifdef SAVER_MODES
        if(view.resizedAt>=0 && time-view.resizedAt>.3) {
            // The host window changed size: build the scene again to fit.
            view.resizedAt=-1;
            rebuild();
            deadline=Clock::now();
            missed=Seconds(deadline-start).count();
            continue;
        }
        if(view.nextQuality) {
            view.nextQuality=false;
            quality=(quality+1)%qualityCount;
            rebuild();
            deadline=Clock::now();
            missed=Seconds(deadline-start).count();
            shown=missed+2.5;
            continue;
        }
        if(clock && time>=nextClock) {
            nextClock=time+10;
            bool n=nightByClock();
            if(n!=clockNight) {clockNight=n; view.night=n;}
        }
        if(view.paused) {
            timespec quarter={0,250000000};
            ppoll(&fd,1,&quarter,nullptr);
            deadline=Clock::now();
            missed+=Seconds(deadline-now).count();
            continue;
        }
#endif
        if(now<deadline) {
            auto wait=std::chrono::duration_cast<std::chrono::nanoseconds>(deadline-now).count();
            timespec delay={0,wait};
            ppoll(&fd,1,&delay,nullptr);
            continue;
        }
#ifdef REEF_TEST
        if(duration>0 && time>=duration) break;
        ++frames;
        if(!paced) {
        if(timed>unsigned(fps)+8) {
            GLuint64 ns;
            glGetQueryObjectui64v(timer[timed%8],GL_QUERY_RESULT,&ns);
            total+=ns*1.e-6;
            ++samples;
        }
        glBeginQuery(GL_TIME_ELAPSED,timer[timed++%8]);
        }
#endif
#ifdef REEF_3D
        scene->setNight(view.night);
#ifdef HAS_SUBMARINE
        if(view.summon) {
            scene->callSub(time-missed);
            view.summon=false;
        }
#endif
#endif
        if(paced) pace.begin();
        scene->render(time-missed);
        if(paced) pace.end();
#ifdef REEF_TEST
        if(!paced) glEndQuery(GL_TIME_ELAPSED);
#endif
#ifdef REEF_3D
        if(time<shown) showQuality(view.area.w,view.area.h);
#endif
        glXSwapBuffers(view.d,view.window);
#ifdef REEF_3D
        if(paced && pace.update(time)) {
            scene->setScale(pace.scale);
#ifdef REEF_TEST
            fprintf(stderr,"%.1f s: drawn at %.0f%% of the window's size\n",time,pace.scale*100);
#endif
        }
#endif
        deadline+=tick;
        if(deadline<=now) deadline=now+tick;
    }
#ifdef REEF_TEST
    printf("%u frames, %.2f fps, %.3f ms GPU/frame over %u samples, GL error %d\n",
        frames,frames/Seconds(Clock::now()-start).count(),total/std::max(1u,samples),samples,glGetError());
#endif
    return 0;
} catch(const std::exception& e) {
    fprintf(stderr,"%s: %s\n",appName,e.what());
    return 1;
}
