#pragma once
#include <d3d11_1.h>
#include <dxgi1_2.h>
#include <d3dcompiler.h>
#include <vector>
#include <cstdarg>

// The only visible surface is the game's existing DX11 backbuffer.
namespace gfx {
template<class T> struct Ptr {
    T* p=nullptr;
    ~Ptr(){if(p)p->Release();}
    T* operator->()const{return p;}
    T** out(){return &p;}
};
template<class T> void release(T*& p){if(p){p->Release();p=nullptr;}}
using Present=HRESULT (STDMETHODCALLTYPE*)(IDXGISwapChain*,UINT,UINT);
using Present1=HRESULT (STDMETHODCALLTYPE*)(IDXGISwapChain1*,UINT,UINT,const DXGI_PRESENT_PARAMETERS*);

std::atomic<Present> original{nullptr};
std::atomic<Present1> original1{nullptr};
std::mutex trace_mutex, lifecycle;
FILE* trace_file=nullptr;
void set_trace(FILE* file){
    std::lock_guard<std::mutex> lock(trace_mutex);
    trace_file=file;
}
void trace(const char* fmt,...){
    std::lock_guard<std::mutex> lock(trace_mutex);
    if(!trace_file)return;
    fprintf(trace_file,"%llu DX11 tid=%lu ",GetTickCount64(),GetCurrentThreadId());
    va_list args;va_start(args,fmt);vfprintf(trace_file,fmt,args);va_end(args);
    fputc('\n',trace_file);fflush(trace_file);
}
thread_local unsigned in_call=0;
std::atomic<unsigned> seen{0};
DWORD render_thread=0;
std::atomic<bool> enabled{false},installed{false};
std::atomic<unsigned> frames{0};
std::atomic<long> last_error{S_OK};
std::atomic<int> stage{0};
std::mutex draw_mutex;
HMODULE resident_module=nullptr;
ID3D11Device* device=nullptr;
ID3D11DeviceContext1* context=nullptr;
ID3DDeviceContextState* isolated_state=nullptr;
ID3D11Texture2D* texture=nullptr;
ID3D11ShaderResourceView* texture_view=nullptr;
ID3D11VertexShader* vs=nullptr;
ID3D11PixelShader* ps=nullptr;
ID3D11Buffer* constants=nullptr;
ID3D11SamplerState* sampler=nullptr;
ID3D11BlendState* blend=nullptr;
ID3D11RasterizerState* raster=nullptr;
ID3D11DepthStencilState* depth=nullptr;
HDC paint_dc=nullptr;HBITMAP bitmap=nullptr;HGDIOBJ old_bitmap=nullptr;void* pixels=nullptr;
ULONGLONG last_paint=0;

bool check(HRESULT result,int operation){
    if(FAILED(result)){
        last_error=result;stage=operation;enabled=false;
        trace("disabled operation=%d hr=0x%08lx",operation,result);return false;
    }
    if(operation>=10)trace("initialization step=%d ok",operation);
    return true;
}
void clear_resources(){
    release(depth);release(raster);release(blend);release(sampler);release(constants);release(ps);release(vs);
    release(texture_view);release(texture);release(isolated_state);release(context);release(device);
    if(paint_dc){SelectObject(paint_dc,old_bitmap);DeleteObject(bitmap);DeleteDC(paint_dc);}
    paint_dc=nullptr;bitmap=nullptr;old_bitmap=nullptr;pixels=nullptr;last_paint=0;
}
HMODULE module_of(void*,const char*);
bool initialize(ID3D11Device* owner){
    trace("initialize device/context");clear_resources();device=owner;device->AddRef();
    Ptr<ID3D11Device1> d1;Ptr<ID3D11DeviceContext> c;
    if(!check(device->QueryInterface(__uuidof(ID3D11Device1),reinterpret_cast<void**>(d1.out())),10))return false;
    device->GetImmediateContext(c.out());
    if(!check(c->QueryInterface(__uuidof(ID3D11DeviceContext1),reinterpret_cast<void**>(&context)),11))return false;
    auto table=*reinterpret_cast<void***>(context);
    module_of(table,"context table");
    module_of(table[33],"OMSetRenderTargets (observe only)");
    D3D_FEATURE_LEVEL level=device->GetFeatureLevel();
    UINT flags=(device->GetCreationFlags()&D3D11_CREATE_DEVICE_SINGLETHREADED)?D3D11_1_CREATE_DEVICE_CONTEXT_STATE_SINGLETHREADED:0;
    if(!check(d1->CreateDeviceContextState(flags,&level,1,D3D11_SDK_VERSION,__uuidof(ID3D11Device),nullptr,&isolated_state),12))return false;
    trace("compile shaders");const char* shader=R"(
cbuffer Layout:register(b0){float4 panel;float4 pointer;};
Texture2D surface:register(t0);SamplerState linearSampler:register(s0);
struct Vertex {float4 position:SV_POSITION;};
Vertex VS(uint id:SV_VertexID){Vertex v;float2 p=float2((id<<1)&2,id&2);v.position=float4(p*float2(2,-2)+float2(-1,1),0,1);return v;}
float4 PS(Vertex v):SV_TARGET{
    float4 color=float4(0,0,0,pointer.w);
    float2 uv=(v.position.xy-panel.xy)/panel.zw;
    if(all(uv>=0)&&all(uv<=1)){float4 image=surface.Sample(linearSampler,uv);if(image.a>0.01)color=image;}
    float2 p=v.position.xy-pointer.xy;
    if(pointer.z>0.5&&p.x>=0&&p.y>=0&&p.y<=23&&p.x<=p.y*0.62){
        color=(p.x<1.5||p.y>20||p.x>p.y*0.62-1.5)?float4(0.02,0.02,0.02,1):float4(1,1,1,1);
    }
    return color;
})";
    Ptr<ID3DBlob> vertex,pixel,errors;
    if(!check(D3DCompile(shader,strlen(shader),nullptr,nullptr,nullptr,"VS","vs_4_0",D3DCOMPILE_OPTIMIZATION_LEVEL3,0,vertex.out(),errors.out()),13))return false;
    release(errors.p);
    if(!check(D3DCompile(shader,strlen(shader),nullptr,nullptr,nullptr,"PS","ps_4_0",D3DCOMPILE_OPTIMIZATION_LEVEL3,0,pixel.out(),errors.out()),14))return false;
    if(!check(device->CreateVertexShader(vertex->GetBufferPointer(),vertex->GetBufferSize(),nullptr,&vs),15))return false;
    if(!check(device->CreatePixelShader(pixel->GetBufferPointer(),pixel->GetBufferSize(),nullptr,&ps),16))return false;
    trace("texture, buffer and pipeline");D3D11_TEXTURE2D_DESC td{};td.Width=ui::Width;td.Height=ui::Height;td.MipLevels=td.ArraySize=1;
    td.Format=DXGI_FORMAT_B8G8R8A8_UNORM;td.SampleDesc.Count=1;td.Usage=D3D11_USAGE_DEFAULT;td.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    if(!check(device->CreateTexture2D(&td,nullptr,&texture),17)||!check(device->CreateShaderResourceView(texture,nullptr,&texture_view),18))return false;
    D3D11_BUFFER_DESC bd{};bd.ByteWidth=32;bd.Usage=D3D11_USAGE_DYNAMIC;bd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;bd.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
    if(!check(device->CreateBuffer(&bd,nullptr,&constants),19))return false;
    D3D11_SAMPLER_DESC sd{};sd.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;sd.AddressU=sd.AddressV=sd.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;sd.MaxLOD=D3D11_FLOAT32_MAX;
    if(!check(device->CreateSamplerState(&sd,&sampler),20))return false;
    D3D11_BLEND_DESC blend_desc{};auto& rt=blend_desc.RenderTarget[0];rt.BlendEnable=TRUE;rt.SrcBlend=D3D11_BLEND_SRC_ALPHA;rt.DestBlend=D3D11_BLEND_INV_SRC_ALPHA;
    rt.BlendOp=rt.BlendOpAlpha=D3D11_BLEND_OP_ADD;rt.SrcBlendAlpha=D3D11_BLEND_ONE;rt.DestBlendAlpha=D3D11_BLEND_INV_SRC_ALPHA;rt.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
    if(!check(device->CreateBlendState(&blend_desc,&blend),21))return false;
    D3D11_RASTERIZER_DESC rd{};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.DepthClipEnable=TRUE;
    if(!check(device->CreateRasterizerState(&rd,&raster),22))return false;
    D3D11_DEPTH_STENCIL_DESC dd{};dd.DepthEnable=FALSE;dd.StencilEnable=FALSE;
    if(!check(device->CreateDepthStencilState(&dd,&depth),23))return false;
    BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=ui::Width;info.bmiHeader.biHeight=-ui::Height;
    info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
    paint_dc=CreateCompatibleDC(nullptr);if(!paint_dc)return check(E_FAIL,24);
    bitmap=CreateDIBSection(paint_dc,&info,DIB_RGB_COLORS,&pixels,nullptr,0);if(!bitmap)return check(E_FAIL,25);
    old_bitmap=SelectObject(paint_dc,bitmap);if(!old_bitmap)return check(E_FAIL,26);trace("resources ready");last_error=S_OK;stage=30;return true;
}
void draw(IDXGISwapChain* chain,bool test=false){
    std::lock_guard<std::mutex> guard(draw_mutex);
    if(!test&&!enabled)return;
    auto model=ui::model();if(model.screen==ui::Screen::hidden)return;
    DXGI_SWAP_CHAIN_DESC desc{};if(!check(chain->GetDesc(&desc),7))return;
    if(model.game&&model.game!=desc.OutputWindow)return;
    DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);if(!test&&pid!=GetCurrentProcessId())return;
    if(!test&&render_thread&&render_thread!=GetCurrentThreadId()){
        trace("render thread changed from %lu",render_thread);check(E_FAIL,6);return;
    }
    render_thread=GetCurrentThreadId();
    Ptr<ID3D11Device> owner;
    if(!check(chain->GetDevice(__uuidof(ID3D11Device),reinterpret_cast<void**>(owner.out())),1))return;
    if(device!=owner.p||!isolated_state||!pixels){
        if(!initialize(owner.p)){clear_resources();return;}
    }
    Ptr<ID3D11Texture2D> backbuffer;Ptr<ID3D11RenderTargetView> target;
    if(!check(chain->GetBuffer(0,__uuidof(ID3D11Texture2D),reinterpret_cast<void**>(backbuffer.out())),2))return;
    D3D11_TEXTURE2D_DESC buffer_desc{};backbuffer->GetDesc(&buffer_desc);
    if(!check(device->CreateRenderTargetView(backbuffer.p,nullptr,target.out()),3))return;
    auto now=GetTickCount64();
    if(!last_paint||now-last_paint>=50){
        memset(pixels,0,size_t(ui::Width)*ui::Height*4);ui::scale=1;ui::paint(paint_dc);GdiFlush();
        auto data=static_cast<unsigned*>(pixels);for(unsigned i=0;i<unsigned(ui::Width*ui::Height);++i)if(data[i]&0xffffff)data[i]|=0xff000000;
        context->UpdateSubresource(texture,0,nullptr,pixels,ui::Width*4,0);last_paint=now;
    }
    float factor=std::min({1.0f,float(buffer_desc.Width-std::min(40u,buffer_desc.Width))/ui::Width,float(buffer_desc.Height-std::min(40u,buffer_desc.Height))/ui::Height});
    factor=std::max(0.1f,factor);float width=ui::Width*factor,height=ui::Height*factor;
    float x=(buffer_desc.Width-width)/2,y=(buffer_desc.Height-height)/2;
    if(ui::canvas_width!=buffer_desc.Width||ui::canvas_height!=buffer_desc.Height){ui::cursor_x=buffer_desc.Width/2.0f;ui::cursor_y=buffer_desc.Height/2.0f;}
    ui::canvas_width=buffer_desc.Width;ui::canvas_height=buffer_desc.Height;ui::panel_x=x;ui::panel_y=y;ui::panel_scale=factor;
    float values[]={x,y,width,height,ui::cursor_x.load(),ui::cursor_y.load(),1.0f,model.screen==ui::Screen::sleeping?0.9f:0.6f};
    D3D11_MAPPED_SUBRESOURCE mapped{};
    if(!check(context->Map(constants,0,D3D11_MAP_WRITE_DISCARD,0,&mapped),4))return;
    memcpy(mapped.pData,values,sizeof(values));context->Unmap(constants,0);
    Ptr<ID3DDeviceContextState> previous;
    context->SwapDeviceContextState(isolated_state,previous.out());
    if(!previous.p){check(E_FAIL,5);return;}
    struct Restore {
        ID3DDeviceContextState* saved;
        ~Restore(){
            context->OMSetRenderTargets(0,nullptr,nullptr);
            context->SwapDeviceContextState(saved,nullptr);
        }
    } restore{previous.p};
    D3D11_VIEWPORT viewport{0,0,float(buffer_desc.Width),float(buffer_desc.Height),0,1};
    context->OMSetRenderTargets(1,&target.p,nullptr);context->OMSetBlendState(blend,nullptr,0xffffffff);context->OMSetDepthStencilState(depth,0);
    context->RSSetState(raster);context->RSSetViewports(1,&viewport);context->IASetInputLayout(nullptr);context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    context->VSSetShader(vs,nullptr,0);context->PSSetShader(ps,nullptr,0);context->PSSetShaderResources(0,1,&texture_view);context->PSSetSamplers(0,1,&sampler);context->PSSetConstantBuffers(0,1,&constants);
    context->Draw(3,0);
    // The isolated context must not retain a backbuffer reference across ResizeBuffers.
    frames.fetch_add(1);last_error=S_OK;stage=40;
}

