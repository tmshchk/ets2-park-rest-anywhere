#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <cmath>
#include <cstring>
#include <cstdarg>
#include <string>
#include <algorithm>
#include "scssdk_telemetry.h"
#include "native.hpp"
#include "overlay.hpp"
#include "renderer.hpp"
#include "input_guard.hpp"

namespace {
struct Key { int vk=0; bool ctrl=false,shift=false,alt=false,held=true; };
struct Config {
    Key rest, reload, snapshot;
    unsigned rest_minutes=360, driving_minutes=1080;
    bool engine_off=true, parking=true;
    double max_kmh=0.5;
    unsigned stationary_ms=1500, sample_ms=1000;
    bool native_enabled=true;
    unsigned animation_ms=5000;
} cfg;
struct State {
    float speed=0;
    bool engine=false, brake=false, running=false;
    unsigned time=0;
    int remaining=0;
    bool valid[5]{};
    ULONGLONG stopped=0, sample=0;
} state;
planning::Delivery job;
ui::Model view;
bool overlay_started=false;
struct Sequence {bool waiting=false,active=false;unsigned minutes=0,started_time=0;uintptr_t economy=0;ULONGLONG requested=0,started=0,elapsed_ms=0,last_tick=0;} sequence;
ULONGLONG last_language_check=0;
std::string last_language;
int last_renderer_stage=-1;
int local_clock_offset=0;
scs_log_t game_log=nullptr;
FILE* logfile=nullptr;
std::wstring ini;
FILETIME ini_stamp{};
ULONGLONG last_ini_check=0;
bool ini_stamp_valid=false;
void remember_ini_stamp(){
    WIN32_FILE_ATTRIBUTE_DATA info{};
    ini_stamp_valid=GetFileAttributesExW(ini.c_str(),GetFileExInfoStandard,&info)!=0;
    if(ini_stamp_valid)ini_stamp=info.ftLastWriteTime;
}
void log(const char* fmt, ...) {
    char line[2048];va_list args;va_start(args,fmt);
    vsnprintf(line,sizeof(line),fmt,args);va_end(args);
    if(logfile){fprintf(logfile,"%llu %s\n",GetTickCount64(),line);fflush(logfile);}
    if(game_log)game_log(SCS_LOG_TYPE_message,line);
}
std::wstring setting(const wchar_t* section,const wchar_t* key,const wchar_t* fallback) {
    wchar_t text[256];GetPrivateProfileStringW(section,key,fallback,text,256,ini.c_str());
    std::wstring s=text;auto p=s.find(L';');if(p!=s.npos)s.resize(p);
    while(!s.empty()&&iswspace(s.back()))s.pop_back();
    auto first=s.find_first_not_of(L" \t");return first==s.npos?L"":s.substr(first);
}
double number(const wchar_t* sec,const wchar_t* key,const wchar_t* fallback,double low,double high){
    auto s=setting(sec,key,fallback);wchar_t* end=nullptr;double n=wcstod(s.c_str(),&end);
    if(end==s.c_str()||*end||!std::isfinite(n)||n<low||n>high){
        log("Invalid INI number; using default");return wcstod(fallback,nullptr);
    }return n;
}
Key key(const wchar_t* name,const wchar_t* fallback){
    auto s=setting(L"keys",name,fallback);for(auto& c:s)c=towupper(c);
    Key k;size_t start=0;
    while(true){auto end=s.find(L'+',start);auto t=s.substr(start,end-start);
        if(t==L"CTRL")k.ctrl=true;else if(t==L"SHIFT")k.shift=true;else if(t==L"ALT")k.alt=true;
        else if(!k.vk){
            if(t.size()==1&&((t[0]>=L'A'&&t[0]<=L'Z')||(t[0]>=L'0'&&t[0]<=L'9')))k.vk=t[0];
            else if(t.size()>=2&&t[0]==L'F'){
                wchar_t* stop=nullptr;long n=wcstol(t.c_str()+1,&stop,10);
                if(!*stop&&n>=1&&n<=24)k.vk=VK_F1+int(n)-1;
            }
            if(!k.vk){log("Invalid hotkey; binding disabled");return {};}
        }else {log("Multiple base keys; binding disabled");return {};}
        if(end==s.npos)break;start=end+1;
    }return k;
}
void load_config(){
    WritePrivateProfileStringW(nullptr,nullptr,nullptr,ini.c_str());
    cfg.rest=key(L"rest",L"F9");cfg.reload=key(L"reload",L"CTRL+SHIFT+F10");
    cfg.snapshot=key(L"snapshot",L"CTRL+SHIFT+F11");
    cfg.rest_minutes=unsigned(std::lround(number(L"schedule",L"rest_hours",L"6",0.25,24)*60));
    cfg.driving_minutes=unsigned(std::lround(number(L"schedule",L"driving_hours",L"18",0.25,72)*60));
    cfg.engine_off=number(L"conditions",L"require_engine_off",L"1",0,1)!=0;
    cfg.parking=number(L"conditions",L"require_parking_brake",L"1",0,1)!=0;
    cfg.max_kmh=number(L"conditions",L"max_speed_kmh",L"0.5",0,1);
    cfg.stationary_ms=unsigned(number(L"conditions",L"standstill_ms",L"1500",500,30000));
    cfg.sample_ms=unsigned(number(L"diagnostics",L"sample_interval_ms",L"1000",250,60000));
    cfg.native_enabled=number(L"plugin",L"enabled",L"1",0,1)!=0;
    cfg.animation_ms=unsigned(number(L"interface",L"rest_animation_seconds",L"5",3,60)*1000);
    ui::hotkey=ui::packed_key(cfg.rest.vk,cfg.rest.ctrl,cfg.rest.shift,cfg.rest.alt);
    if(!cfg.native_enabled)native::restore();
    state.stopped=0;
    remember_ini_stamp();
    log("INI loaded: rest=%u min, driving=%u min; enabled=%d verified_EXE=%d",cfg.rest_minutes,cfg.driving_minutes,cfg.native_enabled,native::verified);
}
#ifdef PARK_REST_ANYWHERE_TEST
int test_key=0;
bool down(int vk){return vk==test_key;}
#else
bool down(int vk){return (GetAsyncKeyState(vk)&0x8000)!=0;}
#endif
bool edge(Key& k,bool focused){
    bool pressed=k.vk&&down(k.vk)&&down(VK_CONTROL)==k.ctrl&&down(VK_SHIFT)==k.shift&&down(VK_MENU)==k.alt;
    bool result=focused&&pressed&&!k.held;k.held=pressed;return result;
}
void snapshot(const char* reason){
    log("%s time=%u rest.stop=%d speed=%.3f engine=%d brake=%d running=%d valid=%d%d%d%d%d",
        reason,state.time,state.remaining,state.speed,state.engine,state.brake,state.running,
        state.valid[0],state.valid[1],state.valid[2],state.valid[3],state.valid[4]);
}
void focus_diagnostic(const char* reason){
    HWND foreground=GetForegroundWindow();DWORD pid=0;GetWindowThreadProcessId(foreground,&pid);
    char name[128]{};GetClassNameA(foreground,name,128);RECT r{};GetClientRect(foreground,&r);
    log("FOCUS %s hwnd=%p pid=%lu self=%lu class=%s client=%ldx%ld",reason,reinterpret_cast<void*>(foreground),pid,GetCurrentProcessId(),name,r.right,r.bottom);
}
struct Pending {bool active=false;uintptr_t economy=0;unsigned before=0,minutes=0;ULONGLONG sent=0;unsigned expected_used=0;} pending;
bool auto_reload(ULONGLONG now){
    if(now-last_ini_check<1000||pending.active||sequence.active||sequence.waiting)return false;
    last_ini_check=now;
    WIN32_FILE_ATTRIBUTE_DATA info{};
    if(!GetFileAttributesExW(ini.c_str(),GetFileExInfoStandard,&info))return false;
    if(ini_stamp_valid&&CompareFileTime(&ini_stamp,&info.ftLastWriteTime)==0)return false;
    log("INI changed on disk; automatically reloading");load_config();return true;
}
SCSAPI_VOID channel(const scs_string_t, const scs_u32_t,const scs_value_t* value,const scs_context_t context){
    auto i=reinterpret_cast<uintptr_t>(context);
    if(i==5){job.route_valid=value&&std::isfinite(value->value_float.value)&&value->value_float.value>=0;
        if(job.route_valid)job.route_seconds=value->value_float.value;return;}
    if(i==6){job.distance_m=value?value->value_float.value:0;return;}
    state.valid[i]=value!=nullptr;if(!value){state.stopped=0;return;}
    switch(i){
    case 0:state.speed=value->value_float.value;break;
    case 1:state.engine=value->value_bool.value!=0;break;
    case 2:state.brake=value->value_bool.value!=0;break;
    case 3:state.time=value->value_u32.value;break;
    case 4:state.remaining=value->value_s32.value;break;
    }
}
std::wstring widen(const char* value){
    if(!value)return {};int n=MultiByteToWideChar(CP_UTF8,0,value,-1,nullptr,0);if(n<=1)return {};
    std::wstring result(size_t(n),L'\0');MultiByteToWideChar(CP_UTF8,0,value,-1,result.data(),n);result.pop_back();return result;
}
void configure_job(const scs_telemetry_configuration_t* c){
    if(!c||!c->id||strcmp(c->id,"job"))return;
    bool route_valid=job.route_valid;float seconds=job.route_seconds,distance=job.distance_m;
    job={};job.route_valid=route_valid;job.route_seconds=seconds;job.distance_m=distance;
    if(c->attributes)for(auto a=c->attributes;a->name;++a){
        if(a->value.type==SCS_VALUE_TYPE_string){
            auto text=widen(a->value.value_string.value);
            if(!strcmp(a->name,"cargo")){job.cargo=text;job.active=!text.empty();}
            else if(!strcmp(a->name,"cargo.id")&&!text.empty())job.active=true;
            else if(!strcmp(a->name,"source.city"))job.source=text;
            else if(!strcmp(a->name,"destination.city"))job.destination=text;
            else if(!strcmp(a->name,"destination.company"))job.company=text;
            else if(!strcmp(a->name,"job.market"))job.market=text;
        }else if(a->value.type==SCS_VALUE_TYPE_u32&&!strcmp(a->name,"delivery.time")){
            job.deadline=a->value.value_u32.value;job.deadline_valid=job.deadline!=0;
        }
    }
    if(job.market==L"external_contracts"||job.market==L"external_market")job.deadline_valid=false;
    log("Job configuration: active=%d deadline=%u valid=%d",job.active,job.deadline,job.deadline_valid);
}
BOOL CALLBACK find_game(HWND hwnd,LPARAM value){
    DWORD pid=0;GetWindowThreadProcessId(hwnd,&pid);
    if(pid==GetCurrentProcessId()&&IsWindowVisible(hwnd)&&hwnd!=ui::window.load()&&GetWindow(hwnd,GW_OWNER)==nullptr){
        wchar_t name[128]{};GetClassNameW(hwnd,name,128);
        RECT candidate{},previous{};
        HWND& target=*reinterpret_cast<HWND*>(value);
        GetClientRect(hwnd,&candidate);if(target)GetClientRect(target,&previous);
        if(wcsncmp(name,L"ParkRestAnywhere",16)&&candidate.right>=640&&candidate.bottom>=360
            &&int64_t(candidate.right)*candidate.bottom>int64_t(previous.right)*previous.bottom)target=hwnd;
    }return TRUE;
}
void error(const std::wstring& text){sequence={};view.screen=ui::Screen::error;view.status=text;log("Rest sequence cancelled");}
SCSAPI_VOID event(const scs_event_t id,const void* info,const scs_context_t){
    if(id==SCS_TELEMETRY_EVENT_paused){state.running=false;focus_diagnostic("paused");return;}
    if(id==SCS_TELEMETRY_EVENT_started){state.running=true;focus_diagnostic("started");return;}
    if(id==SCS_TELEMETRY_EVENT_configuration){
        auto c=static_cast<const scs_telemetry_configuration_t*>(info);
        configure_job(c);
        if(c&&c->id&&!strcmp(c->id,"truck")){native::release_pause();state.stopped=0;pending={};sequence={};view={};}
        return;
    }
    if(id==SCS_TELEMETRY_EVENT_frame_start){
        auto f=static_cast<const scs_telemetry_frame_start_t*>(info);
        if(f&&(f->flags&SCS_TELEMETRY_FRAME_START_FLAG_timer_restart)){
            native::release_pause();bool running=state.running;state={};state.running=running;pending={};sequence={};view={};
            job.route_valid=false; // Configuration arrives BEFORE timer_restart; preserve cargo and deadline.
            native::override={};log("Telemetry timer restarted; dynamic state invalidated; job configuration preserved");
        }return;
    }
    if(id!=SCS_TELEMETRY_EVENT_frame_end)return;
    if(!overlay_started){
        if(!state.running || !state.valid[0] || !state.valid[3])return;
        overlay_started=true;
#ifndef PARK_REST_ANYWHERE_TEST
        if(!ui::start())log("Overlay initialization failed");
        log("Keyboard event capture=%d",ui::hook_ready.load());
        gfx::set_trace(logfile);
        log("DX11 renderer hooks=%d",gfx::start());
#endif
    }
    auto now=GetTickCount64();
    if(now-last_language_check>=1000){
        last_language_check=now;auto language=native::language();
        i18n::russian=i18n::is_russian(language);
        if(language!=last_language){last_language=language;log("Game language=%s; interface=%s",language.c_str(),i18n::russian?"ru":"en");}
        if(state.valid[3]&&view.screen==ui::Screen::hidden){
            int offset=native::clock_offset(state.time);
            if(offset!=local_clock_offset){local_clock_offset=offset;log("CLOCK raw=%u local=%lld offset=%d",state.time,int64_t(state.time)+offset,offset);}
        }
    }
    auto_reload(now);
    DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);bool focused=pid==GetCurrentProcessId();
#ifdef PARK_REST_ANYWHERE_TEST
    focused=test_key!=0;
#endif
    unsigned actions=ui::commands.exchange(0);
    bool reload=edge(cfg.reload,focused),shot=edge(cfg.snapshot,focused);
    // Windows can silently remove a timed-out low-level keyboard hook.
    // A swallowed key does not update GetAsyncKeyState, so keep both paths live.
    const bool polled_rest=edge(cfg.rest,focused);
    const bool rest=polled_rest || (actions&ui::Toggle);
    if(rest)log("Rest hotkey vk=%d source=%s",cfg.rest.vk,(actions&ui::Toggle)?"hook":"poll");
    if(reload&&!sequence.active&&!sequence.waiting&&!pending.active)load_config();if(shot)snapshot("MANUAL");
    bool valid=std::all_of(std::begin(state.valid),std::end(state.valid),[](bool v){return v;});
    bool physical=valid&&std::isfinite(state.speed)&&std::abs(state.speed)*3.6<=cfg.max_kmh
        &&(!cfg.engine_off||!state.engine)&&(!cfg.parking||state.brake);
    bool ready=(state.running||native::owns_pause())&&physical;
    if(!physical)state.stopped=0;else if(!state.stopped)state.stopped=now;
    if(pending.active){
        if(native::owns_pause()){
            native::Context actual;
            if(native::inspect(actual)&&actual.economy==pending.economy){state.time=actual.time;state.remaining=int(actual.drive)-int(actual.used);}
        }
        if(valid&&state.time>=pending.before+pending.minutes){
            native::Context c;
            bool match=native::context(c,state.time,state.remaining)&&c.economy==pending.economy
                &&state.time-pending.before==pending.minutes&&c.used<=pending.expected_used+1;
            log("REST RESULT: clock_delta=%u remaining=%d native_fatigue_reset=%d",state.time-pending.before,state.remaining,match);
            view.screen=match?ui::Screen::done:ui::Screen::error;
            view.status=match?L"":i18n::tr(L"Время изменилось, но результат усталости требует проверки журнала",L"Time changed, but fatigue needs verification in the log");
            view.progress=1;view.elapsed=pending.minutes;pending={};
        }else if(now-pending.sent>10000){log("REST RESULT timeout; request will NOT be repeated");pending={};error(i18n::tr(L"Не удалось подтвердить отдых. Повторного запроса не будет.",L"Rest could not be confirmed. The request will not be repeated."));}
    }
    if(cfg.native_enabled&&ready&&!pending.active&&!sequence.active){
        native::Context c;
        if(native::context(c,state.time,state.remaining)&&(c.drive!=cfg.driving_minutes||c.rest!=cfg.rest_minutes)){
            if(native::apply(c,cfg.driving_minutes,cfg.rest_minutes)){
                log("Native schedule applied: drive=%u rest=%u",cfg.driving_minutes,cfg.rest_minutes);
                state.remaining=int(cfg.driving_minutes)-int(c.used);
                state.stopped=0;
                ready=false;
            }
        }
    }
    if(now-state.sample>=cfg.sample_ms){state.sample=now;snapshot("SAMPLE");
        int renderer_stage=gfx::stage.load();if(renderer_stage!=last_renderer_stage){last_renderer_stage=renderer_stage;log("DX11 renderer stage=%d hr=0x%08lx frames=%u",renderer_stage,gfx::last_error.load(),gfx::frames.load());}}
#ifndef PARK_REST_ANYWHERE_TEST
    if(!gfx::enabled){
        if(view.screen!=ui::Screen::hidden){
            view.screen=ui::Screen::hidden;sequence={};native::release_pause();ui::publish(view);
        }
        return;
    }
#endif
    if(rest&&!pending.active&&!sequence.active&&!sequence.waiting){
        snapshot("REST REQUEST");
        focus_diagnostic("menu_toggle");
        if(view.screen==ui::Screen::menu){view.screen=ui::Screen::hidden;}
        else {local_clock_offset=native::clock_offset(state.time);log("CLOCK menu raw=%u local=%lld offset=%d",state.time,int64_t(state.time)+local_clock_offset,local_clock_offset);
            view.screen=ui::Screen::menu;view.status.clear();ui::select(std::clamp(cfg.rest_minutes,60u,1440u));}
    }
    if(view.screen!=ui::Screen::hidden&&!native::owns_pause()){
        if(native::acquire_pause())log("UI pause acquired");
        else view.status=i18n::tr(L"Не удалось поставить игру на паузу. Отдых пока недоступен.",L"Could not pause the game. Rest is unavailable.");
    }
    ready=(state.running||native::owns_pause())&&physical;
    if((actions&ui::Cancel)&&!pending.active){
        sequence={};view.screen=ui::Screen::hidden;
    }
    if((actions&ui::Confirm)&&view.screen==ui::Screen::menu&&!pending.active){
        if(!native::owns_pause())view.status=i18n::tr(L"Дождитесь постановки игры на паузу",L"Wait for the game to pause");
        else if(!cfg.native_enabled)view.status=i18n::tr(L"Отдых выключен в INI: [plugin] enabled = 0",L"Rest is disabled in the INI: [plugin] enabled = 0");
        else if(!valid)view.status=i18n::tr(L"Дождитесь загрузки данных грузовика",L"Wait for the truck data to load");
        else if(!std::isfinite(state.speed)||std::abs(state.speed)*3.6>cfg.max_kmh)view.status=i18n::tr(L"Сначала полностью остановите грузовик",L"Stop the truck completely first");
        else if(cfg.engine_off&&state.engine)view.status=i18n::tr(L"Выключите двигатель",L"Switch off the engine");
        else if(cfg.parking&&!state.brake)view.status=i18n::tr(L"Включите стояночный тормоз",L"Apply the parking brake");
        else {
            unsigned selected=std::clamp(ui::choice.load(),60u,1440u);
            sequence={true,false,selected,state.time,0,now,0};
            view.screen=ui::Screen::waiting;view.status=i18n::tr(L"Проверяем условия отдыха",L"Checking rest conditions");view.total=selected;view.elapsed=0;view.progress=0;
        }
    }
    if(sequence.waiting){
        if(now-sequence.requested>15000)error(i18n::tr(L"Не удалось начать отдых. Вернитесь в кабину и проверьте условия.",L"Could not start resting. Return to the cab and check the conditions."));
        else if(!physical)error(i18n::tr(L"Условия отдыха изменились. Остановитесь, выключите двигатель и включите ручник.",L"Rest conditions changed. Stop, switch off the engine and apply the parking brake."));
        else if(ready&&state.stopped&&now-state.stopped>=cfg.stationary_ms){
            native::Context c;
            if(!native::context(c,state.time,state.remaining))error(i18n::tr(L"Не удалось проверить состояние игры. Отдых доступен только в одиночной игре на поддерживаемой сборке.",L"Game state could not be verified. Rest requires single player and a supported game build."));
            else if(c.drive==cfg.driving_minutes&&c.rest==cfg.rest_minutes){
                sequence.waiting=false;sequence.active=true;sequence.started=now;sequence.started_time=state.time;sequence.economy=c.economy;
                sequence.elapsed_ms=0;sequence.last_tick=now;
                view.screen=ui::Screen::sleeping;view.status=i18n::tr(L"Esc — отменить. Время применится после завершения отсчёта.",L"Esc to cancel. Game time changes after the countdown finishes.");
                log("Rest countdown started: %u minutes, animation=%u ms",sequence.minutes,cfg.animation_ms);
            }
        }
    }
    if(sequence.active){
        native::Context c;
        auto delta=now-sequence.last_tick;sequence.last_tick=now;
        if(!physical||!native::context(c,state.time,state.remaining)||c.economy!=sequence.economy
            ||state.time<sequence.started_time||state.time-sequence.started_time>5)error(i18n::tr(L"Отдых отменён: движение или изменение состояния игры.",L"Rest cancelled: the truck moved or the game state changed."));
        else if((!state.running&&!native::owns_pause())||!focused){view.status=i18n::tr(L"Игра на паузе — отсчёт приостановлен",L"Game paused — countdown paused");}
        else{
            sequence.elapsed_ms+=std::min<ULONGLONG>(delta,1000);
            view.status=i18n::tr(L"Esc — отменить. Время применится после завершения отсчёта.",L"Esc to cancel. Game time changes after the countdown finishes.");
            double progress=planning::accelerated_progress(double(sequence.elapsed_ms)/cfg.animation_ms);
            view.progress=progress;view.elapsed=unsigned(sequence.minutes*progress);
            if(progress>=1){
                unsigned minutes=sequence.minutes;
                pending={true,c.economy,state.time,minutes,now,planning::fatigue_after(c.used,c.drive,c.rest,minutes)};
                view.screen=ui::Screen::waiting;view.status=i18n::tr(L"Проверяем результат отдыха…",L"Verifying rest…");sequence={};
                log("Native rest dispatch: %u minutes",minutes);native::rest(c,minutes);state.stopped=0;
            }
        }
    }
    if(!view.game||!IsWindow(view.game))EnumWindows(find_game,reinterpret_cast<LPARAM>(&view.game));
    input_guard::attach(view.game);
    if(view.screen==ui::Screen::hidden&&native::pause_lease.active){native::release_pause();log("UI pause released; previous pause references preserved");}
    view.now=sequence.active?sequence.started_time+view.elapsed:state.time;
    view.baseline=cfg.rest_minutes;view.driving=cfg.driving_minutes;view.used=unsigned(std::max(0,int(cfg.driving_minutes)-state.remaining));
    view.job=job;view.eligible=physical;view.clock_offset=local_clock_offset;
    ui::publish(view);
}
}

