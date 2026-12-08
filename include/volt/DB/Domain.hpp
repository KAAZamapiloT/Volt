#include"SlotMap.hpp"
#include<atomic>
#include<stack>
#include"volt/types/EngineTypes.hpp"
#include<any>
#include<memory>
/// <summary>
/// collection of slot map 
/// </summary>
namespace volt {


	class Domain {
	public:
		Domain() {

		}
		template<typename T>
		usize add_ref_owning(SlotMap<T>& mp) {
			usize ID;

			if (!FreeID.empty()) {
				ID = *FreeID.back();
				FreeID.pop_back();
			}
			else {
				counter++;
				ID = counter;
			}
			_I_S_Storage[ID] = std::move(mp);

			return ID;
		}
		template<typename T>
		usize add_copy(SlotMap<T> mp) {
			usize ID;
			_I_S_Storage[ID] = mp;
		}

		bool remove(usize id) {
			_I_S_Storage.erase(id);

			return true;
		}
		template<typename T>
		SlotMap<T>& get_ref(usize ID) {

			return _I_S_Storage[ID].get();
		}
		template<typename T>
		SlotMap<T> get_copy(usize ID) {

			return SlotMap<T>(*_I_S_Storage[ID].get());
		}
		
	private:
		std::unordered_map<usize, std::unique_ptr<SlotMap<std::any>> > _I_S_Storage;
	
		std::atomic<usize> counter{ 0 };

		std::vector<usize> FreeID;

	};

}
