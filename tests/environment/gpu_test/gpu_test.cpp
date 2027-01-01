// Cxxdroid typically installs SDL headers under SDL2/.
#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#elif __has_include(<SDL.h>)
#include <SDL.h>
#else
#error "SDL2 headers not found; use Cxxdroid's SDL2/CMake graphics project"
#endif
#if __has_include(<SDL2/SDL_opengles2.h>)
#include <SDL2/SDL_opengles2.h>
#elif __has_include(<SDL_opengles2.h>)
#include <SDL_opengles2.h>
#elif __has_include(<GLES2/gl2.h>)
#include <GLES2/gl2.h>
#else
#error "OpenGL ES 2 headers not found; use Cxxdroid's HelloGLES graphics project"
#endif
#include <algorithm>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <new>
#include <string>
#include <vector>

using Clock=std::chrono::steady_clock;
static FILE* report=nullptr;
static void logline(const char* fmt,...) {
    va_list ap; va_start(ap,fmt);
    char s[2048]; std::vsnprintf(s,sizeof(s),fmt,ap); va_end(ap);
    std::puts(s); std::fflush(stdout);
    SDL_Log("%s",s);
    if(report) { std::fprintf(report,"%s\n",s); std::fflush(report); }
}
static void open_report() {
    std::string path;
#ifdef __ANDROID__
    path="/sdcard/Download/Paint-env-gpu.txt";
    report=std::fopen(path.c_str(),"w");
#endif
    if(!report) {
        char* dir=SDL_GetPrefPath("Paint","Environment");
        if(dir) { path=std::string(dir)+"Paint-env-gpu.txt"; SDL_free(dir); report=std::fopen(path.c_str(),"w"); }
    }
    if(!report) { path="Paint-env-gpu.txt"; report=std::fopen(path.c_str(),"w"); }
    logline("GPU_REPORT %s %s",report?"PATH":"FILE_UNAVAILABLE",path.c_str());
}
static const char* str(GLenum e) {
    const GLubyte* p=glGetString(e);
    return p?reinterpret_cast<const char*>(p):"(unavailable)";
}
static bool error_free(const char* where) {
    bool ok=true;
    for(int i=0;i<16;++i) {
        GLenum e=glGetError();
        if(e==GL_NO_ERROR) break;
        logline("GL_ERROR %s 0x%x",where,(unsigned)e); ok=false;
    }
    return ok;
}
static GLuint shader(GLenum kind,const char* source) {
    GLuint id=glCreateShader(kind);
    if(!id) { logline("SHADER_CREATE FAIL"); return 0; }
    glShaderSource(id,1,&source,nullptr); glCompileShader(id);
    GLint ok=0; glGetShaderiv(id,GL_COMPILE_STATUS,&ok);
    char buf[1024]={}; glGetShaderInfoLog(id,sizeof(buf),nullptr,buf);
    logline("SHADER_COMPILE %s type=0x%x %s",ok?"PASS":"FAIL",(unsigned)kind,buf);
    if(!ok) { glDeleteShader(id); return 0; }
    return id;
}
static bool stopped=false;
static bool active() {
    if(stopped) return false;
    SDL_Event event;
    while(SDL_PollEvent(&event)) if(event.type==SDL_QUIT ||
        (event.type==SDL_KEYDOWN && event.key.keysym.sym==SDLK_ESCAPE)) { stopped=true; return false; }
    return true;
}
static void setup_texture(GLuint tex,int size,const void* pixels) {
    glBindTexture(GL_TEXTURE_2D,tex);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,size,size,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
}
static bool probe() {
    logline("GL_VENDOR %s",str(GL_VENDOR));
    logline("GL_RENDERER %s",str(GL_RENDERER));
    logline("GL_VERSION %s",str(GL_VERSION));
    logline("GLSL_VERSION %s",str(GL_SHADING_LANGUAGE_VERSION));
    GLint maxsize=0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE,&maxsize);
    logline("MAX_TEXTURE_SIZE %d (not allocated)",maxsize);
    if(maxsize<64 || !error_free("initial")) return false;

    const char* vs="attribute vec2 aPos; void main(){gl_Position=vec4(aPos,0.0,1.0);}";
    const char* fs="precision mediump float; void main(){gl_FragColor=vec4(1.0,0.0,0.0,0.5);}";
    GLuint v=shader(GL_VERTEX_SHADER,vs),f=shader(GL_FRAGMENT_SHADER,fs);
    GLuint prog=0, fbo=0, target=0, upload=0, vbo=0;
    bool ok=false;
    do {
        if(!v || !f) break;
        prog=glCreateProgram();
        if(!prog) break;
        glAttachShader(prog,v); glAttachShader(prog,f);
        glBindAttribLocation(prog,0,"aPos"); glLinkProgram(prog);
        GLint linked=0; glGetProgramiv(prog,GL_LINK_STATUS,&linked);
        char buf[1024]={}; glGetProgramInfoLog(prog,sizeof(buf),nullptr,buf);
        logline("SHADER_LINK %s %s",linked?"PASS":"FAIL",buf);
        if(!linked) break;

        const int dim=std::min(512,(int)maxsize);
        const int updim=std::min(1024,(int)maxsize);
        glGenFramebuffers(1,&fbo); glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        glGenTextures(1,&target); setup_texture(target,dim,nullptr);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,target,0);
        GLenum status=glCheckFramebufferStatus(GL_FRAMEBUFFER);
        logline("FBO %s size=%dx%d status=0x%x",status==GL_FRAMEBUFFER_COMPLETE?"PASS":"FAIL",dim,dim,(unsigned)status);
        if(status!=GL_FRAMEBUFFER_COMPLETE || !error_free("fbo")) break;

        // Four synthetic translucent layers. Timings include glFinish to measure completion.
        const GLfloat quad[]={-1,-1, 1,-1, -1,1, 1,1};
        glGenBuffers(1,&vbo); glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,sizeof(quad),quad,GL_STATIC_DRAW);
        glUseProgram(prog); glEnableVertexAttribArray(0);
        glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,nullptr);
        glViewport(0,0,dim,dim); glDisable(GL_DITHER);
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        auto draw=[](){
            glClearColor(0,0,0,1); glClear(GL_COLOR_BUFFER_BIT);
            for(int layer=0;layer<4;++layer) glDrawArrays(GL_TRIANGLE_STRIP,0,4);
            glFinish();
        };
        draw();
        unsigned char pixel[4]={};
        glReadPixels(dim/2,dim/2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
        bool color=pixel[0]>=233 && pixel[0]<=245 && pixel[1]<=3 && pixel[2]<=3;
        logline("BLEND_CHECK %s rgba=%u,%u,%u,%u expected_red_about_239",color?"PASS":"FAIL",pixel[0],pixel[1],pixel[2],pixel[3]);
        if(!color || !error_free("blend_check")) break;
        unsigned rounds=0;
        glFinish(); auto start=Clock::now();
        while(rounds<16 && Clock::now()-start<std::chrono::seconds(1) && active()) { draw(); ++rounds; }
        double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        logline("GPU_BLEND %s layers=4 rounds=%u size=%dx%d total_ms=%.3f ms_per_round=%.3f",
            rounds?"MEASURED":"SKIPPED",rounds,dim,dim,ms,rounds?ms/rounds:0.0);
        if(!rounds || !error_free("blend_timing")) break;
        glDisable(GL_BLEND); glDisableVertexAttribArray(0);

        // One <=4 MiB upload texture and <=4 MiB host buffer. No max-size allocation.
        std::vector<unsigned char> data(size_t(updim)*updim*4, 0);
        for(size_t i=0;i<data.size();i+=4) {data[i]=37; data[i+1]=91; data[i+2]=173; data[i+3]=255;}
        glGenTextures(1,&upload); setup_texture(upload,updim,data.data());
        glFinish(); start=Clock::now(); rounds=0;
        while(rounds<16 && Clock::now()-start<std::chrono::seconds(1) && active()) {
            data[0]=(unsigned char)(37+rounds);
            glTexSubImage2D(GL_TEXTURE_2D,0,0,0,updim,updim,GL_RGBA,GL_UNSIGNED_BYTE,data.data());
            glFinish(); ++rounds;
        }
        ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        logline("GPU_UPLOAD %s rounds=%u size=%dx%d total_ms=%.3f ms_per_round=%.3f",
            rounds?"MEASURED":"SKIPPED",rounds,updim,updim,ms,rounds?ms/rounds:0.0);
        if(!rounds || !error_free("upload")) break;
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,upload,0);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) {logline("UPLOAD_FBO FAIL"); break;}
        glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
        bool readback=pixel[0]==data[0] && pixel[1]==91 && pixel[2]==173 && pixel[3]==255;
        logline("UPLOAD_READBACK %s rgba=%u,%u,%u,%u",readback?"PASS":"FAIL",pixel[0],pixel[1],pixel[2],pixel[3]);
        ok=readback && error_free("upload_readback");
    } while(false);
    glDisableVertexAttribArray(0); glUseProgram(0);
    glBindFramebuffer(GL_FRAMEBUFFER,0); glBindBuffer(GL_ARRAY_BUFFER,0); glBindTexture(GL_TEXTURE_2D,0);
    if(vbo) glDeleteBuffers(1,&vbo);
    if(fbo) glDeleteFramebuffers(1,&fbo);
    if(target) glDeleteTextures(1,&target);
    if(upload) glDeleteTextures(1,&upload);
    if(prog) glDeleteProgram(prog);
    if(v) glDeleteShader(v);
    if(f) glDeleteShader(f);
    return ok && error_free("cleanup");
}
int main(int, char**) {
    open_report();
    bool ok=false;
    if(SDL_Init(SDL_INIT_VIDEO)!=0) {
        logline("SDL_INIT FAIL %s",SDL_GetError());
    } else {
        logline("SDL_INIT PASS driver=%s",SDL_GetCurrentVideoDriver());
        bool attributes = SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES)==0;
        attributes = SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2)==0 && attributes;
        attributes = SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0)==0 && attributes;
        logline("ES2_REQUEST %s",attributes?"PASS":"FAIL");
        SDL_Window* win=attributes?SDL_CreateWindow("Paint environment probe",SDL_WINDOWPOS_UNDEFINED,
            SDL_WINDOWPOS_UNDEFINED,320,240,SDL_WINDOW_OPENGL|SDL_WINDOW_SHOWN):nullptr;
        if(!win) logline("SDL_WINDOW FAIL %s",SDL_GetError());
        else {
            SDL_GLContext ctx=SDL_GL_CreateContext(win);
            if(!ctx) logline("SDL_GL_CONTEXT FAIL %s",SDL_GetError());
            else {
                logline("SDL_GL_CONTEXT PASS");
                if(SDL_GL_MakeCurrent(win,ctx)!=0) logline("SDL_GL_MAKE_CURRENT FAIL %s",SDL_GetError());
                else {
                    try { ok=probe(); } catch(const std::bad_alloc&) {logline("GPU_HOST_ALLOCATION FAIL");}
                }
                SDL_GL_DeleteContext(ctx);
            }
            SDL_DestroyWindow(win);
        }
    }
    logline("GPU_TEST %s (SDL renderer fallback not tested here)",ok?"PASS":"FAIL");
    if(report) { std::fclose(report); report=nullptr; }
    SDL_Quit();
    return ok?0:1;
}
