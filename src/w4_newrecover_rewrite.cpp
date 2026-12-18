#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <io.h>
#include "kvdb/file_handle.h"

std::string wal_path_;
std::unordered_map<std::string, std::string> map_;
int applied = 0;


void Recover(){
    kvdb::FileHandle fd(wal_path_.c_str(),"rb+");
    if(!fd.valid())return;
    FILE* fp=fd.get();
    char buf[512];
    long good=0;
    std::string line;
   while(std::fgets(buf,512,fp)!= nullptr){
       line+=buf;
       if(line.empty()||line.back()!='\n'){
           if(std::feof(fp)){
               _chsize_s(_fileno(fp), good);
               break;
           }
           continue;
       }
       good+=line.size();
       line.pop_back();
       if(!line.empty()&&line.back()=='\r'){
           line.pop_back();
       }
       char* op=std::strtok(&line[0],"\t");
       char* key=std::strtok(nullptr,"\t");
       char* val=std::strtok(nullptr,"\t");
       if(op!= nullptr&&key!= nullptr){
           applied++;
           if(op[0]=='P'){
               map_[key]=val ?val:"";
           }else if(op[0]=='D'){
               map_.erase(key);
           }
       }
       line.clear();

   }



}
int main(int argc, char* argv[]) {
    wal_path_ = argc > 1 ? argv[1] : "data/crash.wal";
    Recover();
    std::printf("records applied = %d / map size = %zu\n", applied, map_.size());
    for (const auto& kv : map_)
        std::printf("  %s=[%s]\n", kv.first.c_str(), kv.second.c_str());
    return 0;
}