SCSAPI_RESULT scs_telemetry_init(const scs_u32_t version,const scs_telemetry_init_params_t* params){
    if(version!=SCS_TELEMETRY_VERSION_1_00&&version!=SCS_TELEMETRY_VERSION_1_01)return SCS_RESULT_unsupported;
    if(!params)return SCS_RESULT_generic_error;
    auto p=static_cast<const scs_telemetry_init_params_v100_t*>(params);
    if(!p->common.game_id||(strcmp(p->common.game_id,"ats")&&strcmp(p->common.game_id,"eut2")))return SCS_RESULT_unsupported;
    overlay_started=false;game_log=p->common.log;state={};job={};sequence={};view={};last_language_check=0;last_language.clear();
    HMODULE module=nullptr;
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(&scs_telemetry_init),&module))return SCS_RESULT_generic_error;
    wchar_t path[32768];DWORD len=GetModuleFileNameW(module,path,32768);
    if(!len||len>=32768)return SCS_RESULT_generic_error;
    std::wstring root(path);root.resize(root.find_last_of(L"\\/")+1);ini=root+L"park_rest_anywhere.ini";
    logfile=_wfopen((root+L"park_rest_anywhere.log").c_str(),L"a");
    native::verify_executable(p->common.game_id);pending={};ini_stamp_valid=false;last_ini_check=0;
    log("Park & Rest Anywhere 1.3.1-test2 DX11; API=%u game_data_version=%u native_EXE_verified=%d",version,p->common.game_version,native::verified);log("Native build profile: %s %s",p->common.game_id,native::supported_version());load_config();last_renderer_stage=-1;local_clock_offset=0;
    struct Channel {const char* name;scs_value_type_t type;};
    Channel channels[]={{"truck.speed",SCS_VALUE_TYPE_float},{"truck.engine.enabled",SCS_VALUE_TYPE_bool},
        {"truck.brake.parking",SCS_VALUE_TYPE_bool},{"game.time",SCS_VALUE_TYPE_u32},{"rest.stop",SCS_VALUE_TYPE_s32}};
    unsigned done=0;scs_event_t events[]={SCS_TELEMETRY_EVENT_started,SCS_TELEMETRY_EVENT_paused,
        SCS_TELEMETRY_EVENT_frame_start,SCS_TELEMETRY_EVENT_frame_end,SCS_TELEMETRY_EVENT_configuration};
    unsigned evdone=0;
    for(auto& c:channels){
        if(p->register_for_channel(c.name,SCS_U32_NIL,c.type,SCS_TELEMETRY_CHANNEL_FLAG_no_value,
            channel,reinterpret_cast<void*>(uintptr_t(done)))!=SCS_RESULT_ok)goto failed;
        ++done;
    }
    for(auto e:events){if(p->register_for_event(e,event,nullptr)!=SCS_RESULT_ok)goto failed;++evdone;}
    if(p->register_for_channel("truck.navigation.time",SCS_U32_NIL,SCS_VALUE_TYPE_float,SCS_TELEMETRY_CHANNEL_FLAG_no_value,channel,reinterpret_cast<void*>(5))!=SCS_RESULT_ok)log("Navigation ETA is unavailable");
    if(p->register_for_channel("truck.navigation.distance",SCS_U32_NIL,SCS_VALUE_TYPE_float,SCS_TELEMETRY_CHANNEL_FLAG_no_value,channel,reinterpret_cast<void*>(6))!=SCS_RESULT_ok)log("Navigation distance is unavailable");

    return SCS_RESULT_ok;
failed:
    log("Required telemetry registration failed; plugin disabled");
    for(unsigned i=0;i<evdone;++i)p->unregister_from_event(events[i]);
    for(unsigned i=0;i<done;++i)p->unregister_from_channel(channels[i].name,SCS_U32_NIL,channels[i].type);
    if(logfile){fclose(logfile);logfile=nullptr;}game_log=nullptr;return SCS_RESULT_generic_error;
}
SCSAPI_VOID scs_telemetry_shutdown(){native::release_pause();input_guard::detach();gfx::stop();ui::stop();native::restore();pending={};sequence={};view={};log("Shutdown");if(logfile){fclose(logfile);logfile=nullptr;}state={};game_log=nullptr;}
