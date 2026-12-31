#pragma once
#include "bridge.hpp"
#include <filesystem>
#include <fstream>
namespace bridge {
namespace fs=std::filesystem;
inline bool read(const fs::path& p,string& s){
 auto n=fs::file_size(p);if(n>4194304)return false;
 ifstream in(p,ios::binary);s.resize(n);
 return in.read(s.data(),n)&&in.peek()==EOF;
}
inline bool living(fs::path bin,vector<Home>& out,bool& installed,vector<Home>* catalog=nullptr){
 fs::path base;
 for(auto d:{bin/"plugins"/"ViceLiving",bin/"mods"/"ViceLiving",bin.parent_path()/"mods"/"ViceLiving"}){
  if(!fs::exists(d/"homes.txt"))continue;
  if(!base.empty())return false;
  base=d;
 }
 installed=!base.empty();
 if(!installed)return true;
 string marker,after,data,ini;
 auto active=base/"worlds"/"active.txt";
 if(fs::exists(active)&&!read(active,marker))return false;
 auto id=trim(marker);
 if(!world(id))return false;
 auto save=(id.empty()?base:base/"worlds"/id)/"homes.ini";
 bool saved=fs::exists(save);
 installed=saved;
 if(!saved&&!catalog)return true;
 ini="# no save\n";
 if((saved&&!read(save,ini))||!read(base/"homes.txt",data))return false;
 string again;
 if(!read(base/"homes.txt",again)||again!=data)return false;
 auto aliases=bin.parent_path()/"data"/"vicere-aliases.tsv";
 vector<Home> listings,owned;
 if(!parse(data,ini,owned,&listings))return false;
 if(fs::exists(aliases)){
  string rules;
  if(!read(aliases,rules)||!read(aliases,again)||rules!=again||rules.size()>8192)return false;
  set<string> used;
  map<string,string> links;
  for(auto& h:listings)if(!h.key.empty())used.insert(h.key);
  istringstream lines(rules);string line;
  while(getline(lines,line)){
   line=trim(line);
   if(line.empty()||line[0]=='#')continue;
   auto tab=line.find('\t');
   if(tab==string::npos)return false;
   auto key=line.substr(0,tab),vl=line.substr(tab+1);
   if(!used.insert(key).second||!links.emplace(vl,key).second)return false;
   bool found=false;
   for(auto& h:listings)if(h.id==vl&&h.key.empty()){
    for(const auto& site:sites)if(site.key==key&&hypot(h.x-site.x,h.y-site.y)<15&&abs(h.z-site.z)<=5){
     h.key=key;found=true;
    }
   }
   if(!found)return false;
  }
  for(auto& h:owned)if(links.count(h.id))h.key=links.at(h.id);
 }
 if(fs::exists(active)&&!read(active,after))return false;
 if(marker!=after||saved!=fs::exists(save)||(saved&&(!read(save,again)||again!=ini)))return false;
 out.swap(owned);
 if(catalog)catalog->swap(listings);
 return true;
}
}