template<unsigned Bit,class Chain,class Fn,class... Args>
HRESULT forward_present(Chain* chain,UINT sync,UINT flags,Fn next,Args... args){
    const char* name=Bit==1?"Present":"Present1";
    if(!next||(in_call&Bit)){
        if(!(seen.fetch_or(4)&4)){
            trace("%s recursion or missing predecessor, chain=%p",name,(void*)chain);
            check(E_UNEXPECTED,97);
        }
        return DXGI_ERROR_INVALID_CALL;
    }
    struct Scope {
        unsigned saved=in_call;
        Scope(){in_call|=Bit;}
        ~Scope(){in_call=saved;}
    } scope;
    bool first=enabled&&!(seen.fetch_or(Bit)&Bit);
    if(first)trace("first %s callback chain=%p flags=%u",name,(void*)chain,flags);
    if(!scope.saved&&enabled&&!(flags&DXGI_PRESENT_TEST)){
        try{draw(chain);}catch(...){check(E_FAIL,99);}
    }
    if(first)trace("%s -> previous %p",name,(void*)next);
    HRESULT hr=next(chain,sync,flags,args...);
    if(first)trace("%s <- previous hr=0x%08lx",name,hr);
    return hr;
}
HRESULT STDMETHODCALLTYPE present(IDXGISwapChain* chain,UINT sync,UINT flags){
    return forward_present<1>(chain,sync,flags,original.load());
}
HRESULT STDMETHODCALLTYPE present1(IDXGISwapChain1* chain,UINT sync,UINT flags,const DXGI_PRESENT_PARAMETERS* parameters){
    return forward_present<2>(chain,sync,flags,original1.load(),parameters);
}
#ifdef PARK_REST_ANYWHERE_TEST
struct Probe {
    HWND hwnd=nullptr;IDXGISwapChain* chain=nullptr;ID3D11Device* device=nullptr;ID3D11DeviceContext* context=nullptr;
    bool create(){
        WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"ParkRestAnywhereHiddenD3DProbe";wc.lpfnWndProc=DefWindowProcW;
        if(!RegisterClassW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;
        hwnd=CreateWindowExW(WS_EX_NOACTIVATE,wc.lpszClassName,L"",WS_POPUP,0,0,800,680,nullptr,nullptr,wc.hInstance,nullptr);if(!hwnd)return false;
        DXGI_SWAP_CHAIN_DESC desc{};desc.BufferDesc.Width=800;desc.BufferDesc.Height=680;desc.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count=1;desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;desc.BufferCount=1;desc.OutputWindow=hwnd;desc.Windowed=TRUE;desc.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
        D3D_FEATURE_LEVEL level{};
        return check(D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&desc,&chain,&device,&level,&context),50);
    }
    ~Probe(){release(context);release(chain);release(device);if(hwnd)DestroyWindow(hwnd);UnregisterClassW(L"ParkRestAnywhereHiddenD3DProbe",GetModuleHandleW(nullptr));}
};

