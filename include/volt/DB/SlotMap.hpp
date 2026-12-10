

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


	constexpr usize INVALID = std::numeric_limits<usize>::infinity();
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

		ITEM& get(usize index) {

			usize idy = index / LIMIT_Y;
			usize idx = index & (1 << 32 - 1);
			return K_V_STORE[idy][idx];
		}
		ITEM get_copy(usize index) {
			usize idy = index / LIMIT_Y;
			usize idx = index & (1 << 32 - 1);
			return K_V_STORE[idy][idx];
		}
		template<typename... Args>
		usize create(Args&&... arguments)
		{
			


			usize idx, idy;
			if (!freeIDs.empty()) {

				auto index = freeIDs.back();

				freeIDs.pop_back();

				 idy = index / LIMIT_Y;
				 idx = index & (1 << 32 - 1);
	
				K_V_STORE[idy][idx] = ITEM(std::forward<Args>(arguments)...);
				aliveIDs.insert(counterU);
				return index;

			}


			if (counterU+1==LIMIT_X*LIMIT_Y) {
				// panic size exceeded
				// return sentinal pairs
				return INVALID;
			}


			

			
			idy = counterU / LIMIT_Y;
			idx = counterU & (1 << 32 - 1);
			aliveIDs.insert(counterU);
			K_V_STORE[idy].emplace_back(ITEM(std::forward<Args>(arguments)...));

			counterU++;
			return idy*idx+idx;

		}

		bool destroy(usize index ) {
			auto it = aliveIDs.find(index);
			if (it == aliveIDs.end()) {
				return false;
			}
			aliveIDs.erase(index);
			
			freeIDs.push_back(index);
			return true;
		}


		usize alive_count() {
			return aliveIDs.size();
		}
		usize size() {
			return counterU;
		}
		


		auto  items(){
			return K_V_STORE|std::views::join;
	        }

		auto rows() {
			return K_V_STORE.begin();
		}

		auto alive_indices() {
			return aliveIDs.begin();
		}
	private:

		//hardcoded a array coutner value to be at max

		usize LIMIT_X = 1ULL << 32;
		usize LIMIT_Y;
		std::vector<std::vector<ITEM>> K_V_STORE;
		std::vector<std::vector<u32>> genrations;
		usize counterU{0};

		
		std::unordered_set<usize> aliveIDs;

		std::vector<usize> freeIDs;
	};
}