#include <iostream>
#include <vector>
#include <thread> // Include the thread library for sleep_for
#include <chrono> // Include the chrono library for duration

class MyClass {
public:
    std::vector<int> myVector; // Member vector to store data
    MyClass() {
        // Constructor (you can initialize the vector here if needed)
    }
};

int main() {
    // Define the dimensions of the 3D array
    const int dimX = 3;
    const int dimY = 3;
    const int dimZ = 3;

    // Create the 3D array using dynamic allocation
    MyClass*** array3D = new MyClass * *[dimX];
    for (int i = 0; i < dimX; ++i) {
        array3D[i] = new MyClass * [dimY];
        for (int j = 0; j < dimY; ++j) {
            array3D[i][j] = new MyClass[dimZ];
        }
    }

    // Example: Assign values to the vectors in the 3D array
    array3D[0][0][0].myVector.push_back(1);
    array3D[0][0][1].myVector.push_back(10);
    array3D[1][1][1].myVector.push_back(2);
    array3D[2][2][2].myVector.push_back(3);

    // Example: Print the values
    std::cout << "Value at [0][0][0]: " << array3D[0][0][0].myVector[0] << std::endl;
    std::cout << "Value at [0][0][1]: " << array3D[0][0][1].myVector[0] << std::endl;
    std::cout << "Value at [1][1][1]: " << array3D[1][1][1].myVector[0] << std::endl;
    std::cout << "Value at [2][2][2]: " << array3D[2][2][2].myVector[0] << std::endl;

    // Clean up memory
    for (int i = 0; i < dimX; ++i) {
        for (int j = 0; j < dimY; ++j) {
            delete[] array3D[i][j];
        }
        delete[] array3D[i];
    }
    delete[] array3D;

    std::cout << "Program will exit in 5 seconds..." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(10));

    return 0;
}
