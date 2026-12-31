#include "registry.hpp"
#include <cassert>
#include <iostream>
#include <chrono>
using namespace bridge;
int main(){
 auto b=fs::temp_directory_path()/("vre-"+to_string(chrono::steady_clock::now().time_since_epoch().count()));
 assert(fs::create_directory(b));
 auto d=b/"data",v=b/"bin/plugins/ViceLiving",l=b/"bin/scripts/.data";
 fs::create_directories(d);fs::create_directories(v);fs::create_directories(l);
 assert(vicere::scan(b).find("\"hs\":\"absent\"")!=string::npos);
 ofstream(l/"tc_estates.json")<<R"({"estate_v1":"v2;H,13;R,site_13,-9,10000"})";
 ofstream(v/"homes.txt")<<"a|home|A|A|B|-1001|1070|6|0|0|0|0|1|50|999|house\nb|home|B|A|B|99|99|99|0|0|0|0|1|50|999|house\n";
 ofstream(v/"homes.ini")<<"own.a=1\nrent.a=1\nown.b=1\n";
 ofstream(d/"homestead-owned.tsv")<<"# homestead owned 1: time, key, price, name\n123\t4c4e5260\t18000\tA\n";
 auto ledger=d/"homestead-ledger.tsv";
 {ofstream o(ledger);o<<"# homestead ledger 2: time, save set, key, item, price, paying inventory, event, transaction\n";
 for(auto e:{"asked to pay","paid","added"})o<<"123\t"<<string(reinterpret_cast<const char*>(d.u8string().c_str()))<<"\t4c4e5260\t00000000\t18000\tffffffffc0000002\t"<<e<<"\t\n";}
 vicere::Claims claims;
 auto s=vicere::scan(b,&claims);
 assert(claims.ll=="\"v2;13,-9,10000\"");
 assert(claims.hs.find("4c4e5260,-1073741822,18000,123")!=string::npos);
 assert(claims.vl.find("4c4e5260,1,A")!=string::npos);
 assert(s.find("\"llSite\":13,")!=string::npos);
 cout<<vicere::portfolio(s,claims)<<"\n";
 assert(s.find(R"("ownedBy":["ll","hs","vl"],"viceLivingRented":true)")!=string::npos);
 assert(s.find("vl-62")!=string::npos);
 assert(s.find(R"("providerCount":3,"overlap":true)")!=string::npos);
 assert(s.find(R"("counts":{"owned":2,"overlaps":1,"rentedViaVL":1})")!=string::npos);

 ofstream(ledger)<<"broken";
 ofstream(v/"homes.ini")<<"own.a=0\n";
 s=vicere::scan(b,&claims);
 assert(claims.hs=="\"offline\"");
 assert(s.find("\"hs\":\"invalid\"")!=string::npos&&s.find(R"("ownedBy":["ll"])")!=string::npos);
 ofstream(l/"tc_estates.json")<<R"({"estate_v1":"v2"})";
 assert(vicere::scan(b).find(R"("ownedBy":["ll"])")==string::npos);
 ofstream(l/"tc_estates.json")<<R"({"estate_v1":"v2;H,13;R,site_13,-1,10000"})";
 assert(vicere::scan(b).find(R"("ll":"invalid")")!=string::npos);
 fs::remove_all(b);
}
