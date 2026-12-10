

#include<vector>
#include<unordered_map>
#include<unordered_set>
#include<volt/types/EngineTypes.hpp>
#include<iterator>
#include<ranges>
#include <functional>
#include<optional>
/// <summary>
///  SlotMap is a field where you store entities of same kind 
/// </summary>
namespace volt {


	constexpr usize INVALID = UINT64_MAX;
	/// <summary>
	/// so id are 2 d 
	/// </summary>
	/// <typeparam name="ITEM"></typeparam>
	template<typename ITEM>
	class SlotMap {
		struct handle {
			usize index;
			usize gen;
		};

	public:


		SlotMap(usize capacity) {

			LIMIT_Y = capacity;
			K_V_STORE.resize(capacity);
		}

		std::optional<std::reference_wrapper<ITEM>> try_get(usize index) {
			if (aliveIDs.find(index)==aliveIDs.end()) {
				return std::nullopt;
			}
			usize idy = index / LIMIT_X;
			usize idx = index & (LIMIT_X - 1);
			return K_V_STORE[idy][idx];
		}
		std::optional<ITEM> try_get_copy(usize index) {

			if (aliveIDs.find(index) == aliveIDs.end()) {
				return std::nullopt;
			}
			usize idy = index / LIMIT_X;
			usize idx = index & (LIMIT_X - 1);
			return K_V_STORE[idy][idx];
		}


		ITEM& get(usize index) {
			
			usize idy = index / LIMIT_X;
			usize idx = index & (LIMIT_X - 1);
			return K_V_STORE[idy][idx];
		}
		ITEM get_copy(usize index) {

			
			usize idy = index / LIMIT_X;
			usize idx = index & (LIMIT_X - 1);
			return K_V_STORE[idy][idx];
		}
		template<typename... Args>
		handle create(Args&&... arguments)
		{
			


			usize idx, idy;
			if (!freeIDs.empty()) {

				auto index = freeIDs.back();

				freeIDs.pop_back();

				 idy = index / LIMIT_X;
				 idx = index & (LIMIT_X - 1);
	          
				 

				K_V_STORE[idy][idx] = ITEM(std::forward<Args>(arguments)...);
				genrations[idy][idx]++;
				aliveIDs.insert(index);
				return { index,genrations[idy][idx] };

			}


			

			

			auto ind = counterU;
			idy = counterU / LIMIT_X;
			idx = counterU & (LIMIT_X - 1);

			if (counterU + 1 == LIMIT_X * LIMIT_Y) {
				// panic size exceeded
				// return sentinal pairs
				return { INVALID,INVALID };
			}

			aliveIDs.insert(counterU);
			K_V_STORE[idy].emplace_back(ITEM(std::forward<Args>(arguments)...));
			genrations[idy].emplace_back(1);
			counterU++;
			return {ind,FOPEN_MAX[idy][idx] };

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

		usize LIMIT_X = 1ULL << 30;
		usize LIMIT_Y;
		std::vector<std::vector<ITEM>> K_V_STORE;
		std::vector<std::vector<u64>> genrations;
		usize counterU{0};

		
		std::unordered_set<usize> aliveIDs;

		std::vector<usize> freeIDs;
	};
}