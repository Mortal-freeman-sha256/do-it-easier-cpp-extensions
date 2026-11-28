#include "easygame_extension_for_cpp"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <GL/gl.h>
#include <GL/glx.h>
#include <map>
#include <set>
#include <vector>
#include <array>
#include <variant>
#include <thread>
#include <mutex>
#include <atomic>
#include <sstream>
#include <cmath>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <algorithm>

namespace easygame {
size::size(const std::string& s){char c;std::stringstream ss(s);ss>>x>>c>>y;}
struct DText{std::string t;int x,y,d;std::string c;};
struct DRect{int x,y,w,h;std::string c;FillMode m;};
struct DCirc{int x,y,r;std::string c;FillMode m;};
struct DLine{int x1,y1,x2,y2;std::string c;float th;};
using Cmd2D=std::variant<DText,DRect,DCirc,DLine>;

struct DCube3D{float x,y,z,sx,sy,sz,rx,ry,rz;std::string c;FillMode m;};
struct DPyra3D{float x,y,z,sx,sy,sz,rx,ry,rz;std::string c;FillMode m;};
struct DSphr3D{float x,y,z,r;std::string c;FillMode m;};
struct DGrid3D{int lines;float step;std::string c;};
struct DLine3D{float x1,y1,z1,x2,y2,z2;std::string c;float th;};
using Cmd3D=std::variant<DCube3D,DPyra3D,DSphr3D,DGrid3D,DLine3D>;

struct Btn{std::string id,txt,bg,fg;Shape sh;int x,y,w,h;bool clicked=false;bool hovered=false;};
struct Inp{std::string id,prompt,buffer,bg,fg,filter;int x,y,w,h;int* i_ptr=0;std::string* s_ptr=0;bool submitted=false;};

struct Win{
    Display* d=0; Window w=0; GLXContext glc=0; Atom del=0; int W=800,H=600;
    std::string bg="black"; std::vector<Cmd2D> cmds2d; std::vector<Cmd3D> cmds3d;
    std::vector<Btn> btns; std::vector<Inp> inps; std::set<std::string> keys_down;
    float cam_x=0,cam_y=2,cam_z=7, look_x=0,look_y=0,look_z=0, cam_fov=60.0f;
    bool fps_mode=false; float yaw=-90.0f, pitch=0.0f, move_speed=0.15f, mouse_sens=0.15f;
    bool ignore_warp=false;
    std::atomic<bool> run{true}, closed{false}, input_done{false};
    std::thread th;
};

static std::map<std::string,Win*> wins; static std::mutex mtx; static std::string last; static bool inited=false;
static Win* get(const std::string& n){auto it=wins.find(n.empty()?last:n);return it!=wins.end()?it->second:0;}

struct RGB{float r,g,b;};
static RGB parse_rgb(Display* d,int s,const std::string& n){
    XColor e,c;
    if(XAllocNamedColor(d,DefaultColormap(d,s),n.c_str(),&c,&e)) return {c.red/65535.0f,c.green/65535.0f,c.blue/65535.0f};
    return {0.5f,0.5f,0.5f};
}

static pos3d calc_fps_dir(Win* w){
    float rad_y=w->yaw*3.14159265f/180.0f, rad_p=w->pitch*3.14159265f/180.0f;
    return pos3d(std::cos(rad_y)*std::cos(rad_p), std::sin(rad_p), std::sin(rad_y)*std::cos(rad_p));
}

static void setup_3d_view(Win* w){
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    float aspect=(w->H>0)?(float)w->W/w->H:1.0f;
    float fH=std::tan(w->cam_fov*3.14159265f/360.0f)*0.1f;
    float fW=fH*aspect;
    glFrustum(-fW,fW,-fH,fH,0.1f,200.0f);

    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    float lx=w->look_x, ly=w->look_y, lz=w->look_z;
    if(w->fps_mode){pos3d dir=calc_fps_dir(w); lx=w->cam_x+dir.x; ly=w->cam_y+dir.y; lz=w->cam_z+dir.z;}
    float fx=lx-w->cam_x, fy=ly-w->cam_y, fz=lz-w->cam_z;
    float fl=std::hypot(fx,std::hypot(fy,fz)); if(fl>0.0001f){fx/=fl;fy/=fl;fz/=fl;}
    float ux=0,uy=1,uz=0;
    float sx=fy*uz-fz*uy, sy=fz*ux-fx*uz, sz=fx*uy-fy*ux;
    float sl=std::hypot(sx,std::hypot(sy,sz)); if(sl>0.0001f){sx/=sl;sy/=sl;sz/=sl;}
    ux=sy*fz-sz*fy; uy=sz*fx-sx*fz; uz=sx*fy-sy*fx;
    std::array<float,16> m={sx,ux,-fx,0, sy,uy,-fy,0, sz,uz,-fz,0, 0,0,0,1};
    glMultMatrixf(m.data());
    glTranslatef(-w->cam_x,-w->cam_y,-w->cam_z);
}
static void render_cube_3d(const DCube3D& c,RGB col){
    glPushMatrix(); glTranslatef(c.x,c.y,c.z);
    glRotatef(c.rx,1,0,0); glRotatef(c.ry,0,1,0); glRotatef(c.rz,0,0,1);
    glScalef(c.sx*0.5f,c.sy*0.5f,c.sz*0.5f);
    glPolygonMode(GL_FRONT_AND_BACK,c.m==full?GL_FILL:GL_LINE);
    glBegin(GL_QUADS);
    glColor3f(col.r,col.g,col.b); glVertex3f(-1,-1,1);glVertex3f(1,-1,1);glVertex3f(1,1,1);glVertex3f(-1,1,1);
    glColor3f(col.r*0.6f,col.g*0.6f,col.b*0.6f); glVertex3f(-1,-1,-1);glVertex3f(-1,1,-1);glVertex3f(1,1,-1);glVertex3f(1,-1,-1);
    glColor3f(std::min(1.0f,col.r*1.2f),std::min(1.0f,col.g*1.2f),std::min(1.0f,col.b*1.2f)); glVertex3f(-1,1,-1);glVertex3f(-1,1,1);glVertex3f(1,1,1);glVertex3f(1,1,-1);
    glColor3f(col.r*0.5f,col.g*0.5f,col.b*0.5f); glVertex3f(-1,-1,-1);glVertex3f(1,-1,-1);glVertex3f(1,-1,1);glVertex3f(-1,-1,1);
    glColor3f(col.r*0.85f,col.g*0.85f,col.b*0.85f); glVertex3f(1,-1,-1);glVertex3f(1,1,-1);glVertex3f(1,1,1);glVertex3f(1,-1,1);
    glColor3f(col.r*0.75f,col.g*0.75f,col.b*0.75f); glVertex3f(-1,-1,-1);glVertex3f(-1,-1,1);glVertex3f(-1,1,1);glVertex3f(-1,1,-1);
    glEnd(); glPolygonMode(GL_FRONT_AND_BACK,GL_FILL); glPopMatrix();
}

static void render_pyra_3d(const DPyra3D& p,RGB col){
    glPushMatrix(); glTranslatef(p.x,p.y,p.z);
    glRotatef(p.rx,1,0,0); glRotatef(p.ry,0,1,0); glRotatef(p.rz,0,0,1);
    glScalef(p.sx*0.5f,p.sy*0.5f,p.sz*0.5f);
    glPolygonMode(GL_FRONT_AND_BACK,p.m==full?GL_FILL:GL_LINE);
    glBegin(GL_TRIANGLES);
    glColor3f(col.r,col.g,col.b); glVertex3f(0,1,0);glVertex3f(-1,-1,1);glVertex3f(1,-1,1);
    glColor3f(col.r*0.85f,col.g*0.85f,col.b*0.85f); glVertex3f(0,1,0);glVertex3f(1,-1,1);glVertex3f(1,-1,-1);
    glColor3f(col.r*0.65f,col.g*0.65f,col.b*0.65f); glVertex3f(0,1,0);glVertex3f(1,-1,-1);glVertex3f(-1,-1,-1);
    glColor3f(col.r*0.75f,col.g*0.75f,col.b*0.75f); glVertex3f(0,1,0);glVertex3f(-1,-1,-1);glVertex3f(-1,-1,1);
    glEnd(); glPolygonMode(GL_FRONT_AND_BACK,GL_FILL); glPopMatrix();
}

static void render_sphr_3d(const DSphr3D& sp,RGB col){
    glPushMatrix(); glTranslatef(sp.x,sp.y,sp.z);
    glPolygonMode(GL_FRONT_AND_BACK,sp.m==full?GL_FILL:GL_LINE);
    for(int i=0;i<20;i++){
        float lat0=3.14159f*(-0.5f+(float)i/20), z0=std::sin(lat0), zr0=std::cos(lat0);
        float lat1=3.14159f*(-0.5f+(float)(i+1)/20), z1=std::sin(lat1), zr1=std::cos(lat1);
        float shade=0.55f+0.45f*((float)i/20);
        glColor3f(col.r*shade,col.g*shade,col.b*shade);
        glBegin(GL_QUAD_STRIP);
        for(int j=0;j<=24;j++){
            float lng=2*3.14159f*(float)j/24, x=std::cos(lng), y=std::sin(lng);
            glVertex3f(sp.r*x*zr0,sp.r*z0,sp.r*y*zr0); glVertex3f(sp.r*x*zr1,sp.r*z1,sp.r*y*zr1);
        }
        glEnd();
    }
    glPolygonMode(GL_FRONT_AND_BACK,GL_FILL); glPopMatrix();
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
    if(!f) f=XLoadQueryFont(d,"fixed"); if(!f) return;
    GLuint base=glGenLists(256); glXUseXFont(f->fid,0,256,base);
    glColor3f(col.r,col.g,col.b); glRasterPos2i(x,y);
    glListBase(base); glCallLists(txt.size(),GL_UNSIGNED_BYTE,txt.c_str());
    glDeleteLists(base,256); XFreeFont(d,f);
}

static void draw_gl_circle(float cx,float cy,float r,FillMode m,RGB c1,RGB c2){
    glBegin(m==full?GL_TRIANGLE_FAN:GL_LINE_LOOP);
    if(m==full){glColor3f(c1.r,c1.g,c1.b);glVertex2f(cx,cy);}
    glColor3f(c2.r,c2.g,c2.b);
    for(int i=0;i<=64;i++){float a=2.0f*3.1415926f*i/64;glVertex2f(cx+std::cos(a)*r,cy+std::sin(a)*r);}
    glEnd();
}

static void render_all(Win* w){
    if(!w||!w->d||w->closed) return;
    glXMakeCurrent(w->d,w->w,w->glc); glViewport(0,0,w->W,w->H);
    int s=DefaultScreen(w->d); RGB bg=parse_rgb(w->d,s,w->bg);
    glClearColor(bg.r,bg.g,bg.b,1.0f); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);

