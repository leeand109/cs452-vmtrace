#include "policies.hpp"
#include <cassert>
#include <iostream>
int main(){
 for(auto name:{"fifo","lru","clock","lfu"}){
  auto p=make_policy(name,2); assert(p->access(1)); assert(!p->access(1)); assert(p->access(2)); assert(p->access(3));
  if(std::string(name)=="lfu") assert(!p->access(1)); else assert(p->access(1));
  auto one=make_policy(name,1); assert(one->access(5)); assert(!one->access(5)); assert(one->access(6)); assert(one->access(5));
 }
 auto lru=make_policy("lru",2); lru->access(1); lru->access(2); lru->access(1); lru->access(3); assert(!lru->access(1));
 std::cout<<"Policy tests passed\n";
}
