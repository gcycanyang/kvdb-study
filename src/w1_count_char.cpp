//
// Created by gjy10 on 2026/12/10.
//
#include <iostream>
#include <string>
#include <vector>


int count_char(std::string s,char c){
    int count=0;
    for(int i=0;i<s.length();i++){
        if(s[i]==c){
            count++;
        }
    }
    return count;
}

bool starts_with(std::string  a,std::string b){
    if(b.length()>a.length()){
        return false;
    }
    for(int i=0;i<b.length();++i){
        if(a[i]!=b[i]){
            return false;
        }
    }
    return true;
}
int max_of(std::vector<int> v ){
    if(v.empty()){
        return 0;
    }
    int m=v[0];
    for(int i=1;i<v.size();++i){
        if (m<v[i]){
            m=v[i];
        }
    }
    return m;
}
int sum_of(std::vector<int> v){
    if (v.empty()){
        return 0;
    }
    int sum=0;
    for(int i=0;i<v.size();++i){
        sum+=v[i];
    }
    return sum;
}

int main(){

    std::string text="hello world";
    char target='l';

    int n=count_char(text,target);
    std::cout<<"count="<<n<<std::endl;
    std::cout << "apple/e = " << count_char("apple", 'e') << std::endl;   // 应该 1
    std::cout << "abc/c   = " << count_char("abc", 'c') << std::endl;     // 应该 1
    std::cout << "l/l     = " << count_char("l", 'l') << std::endl;       // 应该 1
    std::cout << starts_with("hello", "hel")   << std::endl;  // 1 (true)
    std::cout << starts_with("hello", "hello") << std::endl;  // 1
    std::cout << starts_with("hello", "hellp") << std::endl;  // 0 (false)
    std::cout << starts_with("hello", "ell")   << std::endl;  // 0  ← 抓“包含”混淆
    std::cout << starts_with("hello", "")      << std::endl;  // 1
    std::cout << starts_with("ab", "abc")      << std::endl;  // 0  ← 抓越界

    std::cout << max_of({1, 2, 3})      << std::endl;  // 3
    std::cout << max_of({-5, -3, -8})   << std::endl;  // -3  ← 你刚才错的那个
    std::cout << max_of({7})            << std::endl;  // 7
    std::cout << max_of({-1, -2})       << std::endl;  // -1
    std::cout << max_of({})             << std::endl;  // 0

    std::cout << sum_of({1, 2, 3})     << std::endl;  // 6
    std::cout << sum_of({-5, -3, -8})  << std::endl;  // -16
    std::cout << sum_of({7})           << std::endl;  // 7
    std::cout << sum_of({})            << std::endl;  // 0





    return 0;

}