#pragma  once

#include <vector>
#include <bitset>

#include "volt/types/EngineTypes.hpp"
#include "algorithm"

namespace  volt{
   	class DynamicBitMap{
	public:

	DynamicBitMap(usize bits = 4 ){
       sets.assign(bits,std::bitset<64>{});
	}
       void set(usize i){
       usize loc=i%64;
       usize bucket = i/64;
         if(bucket>sets.size())[[unlikely]]{
           resize();
       }
       sets[bucket].set(loc);
       }

       void reset(usize i){
           usize loc=i%64;
           usize bucket = i/64;
           if(bucket>sets.size())[[unlikely]]{
               return;
           }
           sets[bucket].reset(loc);
       }

       bool test(usize i) {
           usize loc=i%64;
           usize bucket = i/64;
           if(bucket>sets.size())[[unlikely]]{
             return false;
           }
           return sets[bucket].test(loc);
       }

     bool any() const {
           bool ans=false;
           for(auto& v: sets){
               ans|=v.any();
           }
           return ans;
       }

      DynamicBitMap operator |(const DynamicBitMap&other){
        usize max_size = std::max(sets.size(),other.sets.size());

        DynamicBitMap out(max_size);

        for(usize i=0;i<max_size;++i){
            if(i<sets.size()){
                out.sets[i]|=sets[i];
            }
            if(i<other.sets.size()){
                out.sets[i]|=other.sets[i];
            }
        }
        out.trim();

        return out;

       }
      DynamicBitMap  operator& (const DynamicBitMap&other){
          usize min_size = std::min(sets.size(),other.sets.size());

          DynamicBitMap out(min_size);

          for(usize i=0;i<min_size;++i){
              if(i<sets.size()){
                  out.sets[i]&=sets[i];
              }
              if(i<other.sets.size()){
                  out.sets[i]&=other.sets[i];
              }
          }
          out.trim();

          return out;
       }
       bool operator==(const DynamicBitMap& other) const = default;
       void hash();
	private:
	std::vector<std::bitset<64>> sets;
	void resize(){
	usize current_size = sets.size();
	std::vector<std::bitset<64>> new_vec(current_size*2,std::bitset<64>{});
	for(usize i = 0;i<current_size;++i){
	new_vec[i]=sets[i];
	}
	sets=new_vec;
	}

	void trim() noexcept{
	while(!sets.empty()&&sets.back().none()){
	sets.pop_back();
	}
	}
    public:
	usize hash() const noexcept {
    usize h = 0;
    for (const auto& b : sets) {
        h ^= std::hash<std::bitset<64>>{}(b) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
    }
    return h;
	}
	};
}


template<>
struct std::hash<volt::DynamicBitMap> {
    std::size_t operator()(const volt::DynamicBitMap& bm) const noexcept {
        return bm.hash();
    }
};