    if(!w->cmds3d.empty()){
        glEnable(GL_DEPTH_TEST); setup_3d_view(w);
        for(auto& cmd:w->cmds3d){
            if(auto* c=std::get_if<DCube3D>(&cmd)) render_cube_3d(*c,parse_rgb(w->d,s,c->c));
            else if(auto* p=std::get_if<DPyra3D>(&cmd)) render_pyra_3d(*p,parse_rgb(w->d,s,p->c));
            else if(auto* sp=std::get_if<DSphr3D>(&cmd)) render_sphr_3d(*sp,parse_rgb(w->d,s,sp->c));
            else if(auto* ln=std::get_if<DLine3D>(&cmd)){
                RGB lc=parse_rgb(w->d,s,ln->c); glColor3f(lc.r,lc.g,lc.b); glLineWidth(ln->th);
                glBegin(GL_LINES); glVertex3f(ln->x1,ln->y1,ln->z1); glVertex3f(ln->x2,ln->y2,ln->z2); glEnd();
                glLineWidth(1.0f);
            }else if(auto* gr=std::get_if<DGrid3D>(&cmd)){
                RGB gc=parse_rgb(w->d,s,gr->c); glColor3f(gc.r,gc.g,gc.b); float lim=gr->lines*gr->step;
                glBegin(GL_LINES);
                for(int i=-gr->lines;i<=gr->lines;i++){float p=i*gr->step;glVertex3f(p,0,-lim);glVertex3f(p,0,lim);glVertex3f(-lim,0,p);glVertex3f(lim,0,p);}
                glEnd();
            }
        }
        glDisable(GL_DEPTH_TEST);
    }

    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0,w->W,w->H,0,-1,1);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); glEnable(GL_LINE_SMOOTH);
    for(auto& cmd:w->cmds2d){
        if(auto* t=std::get_if<DText>(&cmd)) draw_gl_text(w->d,t->t,t->x,t->y,t->d,parse_rgb(w->d,s,t->c));
        else if(auto* r=std::get_if<DRect>(&cmd)){RGB c=parse_rgb(w->d,s,r->c);glColor3f(c.r,c.g,c.b);glBegin(r->m==full?GL_QUADS:GL_LINE_LOOP);glVertex2i(r->x,r->y);glVertex2i(r->x+r->w,r->y);glVertex2i(r->x+r->w,r->y+r->h);glVertex2i(r->x,r->y+r->h);glEnd();}
        else if(auto* c=std::get_if<DCirc>(&cmd)){RGB col=parse_rgb(w->d,s,c->c);RGB lt={std::min(1.0f,col.r*1.25f),std::min(1.0f,col.g*1.25f),std::min(1.0f,col.b*1.25f)};draw_gl_circle(c->x,c->y,c->r,c->m,lt,col);}
        else if(auto* ln=std::get_if<DLine>(&cmd)){RGB col=parse_rgb(w->d,s,ln->c);glColor3f(col.r,col.g,col.b);glLineWidth(ln->th);glBegin(GL_LINES);glVertex2i(ln->x1,ln->y1);glVertex2i(ln->x2,ln->y2);glEnd();glLineWidth(1.0f);}
    }
    for(auto& b:w->btns){
        RGB base=parse_rgb(w->d,s,b.bg);float k=b.hovered?1.25f:1.0f;
        RGB top={std::min(1.0f,base.r*1.3f*k),std::min(1.0f,base.g*1.3f*k),std::min(1.0f,base.b*1.3f*k)},bot={base.r*0.75f*k,base.g*0.75f*k,base.b*0.75f*k};
        if(b.sh==circle){int r=std::min(b.w,b.h)/2;draw_gl_circle(b.x,b.y,r,full,top,bot);}
        else{int lx=b.x-b.w/2,ty=b.y-b.h/2;glBegin(GL_QUADS);glColor3f(top.r,top.g,top.b);glVertex2i(lx,ty);glVertex2i(lx+b.w,ty);glColor3f(bot.r,bot.g,bot.b);glVertex2i(lx+b.w,ty+b.h);glVertex2i(lx,ty+b.h);glEnd();}
        draw_gl_text(w->d,b.txt,b.x-(int)b.txt.size()*4,b.y+5,16,parse_rgb(w->d,s,b.fg));
    }
    for(auto& in:w->inps){
        int lx=in.x-in.w/2,ty=in.y-in.h/2;RGB bgc=parse_rgb(w->d,s,in.bg),fgc=parse_rgb(w->d,s,in.fg);
        glColor3f(bgc.r,bgc.g,bgc.b);glBegin(GL_QUADS);glVertex2i(lx,ty);glVertex2i(lx+in.w,ty);glVertex2i(lx+in.w,ty+in.h);glVertex2i(lx,ty+in.h);glEnd();
        draw_gl_text(w->d,in.prompt+in.buffer+(in.submitted?"":"_"),lx+12,in.y+5,16,fgc);
    }
    glXSwapBuffers(w->d,w->w);
}
void make_window_impl(name n,size sz,disp_name dn){
    std::lock_guard<std::mutex> l(mtx); if(!inited){XInitThreads();inited=true;}
    Display* d=XOpenDisplay(0); if(!d)return; int s=DefaultScreen(d);
    int att[]={GLX_RGBA,GLX_DEPTH_SIZE,24,GLX_DOUBLEBUFFER,None};
    XVisualInfo* vi=glXChooseVisual(d,s,att); if(!vi)return;
    Colormap cmap=XCreateColormap(d,RootWindow(d,s),vi->visual,AllocNone);
    XSetWindowAttributes swa; swa.colormap=cmap;
    swa.event_mask=ExposureMask|StructureNotifyMask|ButtonPressMask|PointerMotionMask|KeyPressMask|KeyReleaseMask;
    Window w=XCreateWindow(d,RootWindow(d,s),100,100,sz.x,sz.y,0,vi->depth,InputOutput,vi->visual,CWColormap|CWEventMask,&swa);
    XStoreName(d,w,dn.val.c_str()); Atom del=XInternAtom(d,"WM_DELETE_WINDOW",False); XSetWMProtocols(d,w,&del,1);
    XMapWindow(d,w); GLXContext glc=glXCreateContext(d,vi,NULL,GL_TRUE); XFree(vi);
    auto* wd=new Win(); wd->d=d;wd->w=w;wd->glc=glc;wd->del=del;wd->W=sz.x;wd->H=sz.y;
    wd->th=std::thread([wd](){
        while(wd->run){
            {
                std::lock_guard<std::mutex> l(mtx);
                while(XPending(wd->d)>0){
                    XEvent e; XNextEvent(wd->d,&e);
                    if(e.type==ConfigureNotify){wd->W=e.xconfigure.width;wd->H=e.xconfigure.height;}
                    else if(e.type==MotionNotify){
                        int mx=e.xmotion.x,my=e.xmotion.y;
                        if(wd->fps_mode){
                            if(wd->ignore_warp){wd->ignore_warp=false;}
                            else{int cx=wd->W/2,cy=wd->H/2;wd->yaw+=(mx-cx)*wd->mouse_sens;wd->pitch=std::clamp(wd->pitch-(my-cy)*wd->mouse_sens,-89.0f,89.0f);if(mx!=cx||my!=cy){wd->ignore_warp=true;XWarpPointer(wd->d,None,wd->w,0,0,0,0,cx,cy);}}
                        }
                        for(auto& b:wd->btns){if(b.sh==circle){int r=std::min(b.w,b.h)/2;b.hovered=(std::hypot(mx-b.x,my-b.y)<=r);}else{b.hovered=(mx>=b.x-b.w/2&&mx<=b.x+b.w/2&&my>=b.y-b.h/2&&my<=b.y+b.h/2);}}
                    }else if(e.type==ButtonPress){wd->keys_down.insert("MouseLeft");int mx=e.xbutton.x,my=e.xbutton.y;for(auto& b:wd->btns){if(b.sh==circle){int r=std::min(b.w,b.h)/2;if(std::hypot(mx-b.x,my-b.y)<=r)b.clicked=true;}else{if(mx>=b.x-b.w/2&&mx<=b.x+b.w/2&&my>=b.y-b.h/2&&my<=b.y+b.h/2)b.clicked=true;}}}
                    else if(e.type==ButtonRelease){wd->keys_down.erase("MouseLeft");}
                    else if(e.type==KeyPress){
                        std::array<char,8> buf{}; KeySym ks; int len=XLookupString(&e.xkey,buf.data(),buf.size(),&ks,0);
                        const char* kn=XKeysymToString(ks); if(kn)wd->keys_down.insert(kn);
                        if(ks==XK_Escape&&wd->fps_mode)wd->fps_mode=false;
                        for(auto& in:wd->inps){if(in.submitted)continue;if(ks==XK_Return||ks==XK_KP_Enter){in.submitted=true;if(in.s_ptr)*in.s_ptr=in.buffer;if(in.i_ptr){try{*in.i_ptr=in.buffer.empty()?0:std::stoi(in.buffer);}catch(...){*in.i_ptr=0;}}wd->input_done=true;}else if(ks==XK_BackSpace){if(!in.buffer.empty())in.buffer.pop_back();}else if(len>0&&std::isprint((unsigned char)buf.front())){char ch=buf.front();bool ok=true;if(in.filter=="numbers")ok=std::isdigit((unsigned char)ch)||(ch=='-'&&in.buffer.empty());else if(in.filter=="letters")ok=std::isalpha((unsigned char)ch)||ch==' ';if(ok)in.buffer.push_back(ch);}}
                    }else if(e.type==KeyRelease){KeySym ks=XLookupKeysym(&e.xkey,0);const char* kn=XKeysymToString(ks);if(kn)wd->keys_down.erase(kn);}
                    else if(e.type==ClientMessage&&(Atom)e.xclient.data.l==wd->del){wd->closed=true;wd->run=false;}
                }
                if(wd->fps_mode){
                    pos3d dir=calc_fps_dir(wd);float fx=dir.x,fz=dir.z,fl=std::hypot(fx,fz);if(fl>0.001f){fx/=fl;fz/=fl;}float rx=-fz,rz=fx;
                    if(wd->keys_down.count("w")||wd->keys_down.count("W")){wd->cam_x+=fx*wd->move_speed;wd->cam_z+=fz*wd->move_speed;}
                    if(wd->keys_down.count("s")||wd->keys_down.count("S")){wd->cam_x-=fx*wd->move_speed;wd->cam_z-=fz*wd->move_speed;}
                    if(wd->keys_down.count("a")||wd->keys_down.count("A")){wd->cam_x-=rx*wd->move_speed;wd->cam_z-=rz*wd->move_speed;}
                    if(wd->keys_down.count("d")||wd->keys_down.count("D")){wd->cam_x+=rx*wd->move_speed;wd->cam_z+=rz*wd->move_speed;}
                    if(wd->keys_down.count("Left"))wd->yaw-=2.2f;if(wd->keys_down.count("Right"))wd->yaw+=2.2f;
                    if(wd->keys_down.count("Up"))wd->pitch=std::min(89.0f,wd->pitch+1.8f);if(wd->keys_down.count("Down"))wd->pitch=std::max(-89.0f,wd->pitch-1.8f);
                }
                render_all(wd);
            }
            std::this_thread::sleep_for(16ms);
        }
        glXMakeCurrent(wd->d,None,NULL);
    });
    wins[n.val]=wd; last=n.val;
}
void enable_fps_camera(bool enable,float speed,float sens,win_name wn){std::lock_guard<std::mutex> l(mtx);if(auto* w=get(wn.val)){w->fps_mode=enable;w->move_speed=speed;w->mouse_sens=sens;if(enable){w->ignore_warp=true;XWarpPointer(w->d,None,w->w,0,0,0,0,w->W/2,w->H/2);}}}
pos3d get_camera_pos(win_name wn){std::lock_guard<std::mutex> l(mtx);if(auto* w=get(wn.val))return pos3d(w->cam_x,w->cam_y,w->cam_z);return pos3d(0,0,0);}
pos3d get_camera_dir(win_name wn){std::lock_guard<std::mutex> l(mtx);if(auto* w=get(wn.val))return w->fps_mode?calc_fps_dir(w):pos3d(0,0,-1);return pos3d(0,0,-1);}
bool ray_hit_box(pos3d ro,pos3d rd,pos3d bc,size3d bs){float hx=bs.x*0.5f,hy=bs.y*0.5f,hz=bs.z*0.5f;float tmin=-1e9f,tmax=1e9f;auto sl=[&](float o,float d,float mn,float mx){if(std::abs(d)<1e-6f)return o>=mn&&o<=mx;float t1=(mn-o)/d,t2=(mx-o)/d;if(t1>t2)std::swap(t1,t2);tmin=std::max(tmin,t1);tmax=std::min(tmax,t2);return tmin<=tmax;};return sl(ro.x,rd.x,bc.x-hx,bc.x+hx)&&sl(ro.y,rd.y,bc.y-hy,bc.y+hy)&&sl(ro.z,rd.z,bc.z-hz,bc.z+hz)&&tmax>=0;}
bool window_is_open(win_name wn){std::lock_guard<std::mutex> l(mtx);auto* w=get(wn.val);return w&&!w->closed;}
bool is_key_pressed(key k,win_name wn){std::lock_guard<std::mutex> l(mtx);auto* w=get(wn.val);if(!w)return false;std::string lo=k.val,up=k.val;for(auto& c:lo)c=std::tolower(c);for(auto& c:up)c=std::toupper(c);return w->keys_down.count(k.val)||w->keys_down.count(lo)||w->keys_down.count(up);}
bool is_button_clicked(button_name bn,win_name wn){std::lock_guard<std::mutex> l(mtx);auto* w=get(wn.val);if(!w)return false;for(auto& b:w->btns)if(b.id==bn.val&&b.clicked){b.clicked=false;return true;}return false;}
void frame_delay(std::chrono::milliseconds ms){std::this_thread::sleep_for(ms);}

