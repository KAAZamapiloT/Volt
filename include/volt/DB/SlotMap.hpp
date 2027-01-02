
#pragma once
#include <new>
#include<vector>
#include<volt/types/EngineTypes.hpp>
#include<ranges>
#include <functional>
#include<optional>
#include "volt/Containers/DynamicRingBuffer.hpp"
/// <summary>
///  SlotMap is a field where you store entities of same kind
/// </summary>
namespace volt {


	constexpr usize INVALID = UINT64_MAX;


	/// <summary>
	/// so id are 2 d
	/// </summary>
	/// <typeparam name="ITEM"></typeparam>
	///
	///
	struct handle {
		usize index;
		usize gen;
	};
	template<typename ITEM>
	class alignas(64) SlotMap {
	public:

		// allocate the cacpacity of first row beforehand
	explicit SlotMap(usize max_items)
    : max_capacity_(max_items),
      LIMIT_Y(max_items == 0 ? 0 : (max_items - 1) / LIMIT_X + 1)
		{
    K_V_STORE.resize(LIMIT_Y);
    genrations.resize(LIMIT_Y);
    occupancyMAP.resize(LIMIT_Y);
    if (LIMIT_Y > 0) {
        K_V_STORE[0].reserve(LIMIT_X);
        genrations[0].reserve(LIMIT_X);
    }
		}


		std::optional<std::reference_wrapper<ITEM>> try_get(handle index) {

			if (index.index >= counterU) {
				return std::nullopt;
			}
			usize idy = index.index / LIMIT_X;
			usize idx = index.index & (LIMIT_X - 1);
			bool isAlive = occupancyMAP[idy].get_bit(idx);
			if (!isAlive||genrations[idy][idx] != index.gen) {
				// raise panic
				return std::nullopt;
			}



			return K_V_STORE[idy][idx];
		}
		std::optional<ITEM> try_get_copy(handle index) {


			if (index.index >= counterU) {
				return std::nullopt;
			}

			usize idy = index.index / LIMIT_X;
			usize idx = index.index & (LIMIT_X - 1);
			bool isAlive = occupancyMAP[idy].get_bit(idx);
			if ( !isAlive||genrations[idy][idx] != index.gen) {
				// raise panic
				return std::nullopt;
			}


			return K_V_STORE[idy][idx];
		}


		ITEM& get(handle index) {

			usize idy = index.index / LIMIT_X;
			usize idx = index.index & (LIMIT_X - 1);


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

			// this statement needs check to ensure hadnling of gnerations is valid
			while (!freeIDs.empty()) {

				// rettrive a entry from back
				auto index = freeIDs.front();
				freeIDs.pop();
				idy = index / LIMIT_X;
				idx = index & (LIMIT_X - 1);


			  if (genrations[idy][idx] >= INVALID - 1) {
                      continue; // permanently retired slot
                     }
				K_V_STORE[idy][idx] = ITEM(std::forward<Args>(arguments)...);
				genrations[idy][idx]++;
				occupancyMAP[idy].set_index(idx);
				return { index,genrations[idy][idx] };

			}



			// fresh loop doesnt need error handling of generations


			auto ind = counterU;
			idy = counterU / LIMIT_X;
			idx = counterU & (LIMIT_X - 1);

			if (counterU >=max_capacity_) {
				// panic size exceeded
				// return sentinal pairs
				return { INVALID,INVALID };
			}


			occupancyMAP[idy].set_index(idx);
			if (priously_used_row != idy) {
				K_V_STORE[idy].reserve(LIMIT_X);
				genrations[idy].reserve(LIMIT_X);
			}

			priously_used_row = idy;
			K_V_STORE[idy].emplace_back(ITEM(std::forward<Args>(arguments)...));
			genrations[idy].emplace_back(1);
			counterU++;
			return {ind,genrations[idy][idx]};

		}

		bool destroy(handle index ) {

			if (index.index >= counterU) {
				return false;
			}
			usize idy = index.index / LIMIT_X;
			usize idx = index.index & (LIMIT_X - 1);
			bool isAlive = occupancyMAP[idy].get_bit(idx);
			if (!isAlive||genrations[idy][idx] != index.gen) {
				return false;
			}

			occupancyMAP[idy].reset_index(idx);
			if (genrations[idy][idx] < INVALID - 1) {
             freeIDs.push(index.index);
			}

			return true;
		}


		usize alive_count() {
			usize c = 0;
			for (usize i = 0;i < LIMIT_Y;++i) {
				c += occupancyMAP[i].get_alive_bits();
			}
			return c;
		}
		usize size() {
			return counterU;
		}

        usize capacity() const noexcept { return max_capacity_; }

        auto items() {
            return alive_indices() | std::views::transform([this](usize i) -> ITEM& {
                return K_V_STORE[i / LIMIT_X][i & (LIMIT_X - 1)];
            });
        }

		auto rows() {
			return K_V_STORE.begin();
		}

		auto alive_indices() const {
			return std::views::iota(0uz, occupancyMAP.size())
				| std::views::transform([this](std::size_t block) {
				return occupancyMAP[block].indices()
					| std::views::transform([block](std::size_t local) {
					return block * LIMIT_X + local;
						});
					})
				| std::views::join;
		}
	private:

		//hardcoded a array coutner value to be at max
		 usize max_capacity_{};
		 usize LIMIT_Y;
		usize priously_used_row = 0;
		const static usize LIMIT_X = 1ULL << 10;

		std::vector<std::vector<ITEM>> K_V_STORE;
		std::vector<std::vector<u64>> genrations;
		usize counterU{0};

		std::vector<StaticBitMap<LIMIT_X>> occupancyMAP;
		DynamicRingBuffer<usize> freeIDs;
	};
}
