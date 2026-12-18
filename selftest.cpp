#include "plugin.cpp"
#include <cassert>
#include "gpu_test.hpp"
unsigned registered_channels=0,registered_events=0,removed_channels=0,removed_events=0,fail_channel=999;
SCSAPI_RESULT register_channel(const scs_string_t,const scs_u32_t,const scs_value_type_t,const scs_u32_t,const scs_telemetry_channel_callback_t,const scs_context_t){
    if(registered_channels==fail_channel)return SCS_RESULT_generic_error;
    ++registered_channels;return SCS_RESULT_ok;
}
SCSAPI_RESULT register_event(const scs_event_t,const scs_telemetry_event_callback_t,const scs_context_t){++registered_events;return SCS_RESULT_ok;}
SCSAPI_RESULT unregister_channel(const scs_string_t,const scs_u32_t,const scs_value_type_t){++removed_channels;return SCS_RESULT_ok;}
SCSAPI_RESULT unregister_event(const scs_event_t){++removed_events;return SCS_RESULT_ok;}
bool fake_pause(uintptr_t game,bool add){unsigned count=0;if(!native::read(game+0xac0,count)||(!add&&!count))return false;return native::write(game+0xac0,add?count+1:count-1);}
void check_executable_image(const char* path,const native::Profile& expected){
    HANDLE file=CreateFileA(path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);assert(file!=INVALID_HANDLE_VALUE);
    HANDLE mapping=CreateFileMappingW(file,nullptr,PAGE_READONLY|SEC_IMAGE_NO_EXECUTE,0,0,nullptr);assert(mapping);
    void* base=MapViewOfFile(mapping,FILE_MAP_READ,0,0,0);assert(base);
    native::image=reinterpret_cast<uintptr_t>(base);
    assert(native::validate_image(expected));
    for(const auto& other:native::profiles)if(&other!=&expected)assert(!native::validate_image(other));
    UnmapViewOfFile(base);CloseHandle(mapping);CloseHandle(file);native::image=0;
}
int main(int argc,char** argv){
    assert((argc-1)%3==0);
    assert(!native::profile_for_hash(nullptr));assert(!native::profile_for_hash("unknown"));
    for(const auto& candidate:native::profiles)assert(native::profile_for_hash(candidate.sha256)==&candidate);
    for(int i=1;i<argc;i+=3){
        const auto* expected=native::profile_for_hash(argv[i+2]);
        assert(expected && !strcmp(expected->game_id,argv[i]));
        check_executable_image(argv[i+1],*expected);
        printf("PASS: %s %s hash and native signatures match\n",expected->game_id,expected->version);
    }
    wchar_t full[32768];assert(GetFullPathNameW(L"selftest-settings.ini",32768,full,nullptr));ini=full;
    FILE* f=_wfopen(ini.c_str(),L"wb");assert(f);
    fputs("[keys]\nrest=CTRL+ALT+F12\n[schedule]\nrest_hours=6.5\ndriving_hours=20\n",f);fclose(f);
    load_config();assert(cfg.rest_minutes==390&&cfg.driving_minutes==1200);
    assert(cfg.rest.vk==VK_F12&&cfg.rest.ctrl&&cfg.rest.alt&&!cfg.rest.shift);
    assert(cfg.reload.vk==VK_F10&&cfg.reload.ctrl&&cfg.reload.shift&&!cfg.reload.alt);
    assert(!auto_reload(GetTickCount64()+2000));
    assert(WritePrivateProfileStringW(L"schedule",L"rest_hours",L"7.25",ini.c_str()));
    assert(auto_reload(GetTickCount64()+4000));assert(cfg.rest_minutes==435);
    assert(!auto_reload(GetTickCount64()+6000));
    f=_wfopen(ini.c_str(),L"wb");assert(f);
    fputs("[keys]\nrest=F12garbage\n[schedule]\nrest_hours=nan\ndriving_hours=1000\n",f);fclose(f);
    load_config();assert(cfg.rest_minutes==360&&cfg.driving_minutes==1080&&cfg.rest.vk==0);
    DeleteFileW(ini.c_str());
    assert(scs_telemetry_init(0,nullptr)==SCS_RESULT_unsupported);
    assert(scs_telemetry_init(SCS_TELEMETRY_VERSION_1_01,nullptr)==SCS_RESULT_generic_error);
    scs_telemetry_init_params_v100_t parameters{};parameters.common.game_id="unknown";
    assert(scs_telemetry_init(SCS_TELEMETRY_VERSION_1_01,&parameters)==SCS_RESULT_unsupported);
    parameters.common.game_id="ats";
    parameters.register_for_channel=register_channel;parameters.register_for_event=register_event;
    parameters.unregister_from_channel=unregister_channel;parameters.unregister_from_event=unregister_event;
    assert(scs_telemetry_init(SCS_TELEMETRY_VERSION_1_01,&parameters)==SCS_RESULT_ok);
    assert(registered_channels==7&&registered_events==5);scs_telemetry_shutdown();
    parameters.common.game_id="eut2";
    registered_channels=registered_events=removed_channels=removed_events=0;
    assert(scs_telemetry_init(SCS_TELEMETRY_VERSION_1_01,&parameters)==SCS_RESULT_ok);
    assert(registered_channels==7&&registered_events==5);scs_telemetry_shutdown();
    registered_channels=registered_events=removed_channels=removed_events=0;fail_channel=2;
    assert(scs_telemetry_init(SCS_TELEMETRY_VERSION_1_01,&parameters)==SCS_RESULT_generic_error);
    assert(registered_channels==2&&removed_channels==2&&registered_events==0);
    assert(!native::verify_executable("eut2"));
    scs_value_t v{};v.value_float.value=-0.1f;channel("truck.speed",0,&v,nullptr);
    assert(state.valid[0]&&state.speed==-0.1f);channel("truck.speed",0,nullptr,nullptr);assert(!state.valid[0]);
    state.running=true;scs_telemetry_configuration_t configuration{};configuration.id="job";
    event(SCS_TELEMETRY_EVENT_configuration,&configuration,nullptr);assert(state.running);
    scs_named_value_t attributes[5]{};
    attributes[0].name="cargo";attributes[0].value.type=SCS_VALUE_TYPE_string;attributes[0].value.value_string.value="Equipment";
    attributes[1].name="source.city";attributes[1].value.type=SCS_VALUE_TYPE_string;attributes[1].value.value_string.value="Hamburg";
    attributes[2].name="destination.city";attributes[2].value.type=SCS_VALUE_TYPE_string;attributes[2].value.value_string.value="Berlin";
    attributes[3].name="delivery.time";attributes[3].value.type=SCS_VALUE_TYPE_u32;attributes[3].value.value_u32.value=45287;
    configuration.attributes=attributes;event(SCS_TELEMETRY_EVENT_configuration,&configuration,nullptr);
    assert(job.active&&job.deadline==45287&&job.source==L"Hamburg");
    scs_telemetry_frame_start_t restart{};restart.flags=SCS_TELEMETRY_FRAME_START_FLAG_timer_restart;
    event(SCS_TELEMETRY_EVENT_frame_start,&restart,nullptr);
    assert(job.active&&job.deadline==45287&&job.cargo==L"Equipment");
    state.stopped=100;
    event(SCS_TELEMETRY_EVENT_paused,nullptr,nullptr);assert(!state.running&&state.stopped==100);
    event(SCS_TELEMETRY_EVENT_started,nullptr,nullptr);assert(state.running&&state.stopped==100);
    planning::Delivery delivery;delivery.active=delivery.deadline_valid=delivery.route_valid=true;
    delivery.deadline=2000;delivery.route_seconds=7200;
    auto estimate=planning::estimate(1000,360,delivery);assert(estimate.valid&&estimate.arrival==1480&&estimate.slack==520);
    estimate=planning::estimate(1000,1440,delivery);assert(estimate.valid&&estimate.slack==-560);
    delivery.route_valid=false;assert(!planning::estimate(1000,360,delivery).valid);
    assert(planning::fatigue_after(535,1080,360,360)==0);
    assert(planning::fatigue_after(535,1080,360,60)==355);
    assert(planning::fatigue_after(535,1080,360,1440)==0);
    ui::select(0);assert(ui::choice==60);ui::select(2000);assert(ui::choice==1440);
    ui::Model menu;menu.screen=ui::Screen::menu;menu.baseline=360;ui::publish(menu);
    ui::click(400,330);assert(ui::choice==1440);ui::click(50,390);assert(ui::choice==60);
    ui::click(700,330);assert(ui::choice==360);
    ui::click(600,630);assert(ui::commands.exchange(0)&ui::Confirm);
    overlay_started=true; // Simulate an already open overlay while paused.
    view={};view.screen=ui::Screen::menu;state={};std::fill(std::begin(state.valid),std::end(state.valid),true);
    state.brake=true;state.stopped=GetTickCount64()-5000;cfg.native_enabled=true;
    ui::commands=ui::Confirm;event(SCS_TELEMETRY_EVENT_frame_end,nullptr,nullptr);
    assert(!sequence.waiting&&view.screen==ui::Screen::menu&&!pending.active); // Refuse a rest without a verified pause backend.
    ui::commands=ui::Cancel;event(SCS_TELEMETRY_EVENT_frame_end,nullptr,nullptr);
    assert(!sequence.waiting&&view.screen==ui::Screen::hidden&&!pending.active);cfg.native_enabled=false;
    // Simulate a registered hook that has stopped delivering key events.
    cfg.rest={};cfg.rest.vk=VK_F9;
    ui::hook_ready=true;
    event(SCS_TELEMETRY_EVENT_frame_end,nullptr,nullptr);
    test_key=VK_F9;
    event(SCS_TELEMETRY_EVENT_frame_end,nullptr,nullptr);
    assert(view.screen==ui::Screen::menu);
    event(SCS_TELEMETRY_EVENT_frame_end,nullptr,nullptr);
    assert(view.screen==ui::Screen::menu);
    test_key=0;
    event(SCS_TELEMETRY_EVENT_frame_end,nullptr,nullptr);
    ui::commands=ui::Toggle;
    event(SCS_TELEMETRY_EVENT_frame_end,nullptr,nullptr);
    assert(view.screen==ui::Screen::hidden);
    ui::hook_ready=false;
    assert(ui::start());assert(ui::window.load()!=nullptr);
    assert(GetWindowLongPtrW(ui::window,GWL_EXSTYLE)&WS_EX_NOACTIVATE);
    assert(!IsWindowVisible(ui::window));
    assert(ui::proc(ui::window,WM_MOUSEACTIVATE,0,0)==MA_NOACTIVATE);
    ui::stop();assert(ui::window.load()==nullptr);
    // A synthetic process layout verifies pointer validation and transactional overrides.
    for(const auto& layout:native::profiles){
    native::profile=&layout;
    auto region=VirtualAlloc(nullptr,0x3800000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);assert(region);
    native::image=reinterpret_cast<uintptr_t>(region);native::verified=true;
    uintptr_t economy=native::image+0x1000,player=native::image+0x4000,limits=native::image+0x5000;
    assert(native::write(native::image+native::profile->economy_slot,economy));
    assert(native::write(economy+8,0x80000000u));native::write(economy+0x18,player);native::write(economy+0x170,limits);
    native::write(economy+0x19c,1000u);native::write(player+0x50,60u);native::write(limits+0xc0,660u);native::write(limits+0xc4,540u);
    native::Context c;assert(native::context(c,1000,600));assert(!native::context(c,999,600));assert(!native::context(c,1000,599));
    std::array<char,8> language_name{'g','_','l','a','n','g','\0','\0'};
    native::write(native::image+native::profile->lang_object+8,language_name);
    std::array<char,101> code{};memcpy(code.data(),"ru_ru",6);native::write(native::image+native::profile->lang_object+0xb1,code);
    assert(native::language()=="ru_ru");assert(i18n::is_russian(native::language()));
    code={};memcpy(code.data(),"de_de",6);native::write(native::image+native::profile->lang_object+0xb1,code);
    assert(!i18n::is_russian(native::language()));assert(i18n::is_russian("RU-RU"));assert(!i18n::is_russian("en_gb"));
    i18n::russian=true;assert(planning::duration(360)==L"6 ч 00 мин");
    assert(planning::relative_time(1450,1430)==L"Завтра в 00:10");
    assert(planning::relative_time(1450,1430,120)==L"Сегодня в 02:10");
    assert(planning::relative_time(2*1440+300,100)==L"Послезавтра в 05:00");
    assert(planning::relative_time(4*1440+300,100)==L"Через 4 дня, в 05:00");
    assert(planning::relative_time(14*1440+300,100)==L"Через 14 дней, в 05:00");
    assert(planning::weekday_time(29*1440+420)==L"вторник, 07:00");
    assert(planning::rested_duration(360)==L"6 часов");
    i18n::russian=false;assert(planning::duration(360)==L"6 h 00 min");
    assert(planning::relative_time(1450,1430)==L"Tomorrow at 00:10");
    assert(planning::accelerated_progress(0)==0&&planning::accelerated_progress(1)==1);
    assert(planning::accelerated_progress(0.3)<0.1);
    assert(planning::accelerated_progress(1)-planning::accelerated_progress(0.9)>planning::accelerated_progress(0.2)-planning::accelerated_progress(0.1));
    assert(input_guard::blocks(WM_INPUT)&&input_guard::blocks(WM_LBUTTONDOWN)&&!input_guard::blocks(WM_SIZE));
    uintptr_t game=native::image+0x7000;native::write(native::image+native::profile->pause_owner_slot,game);native::test_pause_call=fake_pause;
    uintptr_t unrelated=native::image+0x9000;
    native::write(native::image+native::profile->world_slot,unrelated);native::write(unrelated+0xac0,1042584500u);
    native::write(game+0xac0,1u);assert(native::acquire_pause());unsigned pause_count=0;
    native::read(game+0xac0,pause_count);assert(pause_count==2);assert(native::acquire_pause());
    native::release_pause();native::read(game+0xac0,pause_count);assert(pause_count==1); // Preserve pre-existing pause.
    unsigned unrelated_value=0;native::read(unrelated+0xac0,unrelated_value);assert(unrelated_value==1042584500u);
    native::write(game+0xac0,0u);
    state={};std::fill(std::begin(state.valid),std::end(state.valid),true);state.time=1000;state.remaining=600;state.brake=true;
    sequence={};sequence.active=true;sequence.economy=economy;sequence.started_time=1000;
    sequence.elapsed_ms=500;sequence.last_tick=GetTickCount64()-100;
    view={};view.screen=ui::Screen::sleeping;cfg.native_enabled=true;
    event(SCS_TELEMETRY_EVENT_frame_end,nullptr,nullptr);
    assert(sequence.active&&sequence.elapsed_ms==500); // A paused game must suspend, not cancel, the countdown.
    ui::commands=ui::Cancel;event(SCS_TELEMETRY_EVENT_frame_end,nullptr,nullptr);assert(!sequence.active&&!pending.active);
    cfg.native_enabled=false;
    assert(native::apply(c,1080,360));unsigned n=0;native::read(limits+0xc0,n);assert(n==1080);
    native::restore();native::read(limits+0xc0,n);assert(n==660);native::read(limits+0xc4,n);assert(n==540);
    native::write(native::image+native::profile->session_slot,player);native::write(player+0xb,static_cast<unsigned char>(8));
    assert(!native::context(c,1000,600));
    VirtualFree(region,0,MEM_RELEASE);native::verified=false;native::image=0;
    native::test_pause_call=nullptr;native::profile=nullptr;
    }
    test_gpu();
    puts("PASS: INI validation, hotkeys, SDK guards, state events, EXE rejection, native layout/readback, schedule apply/restore, network rejection");
}
