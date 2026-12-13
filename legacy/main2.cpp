#include "Network.h"

int main()
{
    //srand(time(NULL));
    Network n;
    int layers[] = {28 * 28, 16, 16, 10};
    n.CreateNetwork(4, layers, Sigmoid, SigmoidPrime, 1);
    //n.LoadNetwork();
    auto a = n.GetData(IMAGE_TRAIN, LABLE_TRAIN);

    for (int i = 0; i < 20; i++)
    {
        //n.RunTrainingOld(10, 3.0f); // 0.07s
        std::cout << "Epoch #" << i+1 << "\n";
        n.RunTraining(a, 30, 1.0f);
        n.RunTest();

        // n.SaveNetwork();
    }

    return 0;
}
