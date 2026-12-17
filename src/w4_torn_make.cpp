#include <cstdio>

int main(){
    FILE* fp=std::fopen("data/torn.wal","wb");
    std::fputs("P\tk1\tv1\n", fp);
    std::fputs("P\tk2\tv2\n", fp);
    std::fputs("P\tk7", fp);          // 注意：故意没有 \n，模拟写到一半被杀
    std::fclose(fp);
    return 0;
}