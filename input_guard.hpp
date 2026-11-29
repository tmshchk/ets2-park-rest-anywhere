#pragma once
namespace input_guard {
HWND owner=nullptr;WNDPROC previous=nullptr;
bool blocks(UINT message){
    return message==WM_INPUT||(message>=WM_MOUSEFIRST&&message<=WM_MOUSELAST)
        ||message==WM_KEYDOWN||message==WM_KEYUP||message==WM_CHAR;
}
LRESULT CALLBACK procedure(HWND hwnd,UINT message,WPARAM wp,LPARAM lp){
    if(ui::key_screen!=ui::Screen::hidden&&blocks(message)){
        if(message==WM_INPUT)return DefWindowProcW(hwnd,message,wp,lp);
        return 0;
    }
    return previous?CallWindowProcW(previous,hwnd,message,wp,lp):DefWindowProcW(hwnd,message,wp,lp);
}
bool attach(HWND hwnd){
    if(!hwnd||!IsWindow(hwnd))return false;
    if(owner==hwnd&&previous)return true;
    auto before=reinterpret_cast<WNDPROC>(GetWindowLongPtrW(hwnd,GWLP_WNDPROC));
    if(!before||before==procedure)return false;
    SetLastError(0);auto result=SetWindowLongPtrW(hwnd,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(procedure));
    if(!result&&GetLastError())return false;
    owner=hwnd;previous=reinterpret_cast<WNDPROC>(result);return true;
}
void detach(){
    if(owner&&IsWindow(owner)&&reinterpret_cast<WNDPROC>(GetWindowLongPtrW(owner,GWLP_WNDPROC))==procedure){
        SetWindowLongPtrW(owner,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(previous));owner=nullptr;previous=nullptr;
    }
}
}
