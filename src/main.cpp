#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <gl/GL.h>
#include <cmath>
#include <vector>
#include <string>
#include <algorithm>

struct Block { float x,y,z; float r,g,b; };
static HDC dc;
static HGLRC rc;
static bool running=true, firstPerson=false, mouseCaptured=false;
static float px=0, py=1.7f, pz=7, yaw=0, pitch=0, vy=0;
static int mode=0;
static std::vector<Block> blocks;
static bool keys[256]{};
static int width=1280,height=720;
static POINT lastMouse{};

static void cube(float x,float y,float z,float s,float r,float g,float b) {
    glColor3f(r,g,b);
    glPushMatrix();
    glTranslatef(x,y,z);
    glScalef(s,s,s);
    glBegin(GL_QUADS);
    glNormal3f(0,0,1); glVertex3f(-.5f,-.5f,.5f); glVertex3f(.5f,-.5f,.5f); glVertex3f(.5f,.5f,.5f); glVertex3f(-.5f,.5f,.5f);
    glNormal3f(0,0,-1); glVertex3f(.5f,-.5f,-.5f); glVertex3f(-.5f,-.5f,-.5f); glVertex3f(-.5f,.5f,-.5f); glVertex3f(.5f,.5f,-.5f);
    glNormal3f(1,0,0); glVertex3f(.5f,-.5f,.5f); glVertex3f(.5f,-.5f,-.5f); glVertex3f(.5f,.5f,-.5f); glVertex3f(.5f,.5f,.5f);
    glNormal3f(-1,0,0); glVertex3f(-.5f,-.5f,-.5f); glVertex3f(-.5f,-.5f,.5f); glVertex3f(-.5f,.5f,.5f); glVertex3f(-.5f,.5f,-.5f);
    glNormal3f(0,1,0); glVertex3f(-.5f,.5f,.5f); glVertex3f(.5f,.5f,.5f); glVertex3f(.5f,.5f,-.5f); glVertex3f(-.5f,.5f,-.5f);
    glNormal3f(0,-1,0); glVertex3f(-.5f,-.5f,-.5f); glVertex3f(.5f,-.5f,-.5f); glVertex3f(.5f,-.5f,.5f); glVertex3f(-.5f,-.5f,.5f);
    glEnd();
    glPopMatrix();
}
static void text2d(float x,float y,const char* s) {
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); glOrtho(0,width,height,0,-1,1);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    glDisable(GL_DEPTH_TEST); glColor3f(1,1,1); glRasterPos2f(x,y);
    for(const char* p=s;*p;++p) wglUseFontBitmapsA(dc,(DWORD)*p,1,1000+(DWORD)*p);
    glPopMatrix(); glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW); glEnable(GL_DEPTH_TEST);
}
static void perspective(float fov,float aspect,float n,float f) {
    const float top=n*std::tan(fov*3.14159265f/360.0f);
    glFrustum(-top*aspect,top*aspect,-top,top,n,f);
}
static void render() {
    glViewport(0,0,width,height);
    glClearColor(.07f,.11f,.17f,1); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); perspective(70.0f,float(width)/std::max(1,height),.1f,250);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    float cx=px,cy=py,cz=pz;
    if(!firstPerson){cx-=std::sin(yaw)*5;cz+=std::cos(yaw)*5;cy+=1.4f;}
    glRotatef(-pitch,1,0,0); glRotatef(-yaw*57.29578f,0,1,0); glTranslatef(-cx,-cy,-cz);
    glEnable(GL_DEPTH_TEST); glEnable(GL_CULL_FACE); glCullFace(GL_BACK);
    glBegin(GL_QUADS);
    glColor3f(.18f,.22f,.27f); glVertex3f(-45,0,-45);glVertex3f(45,0,-45);glVertex3f(45,0,45);glVertex3f(-45,0,45);
    glEnd();
    glColor3f(.30f,.36f,.42f); glBegin(GL_LINES);
    for(int i=-40;i<=40;i+=2){glVertex3f((float)i,.012f,-40);glVertex3f((float)i,.012f,40);glVertex3f(-40,.012f,(float)i);glVertex3f(40,.012f,(float)i);}
    glEnd();
    cube(0,1,-12,1.8f,.2f,.65f,.8f);
    cube(-5,1,-8,2,.35f,.4f,.55f); cube(5,1,-8,2,.35f,.4f,.55f);
    cube(0,2,-20,8, .12f,.25f,.32f);
    for(const auto& b:blocks) cube(b.x,b.y,b.z,1,b.r,b.g,b.b);
    if(!firstPerson) cube(px,py-.55f,pz,.8f,.85f,.72f,.48f);
    glDisable(GL_CULL_FACE);
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); glOrtho(0,width,height,0,-1,1);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity(); glDisable(GL_DEPTH_TEST);
    glColor3f(.05f,.07f,.1f); glBegin(GL_QUADS); glVertex2f(18,18);glVertex2f(520,18);glVertex2f(520,116);glVertex2f(18,116);glEnd();
    glColor3f(1,1,1);
    glRasterPos2f(34,43); const char* title="SURELIN  |  CUSTOM 3D GAME"; for(const char* p=title;*p;++p) glutDummy: glBitmap(0,0,0,0,8,0,nullptr);
    glRasterPos2f(34,67); const char* info=mode==0?"BATTLEFIELD  |  Prototype arena":"FREETIME  |  Build mode"; for(const char* p=info;*p;++p) glBitmap(0,0,0,0,8,0,nullptr);
    glRasterPos2f(34,91); const char* help="WASD move  |  SPACE jump  |  C camera  |  1 Battlefield  |  2 Freetime  |  ESC quit"; for(const char* p=help;*p;++p) glBitmap(0,0,0,0,8,0,nullptr);
    if(mode==1){glRasterPos2f(34,111); const char* build="B place block  |  X remove last block"; for(const char* p=build;*p;++p) glBitmap(0,0,0,0,8,0,nullptr);}
    glPopMatrix(); glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW); glEnable(GL_DEPTH_TEST);
    SwapBuffers(dc);
}
static LRESULT CALLBACK wndproc(HWND h,UINT m,WPARAM w,LPARAM l) {
    switch(m){
    case WM_SIZE: width=LOWORD(l);height=HIWORD(l);return 0;
    case WM_KEYDOWN: if(w<256) keys[w]=true; if(w==VK_ESCAPE) running=false; if(w=='1')mode=0;if(w=='2')mode=1;if(w=='C')firstPerson=!firstPerson;
        if(w=='B'&&mode==1){blocks.push_back({px+std::sin(yaw)*3,0.5f,pz-std::cos(yaw)*3,.75f,.45f,.25f});}
        if(w=='X'&&mode==1&&!blocks.empty())blocks.pop_back();return 0;
    case WM_KEYUP: if(w<256)keys[w]=false;return 0;
    case WM_MOUSEMOVE: if(mouseCaptured){POINT p{GET_X_LPARAM(l),GET_Y_LPARAM(l)};yaw+=(p.x-lastMouse.x)*.004f;pitch=std::clamp(pitch+(p.y-lastMouse.y)*.004f,-1.35f,1.35f);lastMouse=p;}return 0;
    case WM_LBUTTONDOWN: mouseCaptured=true;SetCapture(h);lastMouse={GET_X_LPARAM(l),GET_Y_LPARAM(l)};return 0;
    case WM_DESTROY: running=false;PostQuitMessage(0);return 0;
    }
    return DefWindowProcA(h,m,w,l);
}
int WINAPI WinMain(HINSTANCE inst,HINSTANCE,LPSTR,int show) {
    WNDCLASSA wc{};wc.style=CS_OWNDC;wc.lpfnWndProc=wndproc;wc.hInstance=inst;wc.lpszClassName="SurelinNativeWindow";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClassA(&wc);
    HWND h=CreateWindowA(wc.lpszClassName,"Surelin - Custom Game",WS_OVERLAPPEDWINDOW|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,width,height,nullptr,nullptr,inst,nullptr);
    dc=GetDC(h);PIXELFORMATDESCRIPTOR pfd{};pfd.nSize=sizeof(pfd);pfd.nVersion=1;pfd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;pfd.iPixelType=PFD_TYPE_RGBA;pfd.cColorBits=32;pfd.cDepthBits=24;pfd.iLayerType=PFD_MAIN_PLANE;
    int pf=ChoosePixelFormat(dc,&pfd);SetPixelFormat(dc,pf,&pfd);rc=wglCreateContext(dc);wglMakeCurrent(dc,rc);
    glEnable(GL_DEPTH_TEST);glEnable(GL_COLOR_MATERIAL);glClearDepth(1);
    MSG msg{};DWORD prev=GetTickCount();
    while(running){while(PeekMessageA(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageA(&msg);}
        DWORD now=GetTickCount();float dt=std::min(.04f,(now-prev)/1000.0f);prev=now;
        float speed=keys[VK_SHIFT]?9.0f:5.5f;float f=(keys['W']?1.f:0.f)-(keys['S']?1.f:0.f);float s=(keys['D']?1.f:0.f)-(keys['A']?1.f:0.f);
        px+=(std::sin(yaw)*f+std::cos(yaw)*s)*speed*dt;pz+=(-std::cos(yaw)*f+std::sin(yaw)*s)*speed*dt;
        if(keys[VK_SPACE]&&py<=1.701f)vy=7.0f;vy-=18.0f*dt;py+=vy*dt;if(py<1.7f){py=1.7f;vy=0;}
        render();Sleep(1);
    }
    wglMakeCurrent(nullptr,nullptr);wglDeleteContext(rc);ReleaseDC(h,dc);DestroyWindow(h);return 0;
}