void window_color_fill_impl(win_name wn,color c,fill){std::lock_guard<std::mutex> l(mtx);if(auto* w=get(wn.val))w->bg=c.val;}
void window_text_print_impl(win_name wn,text t,pos p,dpi d,color c){std::lock_guard<std::mutex> l(mtx);if(auto* w=get(wn.val)){auto [x,y]=calc_pos(w,p,0,0);w->cmds2d.push_back(DText{t.val,x,y,d.val,c.val});}}
void window_draw_rect_impl(win_name wn,pos p,size s,color c,fill f){std::lock_guard<std::mutex> l(mtx);if(auto* w=get(wn.val)){auto [x,y]=calc_pos(w,p,s.x,s.y);w->cmds2d.push_back(DRect{x,y,s.x,s.y,c.val,f.mode});}}
void window_draw_circle_impl(win_name wn,pos c,radius r,color cl,fill f){std::lock_guard<std::mutex> l(mtx);if(auto* w=get(wn.val)){auto [x,y]=calc_pos(w,c,r.val*2,r.val*2);w->cmds2d.push_back(DCirc{x,y,r.val,cl.val,f.mode});}}
void window_draw_line_impl(win_name wn,pos_from p1,pos_to p2,color c,thickness th){std::lock_guard<std::mutex> l(mtx);if(auto* w=get(wn.val))w->cmds2d.push_back(DLine{p1.x,p1.y,p2.x,p2.y,c.val,th.val});}
void draw_line_3d_impl(win_name wn,pos3d_from p1,pos3d_to p2,color c,thickness th){std::lock_guard<std::mutex> l(mtx);if(auto* w=get(wn.val))w->cmds3d.push_back(DLine3D{p1.x,p1.y,p1.z,p2.x,p2.y,p2.z,c.val,th.val});}
void clear_window_impl(win_name wn,wait wt,do_after da){if(da.wait_input){Win* w=0;{std::lock_guard<std::mutex> l(mtx);w=get(wn.val);}if(w)while(!w->closed&&!w->input_done)std::this_thread::sleep_for(16ms);}if(wt.duration.count()>0)std::this_thread::sleep_for(wt.duration);std::lock_guard<std::mutex> l(mtx);if(auto* w=get(wn.val)){w->cmds2d.clear();w->cmds3d.clear();w->inps.clear();w->input_done=false;}}
void make_input_box_impl(win_name wn,name n,size sz,pos p,input_box_text txt,input_box_color bg,input_box_text_color fg,input_to target,take_only flt){std::lock_guard<std::mutex> l(mtx);if(auto* w=get(wn.val)){auto [bx,by]=calc_pos(w,p,sz.x,sz.y);w->input_done=false;w->inps.push_back(Inp{n.val,txt.val,"",bg.val,fg.val,flt.mode,bx,by,sz.x,sz.y,target.i_ptr,target.s_ptr,false});}}
void win_button_impl(win_name wn,button_name bn,button_text bt,button_shape bs,pos p,size sz,button_color bc,button_text_color btc,if_clicked ic,button_else be){Win* w=0;{std::lock_guard<std::mutex> l(mtx);w=get(wn.val);if(!w)return;int bw=bs.val==circle?120:sz.x,bh=bs.val==circle?120:sz.y;auto [bx,by]=calc_pos(w,p,bw,bh);w->btns.push_back(Btn{bn.val,bt.val,bc.val,btc.val,bs.val,bx,by,bw,bh,false,false});}if(be.flag)*be.flag=be.val;if(ic.flag||!ic.new_color.empty()){while(!w->closed){bool hit=false;{std::lock_guard<std::mutex> l(mtx);for(auto& b:w->btns)if(b.id==bn.val&&b.clicked){hit=true;b.clicked=false;if(!ic.new_color.empty())b.bg=ic.new_color;}}if(hit){if(ic.flag)*ic.flag=ic.val;std::this_thread::sleep_for(250ms);break;}std::this_thread::sleep_for(16ms);}}}
void remove_button_impl(win_name wn,button_name bn){std::lock_guard<std::mutex> l(mtx);if(auto* w=get(wn.val))for(auto it=w->btns.begin();it!=w->btns.end();)it=(it->id==bn.val)?w->btns.erase(it):std::next(it);}
void set_camera_impl(win_name wn,pos3d p,look_at lk,fov fv){std::lock_guard<std::mutex> l(mtx);if(auto* w=get(wn.val)){w->cam_x=p.x;w->cam_y=p.y;w->cam_z=p.z;w->look_x=lk.x;w->look_y=lk.y;w->look_z=lk.z;w->cam_fov=fv.val;}}
void draw_cube_impl(win_name wn,pos3d p,size3d s,rot3d r,color c,fill f){std::lock_guard<std::mutex> l(mtx);if(auto* w=get(wn.val))w->cmds3d.push_back(DCube3D{p.x,p.y,p.z,s.x,s.y,s.z,r.rx,r.ry,r.rz,c.val,f.mode});}
void draw_pyramid_impl(win_name wn,pos3d p,size3d s,rot3d r,color c,fill f){std::lock_guard<std::mutex> l(mtx);if(auto* w=get(wn.val))w->cmds3d.push_back(DPyra3D{p.x,p.y,p.z,s.x,s.y,s.z,r.rx,r.ry,r.rz,c.val,f.mode});}
void draw_sphere_impl(win_name wn,pos3d p,radius3d r,color c,fill f){std::lock_guard<std::mutex> l(mtx);if(auto* w=get(wn.val))w->cmds3d.push_back(DSphr3D{p.x,p.y,p.z,r.val,c.val,f.mode});}
void draw_grid_impl(win_name wn,int lines,float step,color c){std::lock_guard<std::mutex> l(mtx);if(auto* w=get(wn.val))w->cmds3d.push_back(DGrid3D{lines,step,c.val});}
static std::vector<int16_t> gen_tone(double f1,double f2,int ms,WaveType wt,float vol){int rate=44100,samples=(rate*ms)/1000;std::vector<int16_t> buf(samples);double ph=0;for(int i=0;i<samples;++i){double t=(double)i/samples,f=f1+(f2-f1)*t,env=1.0-t*0.6,v=0;if(wt==sine)v=std::sin(ph);else if(wt==square)v=std::sin(ph)>=0?0.7:-0.7;else if(wt==saw)v=2.0*(ph/6.2831853-std::floor(ph/6.2831853+0.5));else if(wt==noise)v=((double)std::rand()/RAND_MAX)*2.0-1.0;ph+=6.2831853*f/rate;if(ph>6.2831853)ph-=6.2831853;buf[i]=(int16_t)std::clamp(v*env*std::clamp(vol,0.0f,1.0f)*32000.0,-32767.0,32767.0);}return buf;}
static void stream_pcm(std::vector<int16_t> pcm,PlayMode m){auto task=[d=std::move(pcm)](){FILE* p=popen("aplay -q -f S16_LE -r 44100 -c 1 2>/dev/null","w");if(p){fwrite(d.data(),2,d.size(),p);pclose(p);}};if(m==sync)task();else std::thread(std::move(task)).detach();}
void play_file_impl(file f,mode m){if(f.val.empty())return;std::string c="aplay -q \""+f.val+"\" 2>/dev/null";if(m.val==sync){int r=std::system(c.c_str());(void)r;}else std::thread([c](){int r=std::system(c.c_str());(void)r;}).detach();}
void beep_impl(freq f,duration d,wave w,volume v,mode m){stream_pcm(gen_tone(f.val,f.val,d.ms.count(),w.val,v.val),m.val);}
void play_preset_impl(sound s,volume v,mode m){std::vector<int16_t> pcm;if(s.val==coin){auto a=gen_tone(987.77,987.77,70,square,v.val),b=gen_tone(1318.51,1318.51,220,square,v.val);pcm.insert(pcm.end(),a.begin(),a.end());pcm.insert(pcm.end(),b.begin(),b.end());}else if(s.val==laser)pcm=gen_tone(1100,180,180,saw,v.val);else if(s.val==jump)pcm=gen_tone(220,620,160,square,v.val);else if(s.val==explosion)pcm=gen_tone(120,30,450,noise,v.val);else if(s.val==win){for(double f:{523.25,659.25,783.99,1046.5}){auto n=gen_tone(f,f,120,square,v.val);pcm.insert(pcm.end(),n.begin(),n.end());}}else if(s.val==gameover){for(double f:{440.0,392.0,349.23,293.66}){auto n=gen_tone(f,f,180,saw,v.val);pcm.insert(pcm.end(),n.begin(),n.end());}}stream_pcm(std::move(pcm),m.val);}
void stop_all_sounds(){int r=std::system("pkill -9 aplay 2>/dev/null");(void)r;}
void kill_window_impl(win_name wn,wait wt){Win* wd=0;std::string k;{std::lock_guard<std::mutex> l(mtx);k=wn.val.empty()?last:wn.val;auto it=wins.find(k);if(it==wins.end())return;wd=it->second;}auto st=std::chrono::steady_clock::now();while(!wd->closed&&(wt.ref==until_closed||std::chrono::steady_clock::now()-st<wt.duration))std::this_thread::sleep_for(16ms);{std::lock_guard<std::mutex> l(mtx);wins.erase(k);}wd->run=false;if(wd->th.joinable())wd->th.join();glXDestroyContext(wd->d,wd->glc);XDestroyWindow(wd->d,wd->w);XCloseDisplay(wd->d);delete wd;}
}
