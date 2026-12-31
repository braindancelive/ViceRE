#pragma once
#include "bridge_io.hpp"
#include "homestead.hpp"
#include "receipt.hpp"
namespace vicere {
using namespace bridge;
inline string quote(const string& s){
 string out="\"";
 for(unsigned char c:s){
  if(c=='\\'||c=='"')out+='\\';
  if(c>=32 && c<127)out+=c;
  else if(c>=127)out+='?';
 }
 return out+"\"";
}
inline string hexId(const string& id){
 string out="vl-";
 for(unsigned char c:id){out+="0123456789abcdef"[c>>4];out+="0123456789abcdef"[c&15];}
 return out;
}
struct Claims { string ll="\"v2\"",hs="\"hs1\"",vl="\"absent\""; };
struct Record {
 int site=0;
 string name;
 bool ll=false,hs=false,vl=false,rented=false;
};
inline string scan(const fs::path& base,Claims* claims=nullptr){
 Claims dataOut;
 auto bin=base/"bin",data=base/"data";
 auto ll=bin/"scripts"/".data"/"tc_estates.json";
 auto deeds=data/"homestead-owned.tsv",ledger=data/"homestead-ledger.tsv";
 map<string,Record> db;
 for(const auto& site:sites){db[site.key].name=site.label;db[site.key].site=site.ll;}
 string ls="absent",hsState="absent",vs="absent";
 try{
  if(fs::exists(ll)){
   ls="invalid";
   string json,again;char result[1024]={};
   if(read(ll,json)&&json.size()<=65536&&json.find('\0')==string::npos&&read(ll,again)&&again==json&&snapshot(json.data(),result)){
    istringstream rows(result);string row;getline(rows,row,';');
    set<int> verified;
    while(getline(rows,row,';')){
     if(!row.empty()&&row.back()=='"')row.pop_back();
     istringstream fields(row);string id,payer,price;
     if(!getline(fields,id,',')||!getline(fields,payer,',')||!getline(fields,price,',')
        ||!hs::digits(id)||!hs::digits(price)||!hs::digits(payer.substr(payer.starts_with("-")?1:0))
        ||!fields.eof()||stoll(payer)==0||stoll(payer)==-1||stoll(payer)<-2147483648LL
        ||stoll(payer)>2147483647LL||stoll(price)==0||stoll(price)>10000000)throw 1;
     verified.insert(stoi(id));
    }
    for(auto& site:sites)if(site.ll&&verified.count(site.ll))db[site.key].ll=true;
    dataOut.ll=result;ls="ok";
   }
  }
 }catch(...){ls="invalid";}
 try{
  if(fs::exists(deeds)||fs::exists(ledger)){
   hsState="invalid";
   string a,b,c,d,parsed;
   auto u=data.u8string();
   string root(reinterpret_cast<const char*>(u.data()),u.size());
   if(read(deeds,a)&&read(ledger,b)&&read(deeds,c)&&read(ledger,d)&&a==c&&b==d&&hs::parse(a,b,root,parsed)){
    istringstream rows(parsed);string row;getline(rows,row,';');
    while(getline(rows,row,';')){
     string key=row.substr(0,8);auto& home=db[key];home.hs=true;
     if(home.name.empty())home.name="Homestead "+key;
    }
    dataOut.hs=parsed;hsState="ok";
   }
  }
 }catch(...){hsState="invalid";}
 try{
  vector<Home> homes;bool installed=false;
  if(!living(bin,homes,installed))vs="invalid";
  else if(installed){
   for(auto& h:homes){
    auto& home=db[h.key.empty()?hexId(h.id):h.key];
    if(home.name.empty())home.name=h.label;
    home.vl=true;home.rented=h.rented;
   }
   dataOut.vl=payload(homes);vs="ok";
  }
 }catch(...){vs="invalid";}
 if(claims){
  if(ls=="invalid")dataOut.ll="\"offline\"";
  if(hsState=="invalid")dataOut.hs="\"offline\"";
  if(vs=="invalid")dataOut.vl="\"offline\"";
  *claims=dataOut;
 }
 string out="{\"schema\":1,\"sources\":{\"ll\":"+quote(ls)+",\"hs\":"+quote(hsState)+",\"vl\":"+quote(vs)+"},\"properties\":[";
 bool first=true;
 int owned=0,overlaps=0,rented=0;
 for(auto& [key,h]:db){
  int count=int(h.ll)+int(h.hs)+int(h.vl);
  owned+=count>0;overlaps+=count>1;rented+=h.rented;
  if(!first)out+=",";
  first=false;
  out+="{\"id\":"+quote(key)+",\"name\":"+quote(h.name)+",\"ownedBy\":[";
  string list;
  for(auto tag:{h.ll?"ll":"",h.hs?"hs":"",h.vl?"vl":""})if(*tag){
   if(!list.empty())list+=",";
   list+=quote(tag);
  }
  out+=list+"],\"viceLivingRented\":"+(h.vl?(h.rented?"true":"false"):"null");
  out+=",\"llSite\":"+to_string(h.site);
  out+=",\"providerCount\":"+to_string(count)+",\"overlap\":"+(count>1?"true":"false")+"}";
 }
 return out+"],\"counts\":{\"owned\":"+to_string(owned)+",\"overlaps\":"+to_string(overlaps)+",\"rentedViaVL\":"+to_string(rented)+"}}";
}
inline string portfolio(const string& registry,const Claims& c){
 return "{\"registry\":"+registry+",\"ll\":"+c.ll+",\"hs\":"+c.hs+",\"vl\":"+c.vl+"}";
}
}
