#include"SlotMap.hpp"
#include<atomic>
#include<stack>
#include<types/EngineTypes.hpp>
#include<any>
/// <summary>
/// collection of slot map 
/// </summary>
namespace volt {


	class Domain {
	public:
		Domain() {

		}
		
	private:
		std::unordered_map<ID, SlotMap<std::any>> _I_S_Storage;
	

	};

}
