#pragma once

#include <cstdint>
#include <cstddef>
#include <functional>
#include<bitset>
#include <ranges>
#include <iterator>

namespace volt {
	using u8 = std::uint8_t;
	using u16 = std::uint16_t;
	using u32 = std::uint32_t;
	using u64 = std::uint64_t;
	using i8 = std::int8_t;
	using i16 = std::int16_t;
	using i32 = std::int32_t;
	using i64 = std::int64_t;
	using f32 = float;
	using f64 = double;
	using usize = std::size_t;

	using EntityID = u32;
	using ComponentType = u32;
	inline constexpr usize MaxComponents = 512;
	using ComponentMask = std::bitset<MaxComponents>;
	using Marker = std::byte*;



	template<std::size_t cap>
	class StaticBitMap {
	public:
		std::size_t get_alive_bits() const {
			return mask.count();
		}
		std::size_t get_unoccupied_bits() const{
			return cap - mask.count();
		}

		void set_index(std::size_t index) {
			mask.set(index, true);
		}

		bool get_bit(std::size_t index) const{
			return mask[index];
		}

		void reset_index(std::size_t index) {
			mask.set(index, false);
		}
		auto indices() const {
			return std::views::iota(0uz, mask.size())
				| std::views::filter([this](std::size_t i) {
				return mask.test(i);
					});
		}
	private:
		std::bitset<cap> mask;

	};

}
