// #include "asm_sort/bubble_sort.h"
// #include "asm_sort/quick_sort.h"
#include "c_sort/bubble_sort.h"
#include "c_sort/insertion_sort.h"
#include "c_sort/selection_sort.h"
#include "c_sort/quick_sort.h"

#include "SpeedTester.hpp"


int main(int /*argc*/, char* /*argv*/[])
{
    // Settings for sorter
    constexpr size_t N_FLOOR = 100;      // Min number of elements to sort
    constexpr size_t N_CEILING = 100000; // Max number of elements to sort

    // define what algorithms to run
    std::vector<SpeedTester::SortDescriptor> algorithms {
        // {asm_bubble_sort,       "asm Bubble sort"},
        // {c_bubble_sort,         "C Bubble sort"},
         {c_bubble_sort_end,     "C Bubble sort end"},
         {c_bubble_sort_swap,    "C Bubble sort swap"},
        // {c_shaker_sort,         "C Shaker sort"},
        // {c_insertion_sort1,     "C Insert1 sort"},
        // {c_insertion_sort2,     "C Insert2 sort"},
        // {c_selection_sort,      "C Select sort"},
        // {c_cocktail_sort,       "C Cocktail sort"},
        {native_qsort,              "std Quick sort"},
        // {asm_quick_sort_ludvig,     "asm Quick sort - Ludvig"},
        // {asm_quick_sort_alex,       "asm Quick sort - Alex"},
        {c_quick_sort,              "C Quick sort"}
    };

    SpeedTester tester(algorithms, N_FLOOR, N_CEILING);

    tester.run();

    return 0;
}
