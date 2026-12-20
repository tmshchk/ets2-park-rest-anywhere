#pragma once
#include <bcrypt.h>
#include <array>
#include <vector>
#include <string>

// Independently derived from the supported Steam Windows x64 executables.
// Each exact executable hash selects a complete address profile.
namespace native {
struct Profile {
    const char* game_id;
    const char* version;
    const char* sha256;
    uintptr_t economy_slot,session_slot,skip_rva,pause_owner_slot,pause_rva,world_slot,lang_object,remaining_rva;
};
constexpr Profile profiles[]{
    {"eut2","1.62.3.3","055ec5343d53bd427de54b06eca74937f0d348dbb0c5d71862edddcf45e2db66",
        0x30aa900,0x3715040,0x4a6f50,0x3714ff0,0x3fc2f0,0x3714fb0,0x2db61e0,0x4af950},
    {"eut2","1.62.3.2","6690f7adee3eb1701c798dca812f180b6737b83b43f4d2e48722c42f64979812",
        0x30aa8c0,0x3714fe0,0x4a6f10,0x3714f90,0x3fc2b0,0x3714f50,0x2db61e0,0x4af910},
    {"eut2","1.62.4.2","a94f930a4321ec4f1e984e4550b72667af50e8ae0a0cb9057c22dfa69755c485",
        0x30acaa0,0x37171f8,0x4a7160,0x37171a8,0x3fc500,0x3717168,0x2db81e0,0x4afb60},
    {"ats","1.62.3.2","5b464cd13bfe4a1602de1bb9fdad8ef23f2b7a371ae48e9bfcb3634f326291c0",
        0x30b3800,0x371df50,0x4a7e90,0x371df00,0x3fd1c0,0x371dec0,0x2dbef40,0x4b0890}
};
const Profile* profile=nullptr;
const Profile* profile_for_hash(const char* hash){
    if(!hash)return nullptr;
    for(const auto& candidate:profiles)if(!strcmp(hash,candidate.sha256))return &candidate;
    return nullptr;
}
uintptr_t image=0;
bool verified=false;
const char* supported_version(){return profile&&verified?profile->version:"unsupported";}

template<class T> bool read(uintptr_t address,T& value);
std::string language(){
    if(!verified||!profile)return "en";
    const uintptr_t lang_object=profile->lang_object;
    std::array<char,8> name{};
    if(!read(image+lang_object+8,name)||strcmp(name.data(),"g_lang"))return "en";
    uintptr_t object=image+lang_object,head=0;
    if(!read(image+lang_object+0x120,head))return "en";
    for(unsigned n=0;head&&n<16;++n){object=head;if(!read(object+0x120,head))return "en";}
    if(head)return "en";
    unsigned char use_default=0;std::array<char,101> value{};
    if(!read(object+0xa1,use_default)||!read(object+(use_default?0x28:0xb1),value))return "en";
    value.back()='\0';std::string code=value.data();
    if(code.empty()||code.size()>16)return "en";
    for(char c:code)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_'||c=='-'))return "en";
    return code;
}
struct Context {uintptr_t economy=0,player=0,limits=0;unsigned time=0,used=0,drive=0,rest=0;};
template<class T> bool read(uintptr_t address,T& value){
    SIZE_T bytes=0;return address&&ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(address),&value,sizeof(value),&bytes)&&bytes==sizeof(value);
}
template<class T> bool write(uintptr_t address,const T& value){
    SIZE_T bytes=0;return address&&WriteProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(address),&value,sizeof(value),&bytes)&&bytes==sizeof(value);
}
struct PauseLease {uintptr_t game=0;unsigned before=0;bool active=false;} pause_lease;
#ifdef PARK_REST_ANYWHERE_TEST
inline bool (*test_pause_call)(uintptr_t,bool)=nullptr;
#endif
bool change_pause(uintptr_t game,bool add){
#ifdef PARK_REST_ANYWHERE_TEST
    if(test_pause_call)return test_pause_call(game,add);
#endif
    const std::array<unsigned char,11> expected{0x40,0x57,0x48,0x83,0xec,0x20,0x8b,0x81,0xc0,0x0a,0x00};
    std::array<unsigned char,11> actual{};
    if(!verified||!profile||!read(image+profile->pause_rva,actual)||actual!=expected)return false;
    using Pause=void(*)(void*,bool);
    reinterpret_cast<Pause>(image+profile->pause_rva)(reinterpret_cast<void*>(game),add);return true;
}
bool acquire_pause(){
    if(pause_lease.active)return true;
    uintptr_t game=0;unsigned count=0;
    if(!verified||!profile||!read(image+profile->pause_owner_slot,game)||!read(game+0xac0,count)||count>1000)return false;
    if(!change_pause(game,true))return false;
    pause_lease={game,count,true};unsigned after=0;
    return read(game+0xac0,after)&&after==count+1;
}
void release_pause(){
    if(!pause_lease.active||!profile)return;
    uintptr_t game=0;unsigned count=0;
    if(read(image+profile->pause_owner_slot,game)&&game==pause_lease.game&&read(game+0xac0,count)&&count>0&&count<=1001)
        change_pause(game,false);
    pause_lease={};
}
bool owns_pause(){
    uintptr_t game=0;unsigned count=0;
    return profile&&pause_lease.active&&read(image+profile->pause_owner_slot,game)&&game==pause_lease.game&&read(game+0xac0,count)&&count>0;
}
int clock_offset(unsigned raw){
    if(!verified||!profile)return 0;
    uintptr_t game=0,clock=0,vtable=0,method=0;
    if(!read(image+profile->world_slot,game)||!read(game+0x2b30,clock)||!read(clock,vtable)||!read(vtable+0xd0,method))return 0;
    if(method<image||method>=image+0x2000000)return 0;
    MEMORY_BASIC_INFORMATION memory{};
    if(!VirtualQuery(reinterpret_cast<void*>(method),&memory,sizeof(memory))||!(memory.Protect&(PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE)))return 0;
    using Time=unsigned(*)(void*);
    unsigned local=reinterpret_cast<Time>(method)(reinterpret_cast<void*>(clock));
    int64_t difference=int64_t(local)-raw;
    return difference>=-1440&&difference<=1440?int(difference):0;
}
bool validate_image(const Profile& candidate){
    const std::array<unsigned char,13> skip{0x85,0xd2,0x0f,0x84,0x04,0x04,0x00,0x00,0x55,0x56,0x57,0x41,0x56};
    const std::array<unsigned char,11> pause{0x40,0x57,0x48,0x83,0xec,0x20,0x8b,0x81,0xc0,0x0a,0x00};
    const std::array<unsigned char,23> remaining{0x48,0x8b,0x41,0x18,0x48,0x8b,0x91,0x70,0x01,0x00,0x00,0x8b,0x8a,0xc0,0x00,0x00,0x00,0x2b,0x48,0x50,0x8b,0xc1,0xc3};
    std::array<unsigned char,skip.size()> actual_skip{};
    std::array<unsigned char,pause.size()> actual_pause{};
    std::array<unsigned char,remaining.size()> actual_remaining{};
    return read(image+candidate.skip_rva,actual_skip)&&actual_skip==skip
        &&read(image+candidate.pause_rva,actual_pause)&&actual_pause==pause
        &&read(image+candidate.remaining_rva,actual_remaining)&&actual_remaining==remaining;
}
bool file_digest(const wchar_t* path,char (&text)[65]){
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,0,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    BCRYPT_ALG_HANDLE algorithm=nullptr;BCRYPT_HASH_HANDLE hash=nullptr;
    std::array<unsigned char,32> digest{};std::array<unsigned char,65536> buffer{};
    bool ok=BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,nullptr,0)>=0;
    if(ok)ok=BCryptCreateHash(algorithm,&hash,nullptr,0,nullptr,0,0)>=0;
    DWORD bytes=0;
    while(ok){if(!ReadFile(file,buffer.data(),DWORD(buffer.size()),&bytes,nullptr)){ok=false;break;}
        if(!bytes)break;ok=BCryptHashData(hash,buffer.data(),bytes,0)>=0;}
    if(ok)ok=BCryptFinishHash(hash,digest.data(),DWORD(digest.size()),0)>=0;
    if(hash)BCryptDestroyHash(hash);if(algorithm)BCryptCloseAlgorithmProvider(algorithm,0);CloseHandle(file);
    for(unsigned i=0;i<32;++i)snprintf(text+i*2,3,"%02x",digest[i]);
    return ok;
}
bool verify_executable(const char* game_id){
    image=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));verified=false;profile=nullptr;
    wchar_t path[32768];DWORD n=GetModuleFileNameW(nullptr,path,32768);
    if(!n||n>=32768)return false;
    char text[65]{};
    bool ok=file_digest(path,text);
    const Profile* candidate=ok?profile_for_hash(text):nullptr;
    if(candidate&&!strcmp(candidate->game_id,game_id)&&validate_image(*candidate)){profile=candidate;verified=true;}
    return verified;
}
bool inspect(Context& c){
    if(!verified||!profile)return false;
    uintptr_t session=0;
    if(!read(image+profile->session_slot,session))return false;
    if(session){ // Reject active/unknown network contexts conservatively.
        unsigned char type=0;
        if(!read(session+0xb,type)||type==8||type==9)return false;
    }
    unsigned flags=0;
    if(!read(image+profile->economy_slot,c.economy)||!read(c.economy+8,flags)||!(flags&0x80000000))return false;
    if(!read(c.economy+0x18,c.player)||!read(c.economy+0x170,c.limits)||!c.player||!c.limits)return false;
    if(!read(c.economy+0x19c,c.time))return false;
    if(!read(c.player+0x50,c.used)||!read(c.limits+0xc0,c.drive)||!read(c.limits+0xc4,c.rest))return false;
    if(!c.drive||c.drive>4320||!c.rest||c.rest>1440||c.used>100000)return false;
    return true;
}
bool context(Context& c,unsigned telemetry_time,int remaining){
    return inspect(c)&&c.time==telemetry_time&&int(c.drive)-int(c.used)==remaining;
}
struct Override {uintptr_t address=0;unsigned original_drive=0,original_rest=0,last_drive=0,last_rest=0;} override;
bool apply(const Context& c,unsigned drive,unsigned rest){
    if(override.address!=c.limits){override={c.limits,c.drive,c.rest,c.drive,c.rest};}
    if(!write(c.limits+0xc0,drive))return false;
    if(!write(c.limits+0xc4,rest)){write(c.limits+0xc0,c.drive);return false;}
    override.last_drive=drive;override.last_rest=rest;return true;
}
void restore(){
    uintptr_t economy=0,limits=0;unsigned drive=0,rest=0;
    if(profile&&override.address&&read(image+profile->economy_slot,economy)&&read(economy+0x170,limits)&&limits==override.address
        &&read(limits+0xc0,drive)&&read(limits+0xc4,rest)&&drive==override.last_drive&&rest==override.last_rest){
        write(limits+0xc0,override.original_drive);write(limits+0xc4,override.original_rest);
    }override={};
}
void rest(const Context& c,unsigned minutes){
    // Mode 0 is the car-sleep branch in player time-skip processing.
    if(!verified||!profile)return;
    using Skip=void(*)(void*,unsigned,unsigned,bool,bool);
    reinterpret_cast<Skip>(image+profile->skip_rva)(reinterpret_cast<void*>(c.economy),minutes,0,true,false);
}
}

