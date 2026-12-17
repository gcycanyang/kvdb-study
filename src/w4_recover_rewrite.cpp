
#include <cstdio>
#include <string>
#include <unordered_map>
#include <cstring>

// 你要写的函数：从 path 逐行读 WAL，重放进 m。
// 返回值：实际处理了几条记录（P 和 D 都算，跳过的不算）
size_t Recover(const char* path, std::unordered_map<std::string, std::string>& m){
    FILE* fp= fopen(path,"rb");
    if(fp== nullptr){
        return 0;
    }
    char buf[512];
    int count=0;
    while(std::fgets(buf,512,fp)!= nullptr){
        buf[std::strcspn(buf,"\r\n")]='\0';
        char* op=std::strtok(buf,"\t");
        char* key=std::strtok(nullptr,"\t");
        char* val=std::strtok(nullptr,"\t");
        if(op == nullptr||key== nullptr){
            continue;
        }
        if(op[0]=='P'){
            m[key]=val ?val:"";
            count++;
        }else if(op[0]=='D'){
            m.erase(key);
            count++;
        }
    }
    std::fclose(fp);
    return count;

}




int main() {
    // 1. 造一个内容固定的 WAL（"wb" 覆盖写，保证每次运行都一样）
    const char* path = "data/rewrite.wal";
    if (FILE* fp = std::fopen(path, "wb")) {
        std::fputs("P\tapple\t1\n", fp);
        std::fputs("P\tbanana\t2\n", fp);
        std::fputs("D\tapple\n", fp);
        std::fputs("P\tcherry\t\n", fp);      // 空 value
        std::fputs("P\tdate\t4\n", fp);
        std::fputs("D\tghost\n", fp);         // 删一个不存在的 key
        std::fclose(fp);
    } else {
        std::printf("无法创建 WAL，检查运行配置的 Working directory 是否为 D:\\kvdb\n");
        return 1;
    }

    // 2. 调用你写的函数
    std::unordered_map<std::string, std::string> m;
    size_t n = Recover(path, m);

    // 3. 打印结果
    std::printf("records applied = %zu\n", n);
    std::printf("map size = %zu\n", m.size());
    for (auto& kv : m) std::printf("  [%s] = [%s]\n", kv.first.c_str(), kv.second.c_str());
    return 0;
}
