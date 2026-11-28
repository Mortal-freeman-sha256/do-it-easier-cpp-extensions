#include "easyX_extension_for_cpp"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <GL/gl.h>
#include <GL/glx.h>
#include <map>
#include <set>
#include <vector>
#include <variant>
#include <thread>
#include <mutex>
#include <atomic>
#include <sstream>
#include <cmath>
#include <cctype>
#include <algorithm>

namespace easyx {
size::size(const std::string& s){char c;std::stringstream ss(s);ss>>x>>c>>y;}
struct DText{std::string t;int x,y,d;std::string c;};
struct DRect{int x,y,w,h;std::string c;FillMode m;};
struct DCirc{int x,y,r;std::string c;FillMode m;};
struct DLine{int x1,y1,x2,y2;std::string c;float th;};
using Cmd=std::variant<DText,DRect,DCirc,DLine>;
struct Btn{std::string id,txt,bg,fg;Shape sh;int x,y,w,h;bool clicked=false;bool hovered=false;};
struct Inp{std::string id,prompt,buffer,bg,fg,filter;int x,y,w,h;int* i_ptr=0;std::string* s_ptr=0;bool submitted=false;};

struct Win{
    Display* d=0; Window w=0; GLXContext glc=0; Atom del=0; int W=100,H=100;
    std::string bg="black"; std::vector<Cmd> cmds; std::vector<Btn> btns; std::vector<Inp> inps;
    std::set<std::string> keys_down;
    std::atomic<bool> run{true}, closed{false}, input_done{false}, dirty{true};
    std::thread th;
};

static std::map<std::string,Win*> wins; static std::mutex mtx; static std::string last; static bool inited=false;
static Win* get(const std::string& n){auto it=wins.find(n.empty()?last:n);return it!=wins.end()?it->second:0;}

struct RGB{float r,g,b;};
static RGB parse_rgb(Display* d,int s,const std::string& n){
    XColor e,c;
    if(XAllocNamedColor(d,DefaultColormap(d,s),n.c_str(),&c,&e))
        return {c.red/65535.0f, c.green/65535.0f, c.blue/65535.0f};
    return {0.0f,0.0f,0.0f};
}

static std::pair<int,int> calc_pos(Win* w,const pos& p,int bw,int bh){
    if(!p.use_anchor) return {p.x,p.y};
    if(p.anchor==top_centre) return {w->W/2, bh/2+20};
    if(p.anchor==bottom_centre) return {w->W/2, w->H-bh/2-20};
    if(p.anchor==top_right) return {w->W-bw/2-20, bh/2+20};
    if(p.anchor==top_left) return {bw/2+20, bh/2+20};
    return {w->W/2, w->H/2};
}

static void draw_gl_text(Display* d,const std::string& txt,int x,int y,int sz,RGB col){
    if(txt.empty()) return;
    XFontStruct* f=XLoadQueryFont(d,("-*-*-*-r-*-*-"+std::to_string(sz)+"-*-*-*-*-*-*-*").c_str());
    if(!f) f=XLoadQueryFont(d,"fixed");
    if(!f) return;
    GLuint base=glGenLists(256);
    glXUseXFont(f->fid, 0, 256, base);
    glColor3f(col.r,col.g,col.b);
    glRasterPos2i(x, y);
    glListBase(base);
    glCallLists(txt.size(), GL_UNSIGNED_BYTE, txt.c_str());
    glDeleteLists(base, 256);
    XFreeFont(d, f);
}

static void draw_gl_circle(float cx,float cy,float r,FillMode m,RGB c1,RGB c2){
    int segs=64;
    glBegin(m==full?GL_TRIANGLE_FAN:GL_LINE_LOOP);
    if(m==full){ glColor3f(c1.r,c1.g,c1.b); glVertex2f(cx,cy); }
    glColor3f(c2.r,c2.g,c2.b);
    for(int i=0;i<=segs;i++){
        float a=2.0f*3.1415926f*i/segs;
        glVertex2f(cx+std::cos(a)*r, cy+std::sin(a)*r);
    }
    glEnd();
}

static void render_gpu(Win* w){
    if(!w||!w->d||w->closed) return;
    glXMakeCurrent(w->d, w->w, w->glc);
    glViewport(0, 0, w->W, w->H);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    glOrtho(0, w->W, w->H, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();

    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH); glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);

