#include "policies.hpp"
#include <iostream>
int main(int argc,char** argv){if(argc!=3)return 1;auto n=std::stoull(argv[2]);if(!n)return 1;auto p=make_policy(argv[1],n);if(!p)return 1;Page page;uint64_t faults=0;while(std::cin>>page)faults+=p->access(page);std::cout<<faults<<'\n';}
