#pragma once
#include <string>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include "i18n.hpp"
namespace planning {
struct Delivery {
    bool active=false,deadline_valid=false,route_valid=false;
    unsigned deadline=0;
    float route_seconds=0,distance_m=0;
    std::wstring cargo,source,destination,company,market;
};
struct Estimate {bool valid=false;int64_t arrival=0,slack=0;unsigned drive_minutes=0;};
inline Estimate estimate(unsigned now,unsigned sleep,const Delivery& job){
    Estimate e;
    if(!job.active||!job.deadline_valid||!job.route_valid||!std::isfinite(job.route_seconds)||job.route_seconds<0)return e;
    e.valid=true;e.drive_minutes=unsigned(std::ceil(job.route_seconds/60.0));
    e.arrival=int64_t(now)+sleep+e.drive_minutes;e.slack=int64_t(job.deadline)-e.arrival;return e;
}
inline std::wstring duration(int64_t minutes){
    minutes=std::max<int64_t>(0,minutes);
    return std::to_wstring(minutes/60)+i18n::tr(L" ч ",L" h ")+(minutes%60<10?L"0":L"")+std::to_wstring(minutes%60)+i18n::tr(L" мин",L" min");
}
inline std::wstring time_of_day(int64_t minutes){
    minutes=std::max<int64_t>(0,minutes);
    return std::wstring(minutes/60%24<10?L"0":L"")+
        std::to_wstring(minutes/60%24)+L":"+(minutes%60<10?L"0":L"")+std::to_wstring(minutes%60);
}
inline std::wstring relative_time(int64_t target,int64_t now,int offset=0){
    target=std::max<int64_t>(0,target+offset);now=std::max<int64_t>(0,now+offset);
    int64_t days=target/1440-now/1440;std::wstring prefix;
    if(days==0)prefix=i18n::tr(L"Сегодня в ",L"Today at ");
    else if(days==1)prefix=i18n::tr(L"Завтра в ",L"Tomorrow at ");
    else if(days==2)prefix=i18n::tr(L"Послезавтра в ",L"The day after tomorrow at ");
    else if(days>2){
        if(i18n::russian){auto n=days%100;auto d=days%10;const wchar_t* suffix=(n>=11&&n<=14)?L" дней, в ":d==1?L" день, в ":d>=2&&d<=4?L" дня, в ":L" дней, в ";prefix=L"Через "+std::to_wstring(days)+suffix;}
        else prefix=L"In "+std::to_wstring(days)+L" days, at ";
    }else prefix=i18n::tr(L"Уже прошло · ",L"Past · ");
    return prefix+time_of_day(target);
}
inline std::wstring weekday_time(int64_t now,int offset=0){
    now=std::max<int64_t>(0,now+offset);
    const wchar_t* ru[]={L"понедельник",L"вторник",L"среда",L"четверг",L"пятница",L"суббота",L"воскресенье"};
    const wchar_t* en[]={L"Monday",L"Tuesday",L"Wednesday",L"Thursday",L"Friday",L"Saturday",L"Sunday"};
    return std::wstring(i18n::russian?ru[now/1440%7]:en[now/1440%7])+L", "+time_of_day(now);
}
inline std::wstring clock(int64_t minutes){return weekday_time(minutes);}
inline std::wstring rested_duration(unsigned minutes){
    if(minutes%60)return duration(minutes);
    unsigned hours=minutes/60;
    if(!i18n::russian)return std::to_wstring(hours)+(hours==1?L" hour":L" hours");
    unsigned n=hours%100,d=hours%10;
    return std::to_wstring(hours)+((n>=11&&n<=14)?L" часов":d==1?L" час":d>=2&&d<=4?L" часа":L" часов");
}
inline double accelerated_progress(double linear){return std::pow(std::clamp(linear,0.0,1.0),2.4);}
inline unsigned fatigue_after(unsigned used,unsigned drive,unsigned baseline,unsigned sleep){
    if(!baseline)return used;
    used=std::min(used,drive);
    unsigned relief=unsigned(double(sleep)*drive/baseline);
    return sleep>=baseline||relief>=used||sleep>=used?0:used-relief;
}
}