#endif
// Only write shared DXGI image slots. Never touch private probe clones or function code.
HMODULE module_of(void* address,const char* label){
    HMODULE mod=nullptr;char path[MAX_PATH]={};
    if(GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                          static_cast<LPCSTR>(address),&mod))
        GetModuleFileNameA(mod,path,MAX_PATH);
    trace("%s %p owner=%s",label,address,mod?path:"unknown");
    return mod;
}
template<class Fn>
bool install(void** slot,Fn callback,std::atomic<Fn>& previous,const char* name){
    auto owner=module_of(slot,"vtable slot");
    if(!owner||owner!=GetModuleHandleW(L"dxgi.dll")){
        trace("%s unsafe private or non-DXGI table",name);return false;
    }
    void* target=*reinterpret_cast<void* volatile*>(slot);
    auto mod=module_of(target,name);
    MEMORY_BASIC_INFORMATION info{};
    if(!mod||target==(void*)&present||target==(void*)&present1||!VirtualQuery(target,&info,sizeof(info))||
       !(info.Protect&(PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY))||
       (info.Protect&PAGE_GUARD)){
        trace("%s unsafe predecessor",name);return false;
    }
    DWORD old=0,tmp=0;
    if(!VirtualProtect(slot,sizeof(void*),PAGE_READWRITE,&old)){
        trace("%s VirtualProtect failed %lu",name,GetLastError());return false;
    }
    previous.store(reinterpret_cast<Fn>(target));
    auto observed=InterlockedCompareExchangePointer(slot,reinterpret_cast<void*>(callback),target);
    bool restored=VirtualProtect(slot,sizeof(void*),old,&tmp)!=0;
    if(!restored)trace("%s protection restore failed %lu",name,GetLastError());
    if(observed!=target)trace("%s slot changed concurrently",name);
    return restored&&observed==target;
}
bool attempted=false,stopped=false;
bool start(){
    std::lock_guard<std::mutex> lock(lifecycle);
    if(installed){
        if(stopped){seen=0;stage=60;last_error=S_OK;enabled=true;stopped=false;trace("resident hooks resumed");}
        return enabled.load();
    }
    if(attempted)return false;
    attempted=true;
    trace("install shared DXGI vtable CAS; ResizeBuffers untouched");
    // Local diagnostic profile measured in a separate WARP self-test.
    // No CreateDevice, CreateSwapChain or temporary window inside the game.
    HMODULE dxgi=GetModuleHandleW(L"dxgi.dll");
    wchar_t path[32768]{};char hash[65]{};
    DWORD len=dxgi?GetModuleFileNameW(dxgi,path,32768):0;
    if(!len||len>=32768||!native::file_digest(path,hash)||
       strcmp(hash,"4225e13f27a4f3a4a4738e64a57fa0949d8589f317fc6f8ec194b3a4d394a528")){
        trace("local DXGI profile mismatch or unreadable: %s",hash);
        return check(E_FAIL,50);
    }
    auto base=reinterpret_cast<uintptr_t>(dxgi);
    auto table=reinterpret_cast<void**>(base+0xcd688);
    MEMORY_BASIC_INFORMATION region{};
    if(!VirtualQuery(table,&region,sizeof(region))||region.AllocationBase!=dxgi||
       region.State!=MEM_COMMIT||region.Type!=MEM_IMAGE||
       !(region.Protect&(PAGE_READONLY|PAGE_READWRITE|PAGE_WRITECOPY))||
       (region.Protect&PAGE_GUARD)||
       (uintptr_t)region.BaseAddress+region.RegionSize<(uintptr_t)(table+24)||
       (uintptr_t)table[7]!=base+0x52950||(uintptr_t)table[9]!=base+0x18840||
       (uintptr_t)table[21]!=base+0x95790||(uintptr_t)table[23]!=base+0x966f0){
        trace("DXGI table fingerprint mismatch");return check(E_FAIL,52);
    }
    trace("local DXGI profile verified; no in-game device or swapchain probe");
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
        reinterpret_cast<LPCWSTR>(&present),&resident_module))return check(E_FAIL,51);
    module_of(table[13],"ResizeBuffers (observe only)");
    if(!install(table+8,&present,original,"Present"))return check(E_FAIL,53);
    if(!install(table+22,&present1,original1,"Present1"))
        return check(E_FAIL,54);
    stopped=false;installed=true;stage=60;enabled=true;return true;
}
void stop(){
    std::lock_guard<std::mutex> lock(lifecycle);
    enabled=false;
    std::lock_guard<std::mutex> guard(draw_mutex);
    clear_resources();render_thread=0;stopped=true;
    // Other hooks may retain our address. Leave pinned forwarding stubs and immutable predecessors.
    set_trace(nullptr);
}
}
