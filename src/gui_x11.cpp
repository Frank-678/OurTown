#include "ot/gui.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <sys/select.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>
#include <unistd.h>

namespace ot {
namespace {

constexpr int kWindowWidth=1180;
constexpr int kWindowHeight=760;
constexpr int kMargin=14;
constexpr int kLineHeight=17;

void setNonBlocking(int fd){
    int flags=fcntl(fd,F_GETFL,0);
    if(flags>=0)fcntl(fd,F_SETFL,flags|O_NONBLOCK);
}

void appendOutput(deque<string>& lines,string& partial,const char* data,size_t size){
    for(size_t i=0;i<size;++i){
        char c=data[i];
        if(c=='\r')continue;
        if(c=='\n'){
            lines.push_back(partial);partial.clear();
            while(lines.size()>2000)lines.pop_front();
        }else if(c=='\t')partial+="    ";
        else if(static_cast<unsigned char>(c)>=32)partial+=c;
    }
}

void render(Display* display,Window window,GC gc,XFontStruct* font,const deque<string>& lines,const string& partial,const string& input){
    XWindowAttributes attributes;XGetWindowAttributes(display,window,&attributes);
    int width=attributes.width,height=attributes.height;
    XSetForeground(display,gc,0x111827);XFillRectangle(display,window,gc,0,0,width,height);
    XSetForeground(display,gc,0xE5E7EB);
    const string title="OUR TOWN · experimental X11 GUI · command input remains authoritative";
    XDrawString(display,window,gc,kMargin,kMargin+font->ascent,title.c_str(),static_cast<int>(title.size()));
    int divider=height-kMargin-kLineHeight-10;
    XSetForeground(display,gc,0x374151);XDrawLine(display,window,gc,0,divider,width,divider);
    int rows=max(1,(divider-2*kMargin-font->ascent)/kLineHeight);
    vector<string> visible;visible.reserve(rows);
    if(!partial.empty())visible.push_back(partial);
    for(auto it=lines.rbegin();it!=lines.rend()&&static_cast<int>(visible.size())<rows;++it)visible.push_back(*it);
    reverse(visible.begin(),visible.end());
    XSetForeground(display,gc,0xD1D5DB);
    int y=kMargin+font->ascent+kLineHeight;
    for(const auto& line:visible){
        string clipped=line.substr(0,max(1,(width-2*kMargin)/max(1,font->max_bounds.width)));
        XDrawString(display,window,gc,kMargin,y,clipped.c_str(),static_cast<int>(clipped.size()));
        y+=kLineHeight;
    }
    string prompt="> "+input;
    XSetForeground(display,gc,0xFBBF24);
    XDrawString(display,window,gc,kMargin,height-kMargin,prompt.c_str(),static_cast<int>(prompt.size()));
    XFlush(display);
}

} // namespace

int runX11TerminalGui(const string& enginePath,const vector<string>& engineArguments){
    Display* display=XOpenDisplay(nullptr);
    if(!display){cerr<<"GUI unavailable: no X11 display. Re-run with --gui off.\n";return 2;}
    int inputPipe[2],outputPipe[2];
    if(pipe(inputPipe)!=0||pipe(outputPipe)!=0){cerr<<"GUI unavailable: pipe creation failed.\n";XCloseDisplay(display);return 2;}
    pid_t child=fork();
    if(child<0){cerr<<"GUI unavailable: cannot launch engine.\n";XCloseDisplay(display);return 2;}
    if(child==0){
        dup2(inputPipe[0],STDIN_FILENO);dup2(outputPipe[1],STDOUT_FILENO);dup2(outputPipe[1],STDERR_FILENO);
        close(inputPipe[0]);close(inputPipe[1]);close(outputPipe[0]);close(outputPipe[1]);
        vector<string> arguments;arguments.push_back(enginePath);
        for(const auto& argument:engineArguments)arguments.push_back(argument);
        arguments.push_back("--gui");arguments.push_back("off");
        vector<char*> argv;for(auto& argument:arguments)argv.push_back(argument.data());argv.push_back(nullptr);
        execvp(enginePath.c_str(),argv.data());
        _exit(127);
    }
    close(inputPipe[0]);close(outputPipe[1]);setNonBlocking(outputPipe[0]);
    int screen=DefaultScreen(display);Window window=XCreateSimpleWindow(display,RootWindow(display,screen),80,80,kWindowWidth,kWindowHeight,1,0x374151,0x111827);
    XStoreName(display,window,"Our Town — Experimental GUI");XSelectInput(display,window,ExposureMask|KeyPressMask|StructureNotifyMask);XMapWindow(display,window);
    GC gc=XCreateGC(display,window,0,nullptr);XFontStruct* font=XLoadQueryFont(display,"fixed");if(font)XSetFont(display,gc,font->fid);
    deque<string> lines={"Starting authoritative game engine..."};string partial,input;bool running=true;char buffer[4096];
    while(running){
        fd_set readSet;FD_ZERO(&readSet);FD_SET(outputPipe[0],&readSet);int xfd=ConnectionNumber(display);FD_SET(xfd,&readSet);int maxFd=max(outputPipe[0],xfd);
        timeval timeout{0,100000};select(maxFd+1,&readSet,nullptr,nullptr,&timeout);
        if(FD_ISSET(outputPipe[0],&readSet)){
            ssize_t count;while((count=read(outputPipe[0],buffer,sizeof(buffer)))>0)appendOutput(lines,partial,buffer,static_cast<size_t>(count));
            if(count==0){if(!partial.empty()){lines.push_back(partial);partial.clear();}running=false;}
        }
        while(XPending(display)){
            XEvent event;XNextEvent(display,&event);
            if(event.type==DestroyNotify){running=false;break;}
            if(event.type==Expose){render(display,window,gc,font,lines,partial,input);continue;}
            if(event.type!=KeyPress)continue;
            KeySym key=NoSymbol;char text[32];int length=XLookupString(&event.xkey,text,sizeof(text),&key,nullptr);
            if(key==XK_Return||key==XK_KP_Enter){
                string line=input+"\n";write(inputPipe[1],line.data(),line.size());lines.push_back("> "+input);while(lines.size()>2000)lines.pop_front();input.clear();
            }else if(key==XK_BackSpace){if(!input.empty())input.pop_back();}
            else if(key==XK_Escape){input.clear();}
            else if((event.xkey.state&ControlMask)&&(key==XK_c||key==XK_C)){string line="quit\n";write(inputPipe[1],line.data(),line.size());}
            else if(length>0&&static_cast<unsigned char>(text[0])>=32)input.append(text,static_cast<size_t>(length));
            render(display,window,gc,font,lines,partial,input);
        }
        render(display,window,gc,font,lines,partial,input);
        int status=0;if(waitpid(child,&status,WNOHANG)==child)running=false;
    }
    close(inputPipe[1]);close(outputPipe[0]);kill(child,SIGTERM);waitpid(child,nullptr,0);
    if(font)XFreeFont(display,font);XFreeGC(display,gc);XDestroyWindow(display,window);XCloseDisplay(display);
    return 0;
}

} // namespace ot
