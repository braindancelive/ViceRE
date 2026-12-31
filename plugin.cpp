#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "vise.h"
#include "registry.hpp"
#include <thread>
#include <mutex>
#include <condition_variable>

namespace {
std::mutex guard;
std::condition_variable wake;
bool stopping=false;
std::string latest,claims;
std::vector<std::string> pending;
ULONGLONG sampled=0;
std::thread* worker=nullptr;
vise_handle_t tick{};
const vise_host_api_v1* api=nullptr;
ULONGLONG next=0;
void run(std::filesystem::path base){
 using namespace std;
 string previous;
 unsigned sequence=0;
 while(true){
  try{
   vicere::Claims records;
   string brief;
   vector<string> pages;
   string value=vicere::scan(base,&records,&brief,&pages);
   ++sequence;
   for(size_t i=0;i<pages.size();++i){
    pages[i]=R"({"sequence":)"+to_string(sequence)+R"(,"part":)"+to_string(i+1)+R"(,"total":)"+to_string(pages.size())+R"(,"rows":[)"+pages[i]+"]}";
   }
   string bundle=vicere::portfolio(brief,records);
   
   {lock_guard lock(guard);sampled=GetTickCount64();
    claims=bundle.size()<=VISE_EVENT_MAX_PAYLOAD_BYTES?bundle:R"({"error":"too_large"})";
    pending.swap(pages);
    latest=brief.size()<=VISE_EVENT_MAX_PAYLOAD_BYTES?brief:R"({"schema":1,"error":"too_large"})";}
   if(value!=previous){
    auto target=base/"data"/"vicere-properties.json";
    auto tmp=target;tmp+=L".tmp";
    HANDLE file=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file!=INVALID_HANDLE_VALUE){
     DWORD n=0;
     bool ok=WriteFile(file,value.data(),(DWORD)value.size(),&n,nullptr)&&n==value.size()&&FlushFileBuffers(file);
     CloseHandle(file);
     if(ok&&MoveFileExW(tmp.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))previous=value;
     else DeleteFileW(tmp.c_str());
    }
   }
  }catch(...){lock_guard lock(guard);latest.clear();claims.clear();pending.clear();}
  unique_lock lock(guard);
  if(wake.wait_for(lock,chrono::milliseconds(900),[]{return stopping;}))return;
 }
}
void VISE_CALL update(void*,double){
 auto now=GetTickCount64();if(now<next)return;next=now+200;
 try{
  std::string copy,bundle;
  std::vector<std::string> pages;
  {std::lock_guard lock(guard);if(!sampled||sampled>now||now-sampled>1500)return;pages.swap(pending);copy.swap(latest);bundle.swap(claims);sampled=0;}
  constexpr char event[]="vicere.properties.v1";
  constexpr char channel[]="vicere.portfolio.v1";
  if(!bundle.empty())api->emit_event(api->ctx,{channel,sizeof(channel)-1},{bundle.data(),(uint32_t)bundle.size()},0);
  constexpr char cat[]="vicere.catalog.v1";
  if(pages.size()<=32)for(auto& page:pages)if(page.size()<=VISE_EVENT_MAX_PAYLOAD_BYTES)
   api->emit_event(api->ctx,{cat,sizeof(cat)-1},{page.data(),(uint32_t)page.size()},0);
  if(!copy.empty())api->emit_event(api->ctx,{event,sizeof(event)-1},{copy.data(),(uint32_t)copy.size()},0);
 }catch(...){}
}
}
VISE_PLUGIN_ENTRY(const vise_host_api_v1* h,vise_plugin_info_v1* info){
 if(!h||!info||h->abi_major!=VISE_ABI_MAJOR||h->size<offsetof(vise_host_api_v1,emit_event)+sizeof(h->emit_event)||!h->emit_event||!h->register_tick||!h->unregister_tick||worker)return VISE_ERR_NOT_SUPPORTED;
 wchar_t exe[MAX_PATH];auto n=GetModuleFileNameW(nullptr,exe,MAX_PATH);
 if(!n||n>=MAX_PATH)return VISE_ERR_NOT_SUPPORTED;
 *info={sizeof(*info),VISE_ABI_MAJOR,VISE_ABI_MINOR,{"ViceRE",6},{"0.3.0",5},{"braindancelive",14}};
 auto status=h->register_tick(h->ctx,update,nullptr,&tick);
 if(status!=VISE_OK)return status;
 try{
  auto bin=std::filesystem::path(exe).parent_path();
  if(_wcsicmp(bin.filename().c_str(),L"bin"))throw 1;
  api=h;stopping=false;next=0;
  worker=new std::thread(run,bin.parent_path());
  return VISE_OK;
 }catch(...){h->unregister_tick(h->ctx,tick);tick={};api=nullptr;return VISE_ERR_NOT_SUPPORTED;}
}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* h){
 if(tick.id)h->unregister_tick(h->ctx,tick);
 {std::lock_guard lock(guard);stopping=true;}
 wake.notify_all();
 if(worker){worker->join();delete worker;worker=nullptr;}
 pending.clear();claims.clear();sampled=0;latest.clear();tick={};api=nullptr;
}
