# About this project
Neural network made from scratch without any libraries. Originally made in 2021 with C++ as a learning exercise, now rewritten in C to simplify the code (which also made it compile and run ~2x faster). 
There is much to be improved, but the network does predict digits with over 95% accuracy by training on [MNIST database](https://en.wikipedia.org/wiki/MNIST_database).

To achieve the accuracy of ~97.5% the following configuration was used:
- Layer layout: 784 - 100 - 10
- Mini-batch size: 30
- Learning rate (eta): 1.0
- Epochs: 20

...as well as other parameters that would be configurable in an ML library, but are hardcoded in this project:
- Weight initialization: Xavier uniform
- Activation function: Sigmoid
- Loss function: MSE
- Optimizer: SGD

# Building
Required: Windows OS and clang (any other C/C++ compiler is fine, but the build scripts assumes clang)

Run `build.bat` to build the project.

Run `run.bat` to run the .exe file. MNIST digit dataset must be present in the `build` directory.

# Project directories
- `src`: Source code
- `legacy`: Old source code for reference
- `build`: Compiled binaries and build-related files

# TODO list
- Simplify and compress the code further
- Avoid unnecessary re-computations
- Add multithreading
- Add SIMD
- ...