    int s=DefaultScreen(w->d);
    RGB bg=parse_rgb(w->d,s,w->bg);
    glClearColor(bg.r,bg.g,bg.b,1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    for(auto& cmd:w->cmds){
        if(auto* t=std::get_if<DText>(&cmd)){
            draw_gl_text(w->d, t->t, t->x, t->y, t->d, parse_rgb(w->d,s,t->c));
        }else if(auto* r=std::get_if<DRect>(&cmd)){
            RGB c=parse_rgb(w->d,s,r->c); glColor3f(c.r,c.g,c.b);
            glBegin(r->m==full?GL_QUADS:GL_LINE_LOOP);
            glVertex2i(r->x,r->y); glVertex2i(r->x+r->w,r->y);
            glVertex2i(r->x+r->w,r->y+r->h); glVertex2i(r->x,r->y+r->h);
            glEnd();
        }else if(auto* c=std::get_if<DCirc>(&cmd)){
            RGB col=parse_rgb(w->d,s,c->c);
            RGB light={std::min(1.0f,col.r*1.25f),std::min(1.0f,col.g*1.25f),std::min(1.0f,col.b*1.25f)};
            draw_gl_circle(c->x,c->y,c->r,c->m,light,col);
        }else if(auto* ln=std::get_if<DLine>(&cmd)){
            RGB col=parse_rgb(w->d,s,ln->c); glColor3f(col.r,col.g,col.b);
            glLineWidth(ln->th);
            glBegin(GL_LINES); glVertex2i(ln->x1,ln->y1); glVertex2i(ln->x2,ln->y2); glEnd();
            glLineWidth(1.0f);
        }
    }

    for(auto& b:w->btns){
        RGB base=parse_rgb(w->d,s,b.bg);
        float k=b.hovered?1.25f:1.0f;
        RGB top={std::min(1.0f,base.r*1.3f*k),std::min(1.0f,base.g*1.3f*k),std::min(1.0f,base.b*1.3f*k)};
        RGB bot={base.r*0.75f*k,base.g*0.75f*k,base.b*0.75f*k};
        if(b.sh==circle){
            int r=std::min(b.w,b.h)/2;
            draw_gl_circle(b.x+3,b.y+4,r,full,{0,0,0},{0,0,0});
            draw_gl_circle(b.x,b.y,r,full,top,bot);
        }else{
            int lx=b.x-b.w/2, ty=b.y-b.h/2;
            glColor4f(0,0,0,0.4f);
            glBegin(GL_QUADS); glVertex2i(lx+4,ty+5); glVertex2i(lx+b.w+4,ty+5); glVertex2i(lx+b.w+4,ty+b.h+5); glVertex2i(lx+4,ty+b.h+5); glEnd();
            glBegin(GL_QUADS);
            glColor3f(top.r,top.g,top.b); glVertex2i(lx,ty); glVertex2i(lx+b.w,ty);
            glColor3f(bot.r,bot.g,bot.b); glVertex2i(lx+b.w,ty+b.h); glVertex2i(lx,ty+b.h);
            glEnd();
        }
        draw_gl_text(w->d, b.txt, b.x - (int)b.txt.size()*4, b.y+5, 16, parse_rgb(w->d,s,b.fg));
    }

    for(auto& in:w->inps){
        int lx=in.x-in.w/2, ty=in.y-in.h/2;
        RGB bgc=parse_rgb(w->d,s,in.bg), fgc=parse_rgb(w->d,s,in.fg);
        glColor3f(bgc.r,bgc.g,bgc.b);
        glBegin(GL_QUADS); glVertex2i(lx,ty); glVertex2i(lx+in.w,ty); glVertex2i(lx+in.w,ty+in.h); glVertex2i(lx,ty+in.h); glEnd();
        glLineWidth(2.0f); glColor3f(0.2f,0.6f,1.0f);
        glBegin(GL_LINE_LOOP); glVertex2i(lx,ty); glVertex2i(lx+in.w,ty); glVertex2i(lx+in.w,ty+in.h); glVertex2i(lx,ty+in.h); glEnd();
        glLineWidth(1.0f);
        std::string line=in.prompt+in.buffer+(in.submitted?"":"_");
        draw_gl_text(w->d, line, lx+12, in.y+5, 16, fgc);
    }
    glXSwapBuffers(w->d, w->w);
}
void make_window_impl(name n,size sz,disp_name dn){
    std::lock_guard<std::mutex> l(mtx); if(!inited){XInitThreads();inited=true;}
    Display* d=XOpenDisplay(0); if(!d)return; int s=DefaultScreen(d);
    int att[]={GLX_RGBA, GLX_DEPTH_SIZE, 24, GLX_DOUBLEBUFFER, None};
    XVisualInfo* vi=glXChooseVisual(d,s,att); if(!vi)return;
    Colormap cmap=XCreateColormap(d,RootWindow(d,s),vi->visual,AllocNone);
    XSetWindowAttributes swa; swa.colormap=cmap;
    swa.event_mask=ExposureMask|StructureNotifyMask|ButtonPressMask|PointerMotionMask|KeyPressMask|KeyReleaseMask;
    Window w=XCreateWindow(d,RootWindow(d,s),100,100,sz.x,sz.y,0,vi->depth,InputOutput,vi->visual,CWColormap|CWEventMask,&swa);
    XStoreName(d,w,dn.val.c_str()); Atom del=XInternAtom(d,"WM_DELETE_WINDOW",False); XSetWMProtocols(d,w,&del,1);
    XMapWindow(d,w);
    GLXContext glc=glXCreateContext(d,vi,NULL,GL_TRUE);
    XFree(vi);

    auto* wd=new Win(); wd->d=d; wd->w=w; wd->glc=glc; wd->del=del; wd->W=sz.x; wd->H=sz.y;
    wd->th=std::thread([wd](){
        while(wd->run){
            {
                std::lock_guard<std::mutex> l(mtx);
                while(XPending(wd->d)>0){
                    XEvent e; XNextEvent(wd->d,&e);
                    if(e.type==ConfigureNotify){wd->W=e.xconfigure.width;wd->H=e.xconfigure.height;}
                    else if(e.type==MotionNotify){
                        int mx=e.xmotion.x,my=e.xmotion.y;
                        for(auto& b:wd->btns){
                            if(b.sh==circle){int r=std::min(b.w,b.h)/2;b.hovered=(std::hypot(mx-b.x,my-b.y)<=r);}
                            else{b.hovered=(mx>=b.x-b.w/2&&mx<=b.x+b.w/2&&my>=b.y-b.h/2&&my<=b.y+b.h/2);}
                        }
                    }else if(e.type==ButtonPress){
                        int mx=e.xbutton.x,my=e.xbutton.y;
                        for(auto& b:wd->btns){
                            if(b.sh==circle){int r=std::min(b.w,b.h)/2;if(std::hypot(mx-b.x,my-b.y)<=r)b.clicked=true;}
                            else{if(mx>=b.x-b.w/2&&mx<=b.x+b.w/2&&my>=b.y-b.h/2&&my<=b.y+b.h/2)b.clicked=true;}
                        }
                    }else if(e.type==KeyPress){
                        char buf[16]; KeySym ks; int len=XLookupString(&e.xkey,buf,sizeof(buf),&ks,0);
                        const char* kn=XKeysymToString(ks); if(kn) wd->keys_down.insert(kn);
                        for(auto& in:wd->inps){
                            if(in.submitted) continue;
                            if(ks==XK_Return||ks==XK_KP_Enter){
                                in.submitted=true;
                                if(in.s_ptr) *in.s_ptr=in.buffer;
                                if(in.i_ptr){try{*in.i_ptr=in.buffer.empty()?0:std::stoi(in.buffer);}catch(...){*in.i_ptr=0;}}
                                wd->input_done=true;
                            }else if(ks==XK_BackSpace){if(!in.buffer.empty())in.buffer.pop_back();}
                            else if(len>0&&std::isprint((unsigned char)buf[0])){
                                char ch=buf[0]; bool ok=true;
                                if(in.filter=="numbers") ok=std::isdigit((unsigned char)ch)||(ch=='-'&&in.buffer.empty());
                                else if(in.filter=="letters") ok=std::isalpha((unsigned char)ch)||ch==' ';
                                if(ok) in.buffer.push_back(ch);
                            }
                        }
                    }else if(e.type==KeyRelease){
                        KeySym ks=XLookupKeysym(&e.xkey,0);
                        const char* kn=XKeysymToString(ks); if(kn) wd->keys_down.erase(kn);
                    }else if(e.type==ClientMessage&&(Atom)e.xclient.data.l[0]==wd->del){wd->closed=true;wd->run=false;}
                }
                render_gpu(wd);
            }
            std::this_thread::sleep_for(16ms);
        }
        glXMakeCurrent(wd->d, None, NULL);
    });
    wins[n.val]=wd; last=n.val;
}

bool window_is_open(win_name wn){std::lock_guard<std::mutex> l(mtx);auto* w=get(wn.val);return w&&!w->closed;}
bool is_key_pressed(key k,win_name wn){
    std::lock_guard<std::mutex> l(mtx); auto* w=get(wn.val); if(!w)return false;
    std::string lo=k.val, up=k.val;
    for(auto& c:lo)c=std::tolower(c); for(auto& c:up)c=std::toupper(c);
    return w->keys_down.count(k.val)||w->keys_down.count(lo)||w->keys_down.count(up);
}
bool is_button_clicked(button_name bn,win_name wn){
    std::lock_guard<std::mutex> l(mtx); auto* w=get(wn.val); if(!w)return false;
    for(auto& b:w->btns) if(b.id==bn.val&&b.clicked){b.clicked=false;return true;}
    return false;
}
void frame_delay(std::chrono::milliseconds ms){std::this_thread::sleep_for(ms);}

void window_color_fill_impl(win_name wn,color c,fill){std::lock_guard<std::mutex> l(mtx);if(auto* w=get(wn.val))w->bg=c.val;}
void window_text_print_impl(win_name wn,text t,pos p,dpi d,color c){std::lock_guard<std::mutex> l(mtx);if(auto* w=get(wn.val)){auto [x,y]=calc_pos(w,p,0,0);w->cmds.push_back(DText{t.val,x,y,d.val,c.val});}}
void window_draw_rect_impl(win_name wn,pos p,size s,color c,fill f){std::lock_guard<std::mutex> l(mtx);if(auto* w=get(wn.val)){auto [x,y]=calc_pos(w,p,s.x,s.y);w->cmds.push_back(DRect{x,y,s.x,s.y,c.val,f.mode});}}
void window_draw_circle_impl(win_name wn,pos c,radius r,color cl,fill f){std::lock_guard<std::mutex> l(mtx);if(auto* w=get(wn.val)){auto [x,y]=calc_pos(w,c,r.val*2,r.val*2);w->cmds.push_back(DCirc{x,y,r.val,cl.val,f.mode});}}
void window_draw_line_impl(win_name wn,pos_from p1,pos_to p2,color c,thickness th){std::lock_guard<std::mutex> l(mtx);if(auto* w=get(wn.val))w->cmds.push_back(DLine{p1.x,p1.y,p2.x,p2.y,c.val,th.val});}
void clear_window_impl(win_name wn,wait wt,do_after da){
    if(da.wait_input){Win* w=0;{std::lock_guard<std::mutex> l(mtx);w=get(wn.val);}if(w)while(!w->closed&&!w->input_done)std::this_thread::sleep_for(16ms);}
    if(wt.duration.count()>0)std::this_thread::sleep_for(wt.duration);
    std::lock_guard<std::mutex> l(mtx);
    if(auto* w=get(wn.val)){w->cmds.clear();w->inps.clear();w->input_done=false;}
}
void make_input_box_impl(win_name wn,name n,size sz,pos p,input_box_text txt,input_box_color bg,input_box_text_color fg,input_to target,take_only flt){
    std::lock_guard<std::mutex> l(mtx);
    if(auto* w=get(wn.val)){auto [bx,by]=calc_pos(w,p,sz.x,sz.y);w->input_done=false;w->inps.push_back(Inp{n.val,txt.val,"",bg.val,fg.val,flt.mode,bx,by,sz.x,sz.y,target.i_ptr,target.s_ptr,false});}
}
void win_button_impl(win_name wn,button_name bn,button_text bt,button_shape bs,pos p,size sz,button_color bc,button_text_color btc,if_clicked ic,button_else be){
    Win* w=0;
    {std::lock_guard<std::mutex> l(mtx);w=get(wn.val);if(!w)return;int bw=bs.val==circle?120:sz.x,bh=bs.val==circle?120:sz.y;auto [bx,by]=calc_pos(w,p,bw,bh);w->btns.push_back(Btn{bn.val,bt.val,bc.val,btc.val,bs.val,bx,by,bw,bh,false,false});}
    if(be.flag)*be.flag=be.val;
    if(ic.flag||!ic.new_color.empty()){
        while(!w->closed){
            bool hit=false;
            {std::lock_guard<std::mutex> l(mtx);for(auto& b:w->btns)if(b.id==bn.val&&b.clicked){hit=true;b.clicked=false;if(!ic.new_color.empty())b.bg=ic.new_color;}}
            if(hit){if(ic.flag)*ic.flag=ic.val;std::this_thread::sleep_for(250ms);break;}
            std::this_thread::sleep_for(16ms);
        }
    }
}
void remove_button_impl(win_name wn,button_name bn){std::lock_guard<std::mutex> l(mtx);if(auto* w=get(wn.val))for(auto it=w->btns.begin();it!=w->btns.end();)it=(it->id==bn.val)?w->btns.erase(it):std::next(it);}
void kill_window_impl(win_name wn,wait wt){
    Win* wd=0;std::string k;{std::lock_guard<std::mutex> l(mtx);k=wn.val.empty()?last:wn.val;auto it=wins.find(k);if(it==wins.end())return;wd=it->second;}
    auto st=std::chrono::steady_clock::now();
    while(!wd->closed&&(wt.ref==until_closed||std::chrono::steady_clock::now()-st<wt.duration))std::this_thread::sleep_for(16ms);
    {std::lock_guard<std::mutex> l(mtx);wins.erase(k);}
    wd->run=false;if(wd->th.joinable())wd->th.join();
    glXDestroyContext(wd->d,wd->glc);XDestroyWindow(wd->d,wd->w);XCloseDisplay(wd->d);delete wd;
}
}
