#pragma once
#include <atomic>
#include <mutex>
#include <windowsx.h>
#include "planning.hpp"

namespace ui {
enum class Screen {hidden,menu,waiting,sleeping,done,error};
constexpr unsigned Toggle=1,Confirm=2,Cancel=4;
struct Model {
    Screen screen=Screen::hidden;
    HWND game=nullptr;
    unsigned now=0,baseline=360,driving=1080,used=0,total=360,elapsed=0;
    int clock_offset=0;
    double progress=0;
    bool eligible=false;
    planning::Delivery job;
    std::wstring status;
};
std::mutex mutex;
Model current;
std::atomic<unsigned> commands{0},choice{360},hotkey{VK_F9};
std::atomic<Screen> key_screen{Screen::hidden};
std::atomic<HWND> window{nullptr};
HANDLE thread_handle=nullptr,ready_event=nullptr;
HHOOK keyboard_hook=nullptr;
HHOOK mouse_hook=nullptr;
std::atomic<float> cursor_x{960},cursor_y{540},panel_x{560},panel_y{200},panel_scale{1};
std::atomic<unsigned> canvas_width{1920},canvas_height{1080};
HMODULE module=nullptr;
std::atomic<bool> hook_ready{false};
DWORD thread_id=0;
Screen displayed=Screen::hidden;
double scale=1;
bool pressed[256]{},suppressed[256]{};
constexpr int Width=800,Height=680;
unsigned packed_key(int vk,bool ctrl,bool shift,bool alt){return unsigned(vk)|(ctrl?0x100u:0)|(shift?0x200u:0)|(alt?0x400u:0);}
void publish(const Model& model){std::lock_guard<std::mutex> guard(mutex);current=model;
    if(model.screen==Screen::menu&&key_screen!=Screen::menu){cursor_x=canvas_width.load()/2.0f;cursor_y=canvas_height.load()/2.0f;}
    key_screen=model.screen;}
Model model(){std::lock_guard<std::mutex> guard(mutex);return current;}
void select(unsigned minutes){choice=std::clamp(minutes,60u,1440u);if(window)InvalidateRect(window,nullptr,FALSE);}
LRESULT CALLBACK hook(int code,WPARAM wp,LPARAM lp){
    if(code==HC_ACTION){
        auto k=reinterpret_cast<KBDLLHOOKSTRUCT*>(lp);unsigned vk=k->vkCode;
        if(vk<256){
            bool isdown=wp==WM_KEYDOWN||wp==WM_SYSKEYDOWN;
            bool repeat=pressed[vk];pressed[vk]=isdown;
            if(!isdown&&suppressed[vk]){suppressed[vk]=false;return 1;}
            DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);
            if(isdown&&pid==GetCurrentProcessId()&&vk==VK_ESCAPE&&key_screen!=Screen::hidden){
                if(!repeat)commands.fetch_or(Cancel);suppressed[vk]=true;return 1;
            }
            if(isdown&&pid==GetCurrentProcessId()&&key_screen==Screen::menu){
                if(vk==VK_RETURN){if(!repeat)commands.fetch_or(Confirm);suppressed[vk]=true;return 1;}
                if(vk==VK_LEFT||vk==VK_DOWN){if(!repeat)select(choice.load()>60?choice.load()-60:60);suppressed[vk]=true;return 1;}
                if(vk==VK_RIGHT||vk==VK_UP){if(!repeat)select(choice.load()+60);suppressed[vk]=true;return 1;}
            }
            unsigned binding=hotkey.load();
            bool ctrl=(GetAsyncKeyState(VK_CONTROL)&0x8000)!=0;
            bool shift=(GetAsyncKeyState(VK_SHIFT)&0x8000)!=0;
            bool alt=(GetAsyncKeyState(VK_MENU)&0x8000)!=0;
            if(isdown&&pid==GetCurrentProcessId()&&vk==(binding&255)&&ctrl==bool(binding&0x100)&&shift==bool(binding&0x200)&&alt==bool(binding&0x400)){
                if(!repeat)commands.fetch_or(Toggle);suppressed[vk]=true;return 1;
            }
            if(isdown&&pid==GetCurrentProcessId()&&key_screen!=Screen::hidden
                &&vk!=VK_LWIN&&vk!=VK_RWIN&&vk!=VK_CONTROL&&vk!=VK_LCONTROL&&vk!=VK_RCONTROL
                &&vk!=VK_SHIFT&&vk!=VK_LSHIFT&&vk!=VK_RSHIFT&&vk!=VK_MENU&&vk!=VK_LMENU&&vk!=VK_RMENU
                &&vk!=VK_F12&&!(alt&&(vk==VK_TAB||vk==VK_F4))){suppressed[vk]=true;return 1;}
        }
    }return CallNextHookEx(keyboard_hook,code,wp,lp);
}
RECT rect(int x,int y,int w,int h){return {int(x*scale),int(y*scale),int((x+w)*scale),int((y+h)*scale)};}
void fill(HDC dc,RECT r,COLORREF color,int radius=0){
    HBRUSH b=CreateSolidBrush(color);auto old=SelectObject(dc,b);auto pen=SelectObject(dc,GetStockObject(NULL_PEN));
    if(radius)RoundRect(dc,r.left,r.top,r.right,r.bottom,int(radius*scale),int(radius*scale));else FillRect(dc,&r,b);
    SelectObject(dc,old);SelectObject(dc,pen);DeleteObject(b);
}
void text(HDC dc,const std::wstring& value,int x,int y,int w,int h,int size,COLORREF color,int weight=FW_NORMAL,UINT format=DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS){
    auto font=CreateFontW(-int(size*scale),0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    auto old=SelectObject(dc,font);SetTextColor(dc,color);SetBkMode(dc,TRANSPARENT);auto r=rect(x,y,w,h);DrawTextW(dc,value.c_str(),-1,&r,format);SelectObject(dc,old);DeleteObject(font);
}
bool inside(int x,int y,int rx,int ry,int rw,int rh){return x>=rx&&x<rx+rw&&y>=ry&&y<ry+rh;}
void button(HDC dc,const std::wstring& label,int x,int y,int w,int h,bool accent=false,bool selected=false){
    fill(dc,rect(x,y,w,h),accent?RGB(244,182,92):selected?RGB(75,66,48):RGB(43,49,60),12);
    text(dc,label,x,y,w,h,16,accent?RGB(20,23,29):RGB(231,235,241),FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
}
void paint(HDC dc){
    auto m=model();auto selected=choice.load();auto e=planning::estimate(m.now,selected,m.job);
    const auto white=RGB(240,243,248),muted=RGB(158,169,186),amber=RGB(244,182,92),green=RGB(117,218,170),red=RGB(255,137,133);
    fill(dc,rect(0,0,Width,Height),RGB(20,24,31),24);
    if(m.screen==Screen::done){
        text(dc,i18n::tr(L"Отдых завершён",L"Rest complete"),32,180,736,72,38,white,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        text(dc,i18n::tr(L"Вы отдохнули ",L"You rested for ")+planning::rested_duration(m.total),32,275,736,54,27,white,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        text(dc,i18n::tr(L"Сейчас: ",L"Now: ")+planning::weekday_time(m.now,m.clock_offset),32,365,736,40,21,muted,FW_NORMAL,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        button(dc,i18n::tr(L"Закрыть",L"Close"),250,600,300,46);return;
    }
    text(dc,m.screen==Screen::sleeping?i18n::tr(L"Время отдохнуть",L"Time to rest"):i18n::tr(L"Отдых в пути",L"Rest on the road"),32,24,700,43,30,white,FW_SEMIBOLD);
    if(m.screen==Screen::menu){
        text(dc,i18n::tr(L"Выберите перерыв и проверьте время доставки",L"Choose your rest and check the delivery estimate"),32,74,720,25,16,muted);
        fill(dc,rect(32,112,736,144),RGB(30,36,46),14);
        text(dc,m.job.active?(m.job.cargo.empty()?i18n::tr(L"Текущий заказ",L"Current job"):m.job.cargo):i18n::tr(L"Активного заказа нет",L"No active job"),50,121,700,28,19,white,FW_SEMIBOLD);
        text(dc,m.job.active?m.job.source+L"  →  "+m.job.destination:i18n::tr(L"Можно отдохнуть без расчёта доставки",L"Rest without a delivery estimate"),50,153,700,24,16,muted);
        fill(dc,rect(50,188,344,54),RGB(39,46,58),10);fill(dc,rect(406,188,344,54),RGB(39,46,58),10);
        text(dc,i18n::tr(L"До прибытия",L"To destination"),62,192,320,18,12,muted,FW_SEMIBOLD);
        std::wstring route=m.job.route_valid?planning::duration(unsigned(std::ceil(m.job.route_seconds/60)))+L" · "+std::to_wstring(int(m.job.distance_m/1000))+i18n::tr(L" км",L" km"):i18n::tr(L"Маршрут GPS не рассчитан",L"GPS route unavailable");
        text(dc,route,62,215,320,22,16,white,FW_SEMIBOLD);
        text(dc,i18n::tr(L"Дедлайн",L"Deadline"),418,192,320,18,12,muted,FW_SEMIBOLD);
        text(dc,m.job.deadline_valid?planning::relative_time(m.job.deadline,m.now,m.clock_offset):L"—",418,215,320,22,16,white,FW_SEMIBOLD);
        text(dc,i18n::tr(L"ДЛИТЕЛЬНОСТЬ ОТДЫХА",L"REST DURATION"),32,273,650,25,13,muted,FW_SEMIBOLD);
        button(dc,L"−",32,311,48,50);text(dc,planning::duration(selected),92,306,275,58,29,white,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        button(dc,L"+",380,311,48,50);button(dc,i18n::tr(L"Полный отдых",L"Full rest"),548,311,220,50,false,selected>=m.baseline);
        unsigned presets[]={60,180,360,540,720,1440};
        for(int i=0;i<6;++i)button(dc,std::to_wstring(presets[i]/60)+i18n::tr(L" ч",L" h"),32+i*124,374,116,37,false,selected==presets[i]);
        text(dc,selected>=m.baseline?i18n::tr(L"Водитель полностью восстановится",L"The driver will fully recover"):i18n::tr(L"Короткий отдых · восстановление частичное",L"Short rest · partial recovery"),32,420,736,27,16,selected>=m.baseline?green:amber);
        text(dc,i18n::tr(L"Окончание отдыха",L"Rest ends"),32,458,290,24,15,muted);text(dc,planning::relative_time(int64_t(m.now)+selected,m.now,m.clock_offset),350,458,418,24,16,white,FW_SEMIBOLD,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
        if(e.valid){
            text(dc,i18n::tr(L"Прибытие после отдыха",L"Arrival after rest"),32,489,320,24,15,muted);text(dc,planning::relative_time(e.arrival,m.now,m.clock_offset),350,489,418,24,16,white,FW_SEMIBOLD,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
            text(dc,e.slack>=0?i18n::tr(L"Запас до дедлайна: ",L"Time before deadline: ")+planning::duration(e.slack):i18n::tr(L"Опоздание на ",L"Late by ")+planning::duration(-e.slack),32,523,736,27,18,e.slack>=0?green:red,FW_SEMIBOLD);
        }else text(dc,m.job.market==L"external_contracts"||m.job.market==L"external_market"?i18n::tr(L"Внешний заказ: срок идёт по реальному времени",L"External job: the deadline uses real time"):m.job.active?i18n::tr(L"Недостаточно данных для оценки доставки",L"Not enough data for a delivery estimate"):i18n::tr(L"Без заказа · ограничений по доставке нет",L"No active job · no delivery deadline"),32,509,736,30,16,muted);
        text(dc,m.status.empty()?i18n::tr(L"Время прибытия — оценка по текущему маршруту GPS",L"Estimated arrival based on the current GPS route"):m.status,32,554,736,28,14,m.status.empty()?muted:amber);
        button(dc,i18n::tr(L"Закрыть · Esc",L"Close · Esc"),32,609,220,44);button(dc,e.valid&&e.slack<0?i18n::tr(L"Всё равно отдохнуть",L"Rest anyway"):i18n::tr(L"Отдохнуть",L"Rest"),452,609,316,44,true);
    }else{
        bool sleeping=m.screen==Screen::sleeping;
        text(dc,m.screen==Screen::waiting?i18n::tr(L"Готовимся ко сну…",L"Preparing to rest…"):sleeping?i18n::tr(L"Двигатель выключен. Всё остальное подождёт.",L"Engine off. Rest in progress."):m.screen==Screen::done?i18n::tr(L"Отдых завершён",L"Rest complete"):i18n::tr(L"Отдых прерван",L"Rest interrupted"),32,106,736,30,18,muted);
        unsigned remaining=m.total>m.elapsed?m.total-m.elapsed:0;
        text(dc,sleeping?planning::duration(remaining):m.screen==Screen::done?i18n::tr(L"Хорошего пути",L"Enjoy the drive"):i18n::tr(L"Подождите",L"Please wait"),32,220,736,90,48,white,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        fill(dc,rect(70,348,660,12),RGB(43,49,60),10);
        fill(dc,rect(70,348,int(660*std::clamp(m.progress,0.0,1.0)),12),amber,10);
        text(dc,i18n::tr(L"Отдых: ",L"Rest: ")+planning::duration(m.total),50,389,700,32,19,white,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        text(dc,i18n::tr(L"Пробуждение · ",L"Wake up · ")+planning::relative_time(int64_t(m.now)+(sleeping?remaining:0),m.now,m.clock_offset),50,427,700,30,17,muted,FW_NORMAL,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        text(dc,m.status,60,480,680,66,17,m.screen==Screen::error?red:muted,FW_NORMAL,DT_CENTER|DT_WORDBREAK);
        button(dc,sleeping||m.screen==Screen::waiting?i18n::tr(L"Отменить · Esc",L"Cancel · Esc"):i18n::tr(L"Закрыть",L"Close"),250,600,300,46);
    }
}
void click(int x,int y){
    auto m=model();auto n=choice.load();
    if(m.screen!=Screen::menu){if(inside(x,y,250,600,300,46))commands.fetch_or(Cancel);return;}
    if(inside(x,y,32,311,48,50))select(n>60?n-60:60);
    else if(inside(x,y,380,311,48,50))select(n+60);
    else if(inside(x,y,548,311,220,50))select(m.baseline);
    else if(y>=374&&y<411&&x>=32&&x<768){unsigned presets[]={60,180,360,540,720,1440};int i=(x-32)/124;if(i<6&&x<32+i*124+116)select(presets[i]);}
    else if(inside(x,y,32,609,220,44))commands.fetch_or(Cancel);
    else if(inside(x,y,452,609,316,44))commands.fetch_or(Confirm);
}
LRESULT CALLBACK mouse(int code,WPARAM wp,LPARAM lp){
    if(code==HC_ACTION&&key_screen!=Screen::hidden){
        DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);
        auto info=reinterpret_cast<MSLLHOOKSTRUCT*>(lp);
        if(pid==GetCurrentProcessId()&&!(info->flags&LLMHF_INJECTED)){
            if(wp==WM_MOUSEMOVE){
                POINT actual{};GetCursorPos(&actual);
                cursor_x=std::clamp(cursor_x.load()+float(info->pt.x-actual.x),0.0f,float(canvas_width.load()-1));
                cursor_y=std::clamp(cursor_y.load()+float(info->pt.y-actual.y),0.0f,float(canvas_height.load()-1));
            }else if(wp==WM_LBUTTONUP){
                float factor=std::max(0.01f,panel_scale.load());
                click(int((cursor_x.load()-panel_x.load())/factor),int((cursor_y.load()-panel_y.load())/factor));
            }else if(wp==WM_MOUSEWHEEL&&key_screen==Screen::menu){
                if(static_cast<short>(HIWORD(info->mouseData))>0)select(choice.load()+60);else select(choice.load()>60?choice.load()-60:60);
            }
            return 1;
        }
    }return CallNextHookEx(mouse_hook,code,wp,lp);
}
LRESULT CALLBACK proc(HWND hwnd,UINT message,WPARAM wp,LPARAM lp){
    switch(message){
    case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
    case WM_SETCURSOR:SetCursor(LoadCursorW(nullptr,MAKEINTRESOURCEW(32512)));return TRUE;
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{PAINTSTRUCT p;HDC dc=BeginPaint(hwnd,&p);RECT bounds;GetClientRect(hwnd,&bounds);auto memory=CreateCompatibleDC(dc);auto bitmap=CreateCompatibleBitmap(dc,bounds.right,bounds.bottom);auto old=SelectObject(memory,bitmap);paint(memory);BitBlt(dc,0,0,bounds.right,bounds.bottom,memory,0,0,SRCCOPY);SelectObject(memory,old);DeleteObject(bitmap);DeleteDC(memory);EndPaint(hwnd,&p);return 0;}
    case WM_LBUTTONUP:click(int(GET_X_LPARAM(lp)/scale),int(GET_Y_LPARAM(lp)/scale));return 0;
    case WM_KEYDOWN:
        if(wp==VK_ESCAPE)commands.fetch_or(Cancel);
        else if(wp==VK_RETURN)commands.fetch_or(Confirm);
        else if(wp==VK_LEFT||wp==VK_DOWN)select(choice.load()>60?choice.load()-60:60);
        else if(wp==VK_RIGHT||wp==VK_UP)select(choice.load()+60);
        return 0;
    case WM_MOUSEWHEEL:if(GET_WHEEL_DELTA_WPARAM(wp)>0)select(choice.load()+60);else select(choice.load()>60?choice.load()-60:60);return 0;
    case WM_APP+1:DestroyWindow(hwnd);return 0;
    case WM_CLOSE:commands.fetch_or(Cancel);return 0;
    case WM_DESTROY:PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(hwnd,message,wp,lp);
}
DWORD WINAPI run(void*){
    WNDCLASSW wc{};wc.hInstance=module;wc.lpszClassName=L"ParkRestAnywhereOverlayV04";wc.lpfnWndProc=proc;wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
    if(!RegisterClassW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS){SetEvent(ready_event);return 1;}
    HWND hwnd=CreateWindowExW(WS_EX_NOACTIVATE,wc.lpszClassName,L"Park & Rest Anywhere input",0,0,0,0,0,HWND_MESSAGE,nullptr,module,nullptr);
    if(!hwnd){SetEvent(ready_event);UnregisterClassW(wc.lpszClassName,module);return 2;}
    window=hwnd;keyboard_hook=SetWindowsHookExW(WH_KEYBOARD_LL,hook,module,0);hook_ready=keyboard_hook!=nullptr;
    mouse_hook=SetWindowsHookExW(WH_MOUSE_LL,mouse,module,0);SetEvent(ready_event);
    MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
    if(keyboard_hook)UnhookWindowsHookEx(keyboard_hook);if(mouse_hook)UnhookWindowsHookEx(mouse_hook);
    keyboard_hook=nullptr;mouse_hook=nullptr;hook_ready=false;window=nullptr;UnregisterClassW(wc.lpszClassName,module);return 0;
}
bool start(){
    if(thread_handle)return true;
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(&run),&module))return false;
    ready_event=CreateEventW(nullptr,TRUE,FALSE,nullptr);if(!ready_event)return false;
    thread_handle=CreateThread(nullptr,0,run,nullptr,0,&thread_id);
    if(!thread_handle){CloseHandle(ready_event);ready_event=nullptr;return false;}
    bool ready=WaitForSingleObject(ready_event,5000)==WAIT_OBJECT_0&&window.load()!=nullptr;
    return ready;
}
void stop(){
    if(thread_handle){auto hwnd=window.load();if(hwnd)PostMessageW(hwnd,WM_APP+1,0,0);else PostThreadMessageW(thread_id,WM_QUIT,0,0);WaitForSingleObject(thread_handle,INFINITE);CloseHandle(thread_handle);thread_handle=nullptr;}
    if(ready_event){CloseHandle(ready_event);ready_event=nullptr;}
    current={};commands=0;key_screen=Screen::hidden;displayed=Screen::hidden;
}
}
