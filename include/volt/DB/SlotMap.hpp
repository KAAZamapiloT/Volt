

#include<vector>
#include<unordered_map>
#include<unordered_set>
#include<volt/types/EngineTypes.hpp>
#include<iterator>
#include<ranges>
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


		SlotMap(usize capacity) {

			LIMIT_Y = capacity;
			K_V_STORE.resize(capacity);
		}

		ITEM& get(usize idy, usize idx) {
			return K_V_STORE[idy][idx];
		}
		ITEM get_copy(usize idy, usize idx) {
			return K_V_STORE[idy][idx];
		}
		template<typename... Args>
		std::pair<usize, usize> create(Args&&... arguments)
		{
			ITEM I(std::forward<Args>(arguments)...);


			usize idx, idy;
			if (!freeIDs.empty()) {

				auto x = freeIDs.back();

				freeIDs.pop_back();

				idx = x.second;
				idy = x.first;

				K_V_STORE[idy][idx] = I;
				aliveIDs[idy].insert(idx);
				return { idy,idx };

			}

			if (counterx +1 > LIMIT_X) {

				if (LIMIT_Y < countery + 1) {
					// panic size exceeded
					// return sentinal pairs
					return { INT64_MAX,INT64_MAX };
				}


				idx = counterx;
				idy = countery;
				K_V_STORE[idy].emplace_back((std::forward<Args>(arguments)...));
				aliveIDs[idy].insert(idx);
				counterx = 0;
				countery += 1;
				
				return { idy,idx };
			}




			idx = counterx;
			idy = countery;
			counterx++;
			aliveIDs[idy].insert(idx);
			K_V_STORE[idy].emplace_back((std::forward<Args>(arguments)...));
			return { idy,idx };

		}

		bool destroy(usize idy, usize idx) {

			auto it = aliveIDs.find(idy);
			if (it == aliveIDs.end()) {
				return false;
			}
			it->second.erase(idx);

			if (it->second.empty()) {
				aliveIDs.erase(it);
			}
				
			freeIDs.push_back({ idy,idx });
			return true;
		}


		usize alive_count() {
			return countery * LIMIT_X + counterx - freeIDs.size();
		}
		usize size() {
			return countery * LIMIT_X + counterx;
		}
		


		auto  items(){
			return K_V_STORE|std::views::join;
	        }

		auto rows() {
			return K_V_STORE.begin();
		}

		auto alive_indices() {
			return aliveIDs | std::views::values | std::views::join;
		}
	private:

		//hardcoded a array coutner value to be at max

		usize LIMIT_X = INT32_MAX;
		usize LIMIT_Y;
		std::vector<std::vector<ITEM>> K_V_STORE;
		usize counterx{ 0 };
		usize countery{ 0 };

		std::unordered_map<usize,std::unordered_set<usize>> aliveIDs;

		std::vector<std::pair<usize,usize>> freeIDs;
	};
}