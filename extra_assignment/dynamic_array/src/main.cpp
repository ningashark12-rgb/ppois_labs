#include <iostream>
#include <limits>

#include "../include/dynamic_array.hpp"

namespace {

void print_menu() {
    std::cout << "\n=== Dynamic Array ===\n"
                 "1. push_back\n"
                 "2. pop_back\n"
                 "3. insert at index\n"
                 "4. erase at index\n"
                 "5. get element at index\n"
                 "6. reserve capacity\n"
                 "7. shrink_to_fit\n"
                 "8. clear\n"
                 "9. copy array and modify the copy\n"
                 "0. exit\n"
                 "Choice: ";
}

int read_int(const char* prompt) {
    int value;
    std::cout << prompt;
    while (!(std::cin >> value)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Please enter an integer: ";
    }
    return value;
}

void show(const DynamicArray<int>& a) {
    std::cout << a << "  (size=" << a.size() << ", capacity=" << a.capacity() << ")\n";
}

}  // namespace

int main() {
    DynamicArray<int> arr;
    for (;;) {
        show(arr);
        print_menu();
        int choice;
        if (!(std::cin >> choice)) break;
        try {
            switch (choice) {
                case 1: arr.push_back(read_int("Value: ")); break;
                case 2: arr.pop_back(); break;
                case 3: {
                    int i = read_int("Index: ");
                    int v = read_int("Value: ");
                    if (i < 0) throw std::out_of_range("negative index");
                    arr.insert(static_cast<std::size_t>(i), v);
                    break;
                }
                case 4: {
                    int i = read_int("Index: ");
                    if (i < 0) throw std::out_of_range("negative index");
                    arr.erase(static_cast<std::size_t>(i));
                    break;
                }
                case 5: {
                    int i = read_int("Index: ");
                    if (i < 0) throw std::out_of_range("negative index");
                    std::cout << "arr[" << i << "] = " << arr.at(static_cast<std::size_t>(i)) << "\n";
                    break;
                }
                case 6: {
                    int c = read_int("Capacity: ");
                    if (c < 0) throw std::out_of_range("negative capacity");
                    arr.reserve(static_cast<std::size_t>(c));
                    break;
                }
                case 7: arr.shrink_to_fit(); break;
                case 8: arr.clear(); break;
                case 9: {
                    DynamicArray<int> copy(arr);
                    copy.push_back(999);
                    std::cout << "Copy:     ";
                    show(copy);
                    std::cout << "Original: ";
                    show(arr);
                    break;
                }
                case 0: return 0;
                default: std::cout << "Unknown option.\n";
            }
        } catch (const std::exception& e) {
            std::cout << "Error: " << e.what() << "\n";
        }
    }
    return 0;
}
