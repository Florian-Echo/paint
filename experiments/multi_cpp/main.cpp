#include <iostream>

#ifdef PAINT_SEPARATE_BUILD
int add(int a, int b);
#else
#include "helper.cpp"
#endif

int main()
{
    int result = add(20, 22);
    std::cout << "Result: " << result << '\n';
    if (result != 42) return 1;
    std::cout << "PASS: helper.cpp works!\n";
    return 0;
}
