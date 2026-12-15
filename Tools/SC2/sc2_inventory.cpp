#include "CascLib/src/CascLib.h"
#include <cstdio>
#include <string>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <vector>
int main(int argc,char**argv){
 CASC_OPEN_STORAGE_ARGS a={};a.Size=sizeof(a);a.szCodeName="s2";a.szRegion="eu"; HANDLE h;
 if(!CascOpenStorageEx("/mnt/avalanche_old/starcraft-pov/assets/casc-cache",&a,true,&h)){fprintf(stderr,"OPEN ERROR %u\n",GetCascError());return 2;}
 if(argc==2){std::ifstream in(argv[1]);std::string s;while(std::getline(in,s)){HANDLE f;if(!CascOpenFile(h,s.c_str(),0,0,&f)){fprintf(stderr,"FILE ERROR %u %s\n",GetCascError(),s.c_str());continue;}ULONGLONG n;CascGetFileSize64(f,&n);if(n>100000000){CascCloseFile(f);continue;}std::vector<char>b(n);DWORD got;if(!CascReadFile(f,b.data(),n,&got)||got!=n){fprintf(stderr,"READ ERROR %u %s\n",GetCascError(),s.c_str());CascCloseFile(f);continue;}CascCloseFile(f);std::replace(s.begin(),s.end(),'\\','/');auto p=std::filesystem::path("/mnt/avalanche_old/starcraft-pov/assets/raw")/s;std::filesystem::create_directories(p.parent_path());std::ofstream o(p,std::ios::binary);o.write(b.data(),b.size());printf("EXTRACTED %llu %s\n",n,s.c_str());}}
 else{CASC_FIND_DATA d;HANDLE f=CascFindFirstFile(h,"*",&d,nullptr);if(f){do{printf("%llu\t%s\n",d.FileSize,d.szFileName);}while(CascFindNextFile(f,&d));CascFindClose(f);}}
 CascCloseStorage(h);
}
