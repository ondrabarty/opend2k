#include <SDL3/SDL.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
static void mark(const char* s){std::printf("%s\n",s);std::fflush(stdout);}
static bool check(bool ok,const char* s){std::printf("%s: %s (%s)\n",s,ok?"OK":"FAIL",ok?"":SDL_GetError());std::fflush(stdout);return ok;}
int main(int argc,char** argv){
 SDL_SetHint(SDL_HINT_GPU_DRIVER,"direct3d12");
 SDL_SetLogPriorities(SDL_LOG_PRIORITY_VERBOSE);
 mark("01 SDL_Init");
 if(!check(SDL_Init(SDL_INIT_VIDEO),"init"))return 1;
 mark("02 window");
 auto*w=SDL_CreateWindow("Intel HD 4400 probe",640,480,0);
 if(!check(w!=nullptr,"window"))return 2;
 auto p=SDL_CreateProperties();
 SDL_SetPointerProperty(p,SDL_PROP_RENDERER_CREATE_WINDOW_POINTER,w);
 SDL_SetStringProperty(p,SDL_PROP_RENDERER_CREATE_NAME_STRING,"gpu");
 SDL_SetBooleanProperty(p,SDL_PROP_GPU_DEVICE_CREATE_SHADERS_DXBC_BOOLEAN,true);
 SDL_SetBooleanProperty(p,SDL_PROP_GPU_DEVICE_CREATE_D3D12_ALLOW_FEWER_RESOURCE_SLOTS_BOOLEAN,true);
 SDL_SetBooleanProperty(p,SDL_PROP_GPU_DEVICE_CREATE_FEATURE_DEPTH_CLAMPING_BOOLEAN,false);
 SDL_SetBooleanProperty(p,SDL_PROP_GPU_DEVICE_CREATE_FEATURE_ANISOTROPY_BOOLEAN,false);
 mark("03 renderer");
 auto*r=SDL_CreateRendererWithProperties(p);
 SDL_DestroyProperties(p);
 if(!check(r!=nullptr,"renderer"))return 4;
 auto*d=SDL_GetGPURendererDevice(r);
 if(!check(d!=nullptr,"GPU device"))return 5;
 std::printf("GPU: %s formats=0x%x\n",SDL_GetGPUDeviceDriver(d),(unsigned)SDL_GetGPUShaderFormats(d));std::fflush(stdout);
 mark("04 clear");
 SDL_SetRenderDrawColor(r,0,40,120,255);
 if(!check(SDL_RenderClear(r),"clear"))return 6;
 mark("05 present clear");
 if(!check(SDL_RenderPresent(r),"present clear"))return 7;
 mark("06 colored rectangle");
 SDL_FRect rect{100,100,200,150};
 SDL_SetRenderDrawColor(r,255,200,0,255);
 if(!check(SDL_RenderFillRect(r,&rect),"rectangle"))return 8;
 mark("07 present rectangle");
 if(!check(SDL_RenderPresent(r),"present rectangle"))return 9;
 mark("08 texture create");
 auto*t=SDL_CreateTexture(r,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STATIC,64,64);
 if(!check(t!=nullptr,"texture"))return 10;
 unsigned char pixels[64*64*4];std::memset(pixels,255,sizeof pixels);
 mark("09 texture upload");
 if(!check(SDL_UpdateTexture(t,nullptr,pixels,64*4),"upload"))return 11;
 mark("10 texture draw");
 if(!check(SDL_RenderTexture(r,t,nullptr,&rect),"draw texture"))return 12;
 mark("11 present texture");
 if(!check(SDL_RenderPresent(r),"present texture"))return 13;
 mark("12 wait");
 SDL_Delay(2000);
 mark("13 cleanup");
 SDL_DestroyTexture(t);SDL_DestroyRenderer(r);SDL_DestroyWindow(w);SDL_Quit();
 mark("PASS");return 0;
}
