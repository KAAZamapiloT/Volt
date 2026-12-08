#include"SlotMap.hpp"
#include<atomic>
#include<stack>
#include<types/EngineTypes.hpp>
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
		usize add(SlotMap<T> mp) {
		
		}

		void remove(usize id) {

		}

		SlotMap<T>& get_ref(usize ID) {

		}

		SlotMap<T> get_copy(usize ID) {

		}
		
	private:
		std::unordered_map<ID, std::shared_ptr<SlotMap<std::any>> > _I_S_Storage;
	
		std::atomic<usize> counter{ 0 };

		std::vector<usize> FreeID;

	};

}
