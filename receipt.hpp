#pragma once
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
// Only forward residence receipt rows from an unescaped RC6 ledger.
static bool snapshot(char* json,char* output){
    char* s=strstr(json,"\"estate_v1\"");
    if(!s || strstr(s+11,"\"estate_v1\""))return false;
    s+=11;s+=strspn(s," \r\n\t");if(*s!=':')return false;
    ++s;s+=strspn(s," \r\n\t");
    if(strncmp(s,"\"v2",3)||(s[3]!=';'&&s[3]!='"'))return false;
    auto end=strchr(s+3,'"');if(!end)return false;
    *end=0;
    bool home[26]={},receipt[26]={};
    strcpy(output,"\"v2");
    for(char* cursor=s+3;cursor && *cursor;){
        char* row=cursor;
        cursor=strchr(row,';');
        if(cursor)*cursor++=0;
        if(!*row)continue;
        bool h=!strncmp(row,"H,",2),r=!strncmp(row,"R,site_",7);
        if(!h&&!r)continue;
        char* next=nullptr;
        long id=strtol(row+(h?2:7),&next,10);
        if(id<13||id>25)continue;
        if(*next && *next!=',')return false;
        if(h){if(home[id])return false;home[id]=true;continue;}
        if(!home[id]||receipt[id]||strlen(row)>48||strspn(row+7,"0123456789,-")!=strlen(row+7))return false;
        receipt[id]=true;strcat(output,";");strcat(output,row+7);
    }
    strcat(output,"\"");return true;
}
