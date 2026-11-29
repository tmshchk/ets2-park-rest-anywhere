#pragma once
#include <atomic>
#include <string>
namespace i18n {
inline std::atomic<bool> russian{false};
inline bool is_russian(std::string code){
    for(char& c:code)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
    return code=="ru"||code.rfind("ru_",0)==0||code.rfind("ru-",0)==0;
}
inline const wchar_t* tr(const wchar_t* ru,const wchar_t* en){return russian.load()?ru:en;}
}
