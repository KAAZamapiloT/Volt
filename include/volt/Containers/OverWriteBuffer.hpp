#pragma once

#include<cassert>
#include <cstddef>

#include <iostream>
#include <cmath>

namespace volt {


	/// <summary>
	/// A rinng buffer with facility of values to get overwritten by new values when filled
	/// auto rounding of size closest to power of two
	/// </summary>
	/// <typeparam name="Item"></typeparam>
	/// <typeparam name="Capcaity"></typeparam>
	template<typename Item, std::size_t Cap>
	class OverWriteBuffer {

	public:
		OverWriteBuffer() {
			assert(cap > 0);

			// power of two rounding

			std::size_t log_v = (std::size_t)std::log2((double)Cap);
			if (1ull << log_v < Cap) {
				log_v++;
			}

			cap = 1ull << log_v;

			storage_ = static_cast<std::byte>(operator new(sizeof(Item) * cap,alignof(Item)));

		}

		void push_back(const Item& val) {
			std::construct_at(ptr(tail_), val);
			tail_++;
			tail_ = tail_ & (cap - 1);
		}
		void push_front(const Item& val) {
			std::construct_at(ptr(head_), val);
			
		}

		Item front() {
			return *ptr(head_);
		}
		Item back() {
			return *ptr(tail_);
		}
		void pop() {
			--tail_;
			tail_ = tail_ & (cap - 1);
		}




		bool full() const noexcept {
			return size == cap;
		};

		std:::size_t size() {
			return size_;
		}
		



	private:
		std::size_t size_ = 0;
		std::size_t head_{ 0 };
		std::size_t tail_{0};
		alignas(align_of(Item)) std::byte* storage_;

		// need this because we have acces to indvidual bytes and we wnat to resturn object with index form starting bytes by also 
		// keeping bytes boundries in mind 
		Item* ptr(std::size_t index) {
			return std::launder(std::reinterpret_cast<Item>(storage_[head_ + size_of(item) * index]));
		}
	};
}
