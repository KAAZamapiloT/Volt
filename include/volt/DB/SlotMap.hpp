

#include<vector>
#include<unordered_map>
#include<volt/types/EngineTypes.hpp>
#include<iterator>

/// <summary>
///  SlotMap is a field where you store entities of same kind 
/// </summary>
namespace volt {

	
	
	/// <summary>
	/// so id are 2 d 
	/// </summary>
	/// <typeparam name="ITEM"></typeparam>
	template<typename ITEM>
	class SlotMap {
	public:
		

		SlotMap(usize capacity){

		LIMIT_Y = capacity;
		  K_V_STORE.resize(capacity);
		}

		ITEM& get(usize idx,usize idy) {
			return K_V_STORE[idx][idy];
		}
		ITEM get_copy(usize idx,usize idy) {
			return K_V_STORE[idx][idy];
		}
		template<typename... Args>
		std::pair<usize,usize> create(Args... arguments) 
		{
			ITEM I(std::forward<Args>(arguments)...);

			
			usize idx,idy;
			if (!freeIDs.empty()) {

				auto x = freeIDs.back();

				idx = x.first;
				idy = x.second;

				freeIDs.pop_back();
				K_V_STORE[idy][idx] = I;

				return { idy,idx };
		
			}
		   
			if (counterx + 1 > LIMIT_X) {

				if (LIMIT_Y < countery+1) {
					// panic size exceeded
					// return sentinal pairs
					return { INT64_MAX,INT64_MAX };
				}
				
				idx = counterx;
				idy = countery;
				counterx = 0;
				countery += 1;
				K_V_STORE[idy].emplace_back(I);
				return { idy,idx };
			}
			
			
			

			idx = counterx;
			idy = countery;
			counterx++;
			K_V_STORE[idy].emplace_back(I);
			return { idy,idx };

		}

		bool destroy(usize idx,usize idy) {
			freeIDs.push_back({idx,idy});
			return true;
		}


		usize size(){
			return countery * LIMIT_X + counterx - freeIDs.size();
		}
		

		std::vector<std::vector<ITEM>>::iterator front_iter()(

			return K_V_STORE.front();
		)
	private:

		//hardcoded a array coutner value to be at max

		usize LIMIT_X = INT32_MAX;
		usize LIMIT_Y;
		std::vector<std::vector<ITEM>> K_V_STORE;
		usize counterx{ 0 };
		usize countery{ 0 };
		std::vector<std::pair<usize,usize>> freeIDs;
	};
}