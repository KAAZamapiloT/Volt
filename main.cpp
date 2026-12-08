#include<iostream>
#include"volt/DB/Domain.hpp"
int main()
{
    volt::Domain D;

    volt::SlotMap<int> temp(10);

    std::vector<std::pair<int,int>> ids(10);
    for (int i = 0;i < 10;++i) {
        ids[i]=temp.create(i);
    }
    
volt::usize ID =    D.add_ref_owning(temp);

    for (auto i : D.get_ref(ID).front_iter()) {
        std::cout << i << "\n";
    }

	
    return 0;
    
}
/*

cmake -S . -B out\build\x64-Debug -G Ninja
cmake --build out\build\x64-Debug

out\build\x64-Debug\volt_tests.exe

out\build\x64-Debug\volt.exe
*/