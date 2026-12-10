#include<iostream>
#include"volt/DB/Domain.hpp"


/*Create a vector of your raw - storage slots.
Construct an object inside a slot.
Let the vector go out of scope without manually destroying the object.
*/
template<typename ITEM>
struct Slot {
    alignas(ITEM) std::byte storage[sizeof(ITEM)];


    Slot() {
        std::cout << "Concstructor called\n";
        std::construct_at(
            reinterpret_cast<ITEM*>(storage)
        );

        
    }

    
    Slot(const Slot&other) {
        std::cout << "Copy called\n";
      
            std::construct_at(reinterpret_cast<ITEM*>(storage), *std::launder(reinterpret_cast<ITEM*>(other.storage)));
        
    }
    Slot(Slot&&other) {
        std::cout << "Move called\n";
        std::size_t siz = sizeof(storage);

        std::construct_at(reinterpret_cast<ITEM*>(storage),std::move(*std::launder(reinterpret_cast<ITEM*>(other.storage))));
    }
    ~Slot() {
        std::cout << "destrcutor called\n";

        std::destroy_at(std::launder(std::reinterpret_cast<ITEM*>(storage)));
    }
};

int main()
{
    

    std::vector<Slot<std::string>> vec;

    for (int i = 0;i < 20;++i) {
        vec.push_back(Slot<std::string>());
    }

    //std::destroy_at(&vec + std::ptrdiff_t(12));
    //std::construct_at(& vec + std::ptrdiff_t(22));
    std::cout << "POP BACK\n";
    for (int i = 20;i > 10;--i) {
        vec.pop_back();
    }
    return 0;
    
}
/*

cmake -S . -B out\build\x64-Debug -G Ninja
cmake --build out\build\x64-Debug

out\build\x64-Debug\volt_tests.exe

out\build\x64-Debug\volt.exe
*/