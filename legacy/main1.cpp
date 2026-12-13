#include <iostream>
#include <fstream>
#include <string>
#include <cmath>

const char IMAGE_TRAIN[] = "train-images.idx3-ubyte";
const char LABLE_TRAIN[] = "train-labels.idx1-ubyte";

class Neuron;
class Weigth;
class Layer;
class Network;

const float E_CONST = 2.71828182846f;

float Sigmoid(float x)
{
    return 1 / (1 + std::pow(E_CONST, -x));
}

class Neuron
{
public:
    float value = 0;
    float bias = 0;
    class Weight* weights = nullptr;
    int totalWs = 0;
};

class Weight
{
public:
    Neuron* to = nullptr;
    float value;
};

class Layer
{
public:
    Neuron* ns = nullptr;
    int totalNs = 0;
};

class Network
{
public:
    Layer *layers = nullptr;
    int totalLs = 0;

    void CreateNetwork(int total_layers, int ls[], bool bRand = true, int maxRand = 100)
    {
        layers = new Layer[total_layers];
        totalLs = total_layers;

        for (int i = total_layers - 1; i >= 0; i--)
        {
            layers[i].ns = new Neuron[ls[i]];
            layers[i].totalNs = ls[i];

            for (int j = 0; j < ls[i]; j++)
            {
                if (i != 0)
                {
                    layers[i].ns[j].bias = bRand ? rand() % maxRand : 0;
                    if (rand() % 2)
                        layers[i].ns[j].bias = -layers[i].ns[j].bias;
                }

                if (i != total_layers - 1)
                {
                    layers[i].ns[j].weights = new Weight[ls[i + 1]];
                    layers[i].ns[j].totalWs = ls[i + 1];

                    for (int k = 0; k < ls[i + 1]; k++)
                    {
                        layers[i].ns[j].weights[k].value = bRand ? rand() % maxRand : 0;
                        if (rand() % 2)
                            layers[i].ns[j].weights[k].value = -layers[i].ns[j].weights[k].value;
                        layers[i].ns[j].weights[k].to = &layers[i + 1].ns[k];
                    }
                }
            }
        }
    }

    void PrintFile()
    {
        std::string out = "";
        unsigned char* in = new unsigned char[28 * 28];
        char* c = new char;

        std::ifstream file(IMAGE_TRAIN, std::ios::binary);
        file.seekg(16);
        std::ifstream lablesfile(LABLE_TRAIN, std::ios::binary);
        lablesfile.seekg(8);

        int counter = 0;

        while (1)
        {
            if (!file.read((char*)in, 28 * 28))
                break;
            if (!lablesfile.read((char*)c, 1))
                break;
            counter++;

            for (int i = 0; i < 28; i++)
            {
                for (int j = 0; j < 28; j++)
                {
                    if (in[i * 28 + j] < 255 / 3)
                        out += '.';
                    else if (in[i * 28 + j] < 255 * 2 / 3)
                        out += 'x';
                    else
                        out += (char)178; // big block character
                }
                out += '\n';
            }

            std::cout << out;
            std::cout << unsigned(*c) << '\n';

            out = "";
            system("pause");
        }

        std::cout << "total images: " << counter << '\n';
        delete[] in;
    }

    void TakeInput(float a[])
    {
        for (int i = 0; i < layers[0].totalNs; i++)
        {
            layers[0].ns[i].value = a[i];
        }
    }

    void ComputeLayer(int layerNum)
    {
        if (layerNum <= 0 || layerNum >= totalLs)
        {
            // error: no such layer exists
            return;
        }

        for (int i = 0; i < layers[layerNum].totalNs; i++)
        {
            layers[layerNum].ns[i].value = 0;
        }

        for (int i = 0; i < layers[layerNum-1].totalNs; i++)
        {
            float a = layers[layerNum - 1].ns[i].value;
            for (int j = 0; j < layers[layerNum - 1].ns[i].totalWs; j++)
            {
                layers[layerNum - 1].ns[i].weights[j].to->value += a * layers[layerNum - 1].ns[i].weights[j].value;
            }
        }

        for (int i = 0; i < layers[layerNum].totalNs; i++)
        {
            layers[layerNum].ns[i].value -= layers[layerNum].ns[i].bias;
            layers[layerNum].ns[i].value = Sigmoid(layers[layerNum].ns[i].value);
        }
    }

    void ReadFile()
    {
        std::string img = "";
        float* out = new float[28 * 28];
        unsigned char* in = new unsigned char[28 * 28];
        char* c = new char;

        std::ifstream file(IMAGE_TRAIN, std::ios::binary);
        file.seekg(16);
        std::ifstream lablesfile(LABLE_TRAIN, std::ios::binary);
        lablesfile.seekg(8);

        int counter = 0;

        while (1)
        {
            if (!file.read((char*)in, 28 * 28))
                break;
            if (!lablesfile.read((char*)c, 1))
                break;
            counter++;

            for (int i = 0; i < 28; i++)
            {
                for (int j = 0; j < 28; j++)
                {
                    out[i * 28 + j] = (float)in[i * 28 + j] / 255;

                    if (in[i * 28 + j] < 255 / 3)
                        img += '.';
                    else if (in[i * 28 + j] < 255 * 2 / 3)
                        img += 'x';
                    else
                        img += (char)178; // big block character
                }
                img += '\n';
            }

            std::cout << img;
            std::cout << unsigned(*c) << '\n';

            TakeInput(out);
            for (int i = 1; i < totalLs; i++)
            {
                ComputeLayer(i);
            }
            for (int i = 0; i < layers[totalLs - 1].totalNs; i++)
            {
                std::cout << "Probability " << i << ": " << layers[totalLs - 1].ns[i].value << '\n';
            }

            img = "";

            int y = 0;// system("pause");
        }

        std::cout << "total images: " << counter << '\n';
    }
};

int main()
{
    Network n;
    int layers[] = { 28*28, 16, 16, 10 };
    n.CreateNetwork(4, layers);
    n.ReadFile();

    return 0;
}
