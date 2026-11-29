#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <string>
#include <algorithm>
#include <cstdio>
#include "overlay.hpp"
bool save(const wchar_t* path){
    BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=800;info.bmiHeader.biHeight=-680;
    info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
    void* pixels=nullptr;HDC dc=CreateCompatibleDC(nullptr);auto bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,nullptr,0);auto old=SelectObject(dc,bitmap);
    ui::paint(dc);GdiFlush();FILE* file=_wfopen(path,L"wb");bool ok=file!=nullptr;
    if(file){BITMAPFILEHEADER header{};header.bfType=0x4d42;header.bfOffBits=sizeof(header)+sizeof(info.bmiHeader);header.bfSize=header.bfOffBits+800*680*4;
        fwrite(&header,sizeof(header),1,file);fwrite(&info.bmiHeader,sizeof(info.bmiHeader),1,file);fwrite(pixels,800*680*4,1,file);fclose(file);}
    SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);return ok;
}
int main(){
    i18n::russian=true;
    ui::Model m;m.screen=ui::Screen::menu;m.now=29*1440+59;m.baseline=360;
    m.job.active=m.job.deadline_valid=m.job.route_valid=true;m.job.deadline=30*1440+6*60+45;m.job.route_seconds=(19*60+13)*60;m.job.distance_m=1412000;
    m.job.cargo=L"Промышленное оборудование";m.job.source=L"Гамбург";m.job.destination=L"Берлин";ui::publish(m);ui::select(360);
    if(!save(L"menu-preview.bmp"))return 1;
    ui::select(1440);if(!save(L"late-preview.bmp"))return 1;
    m.screen=ui::Screen::sleeping;m.progress=0.42;m.elapsed=151;m.total=360;m.now+=151;m.status=L"Esc — отменить. Время применится после завершения отсчёта.";
    ui::publish(m);if(!save(L"sleep-preview.bmp"))return 1;
    m.screen=ui::Screen::done;m.now=29*1440+59+360;m.total=360;ui::publish(m);if(!save(L"done-ru-preview.bmp"))return 1;
    i18n::russian=false;m.screen=ui::Screen::menu;m.job.cargo=L"Industrial equipment";m.job.source=L"Hamburg";m.job.destination=L"Berlin";
    m.now=29*1440+59;m.status.clear();ui::publish(m);ui::select(360);if(!save(L"menu-en-preview.bmp"))return 1;
    m.screen=ui::Screen::sleeping;m.now+=151;m.status=L"Esc to cancel. Game time changes after the countdown finishes.";ui::publish(m);
    if(!save(L"sleep-en-preview.bmp"))return 1;
    m.screen=ui::Screen::done;m.now=29*1440+59+360;ui::publish(m);if(!save(L"done-en-preview.bmp"))return 1;
    puts("Rendered menu, late-delivery warning and sleep countdown previews.");
}
