#pragma once

#include <iostream>
#include <vector>
#include <fstream>
#include <string>
#include <utility>
#include <algorithm>
#include <random>
#include <chrono>
#include <cmath>

const char IMAGE_TRAIN[] = "train-images.idx3-ubyte";
const char LABLE_TRAIN[] = "train-labels.idx1-ubyte";
const char IMAGE_TEST[] = "t10k-images.idx3-ubyte";
const char LABLE_TEST[] = "t10k-labels.idx1-ubyte";

const char SAVEFILE[] = "network-save";

auto rng = std::default_random_engine{ std::random_device{}() };

class Network;

float Sigmoid(float x)
{
    return 1 / (1 + std::exp(-x));
}

float SigmoidPrime(float x)
{
    float S = Sigmoid(x);
    return S * (1 - S);
}

float lReLU(float x)
{
    return x < 0 ? 0.01f * x : x;
}

float lReLUPrime(float x)
{
    return x < 0 ? 0.01f : 1;
}

class Network
{
public:
    std::vector<uint32_t> layout;
    std::vector<std::vector<float>> weights;
    std::vector<std::vector<float>> neurons;
    std::vector<std::vector<float>> biases;

    float (*AFunc)(float) = NULL;
    float (*AFuncPrime)(float) = NULL;

    void CreateNetwork(int total_layers, int ls[], float (*AF)(float) = Sigmoid, float (*AFP)(float) = SigmoidPrime, int maxRand = 30)
    {
        if (total_layers < 2)
        {
            std::cout << "Network can't have less than 2 layers\n";
            return;
        }

        AFunc = AF;
        AFuncPrime = AFP;


        for (int i = 0; i < total_layers; i++)
        {
            layout.push_back(ls[i]);

            std::vector<float> layer;
            layer.clear();

            for (int j = 0; j < ls[i]; j++)
            {
                layer.push_back(0);
            }
            neurons.push_back(layer);


            if (i != total_layers - 1)
            {
                layer.clear();
                for (int j = 0; j < ls[i + 1]; j++)
                {
                    float random = (float)(rand() % (maxRand * 100)) / 100;
                    if (rand() % 2)
                        random = -random;
                    layer.push_back(random);
                }
                biases.push_back(layer);

                layer.clear();
                for (int j = 0; j < ls[i] * ls[i + 1]; j++)
                {
                    float random = (float)(rand() % (maxRand * 100)) / 100;
                    if (rand() % 2)
                        random = -random;
                    layer.push_back(random);
                }
                weights.push_back(layer);
            }
        }
    }

    int GetNumLayer()
    {
        return layout.size();
    }

    void PrintMatrices()
    {
        for (int i = 0; i < GetNumLayer(); i++)
        {
            std::cout << "[ ";
            for (auto a : neurons.at(i))
            {
                std::cout << a << ' ';
            }
            std::cout << "] ";

            if (i != 0)
            {
                std::cout << "[ ";
                for (auto a : biases.at(i - 1))
                {
                    std::cout << a << ' ';
                }
                std::cout << "] ";
            }

            if (i != GetNumLayer() - 1)
            {
                std::cout << "[ ";
                for (auto a : weights.at(i))
                {
                    std::cout << a << ' ';
                }
                std::cout << "] ";
            }
            std::cout << "\n\n";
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

    void FeedInput(float a[])
    {
        if (layout.size() == 0)
            return;

        for (int i = 0; i < layout.at(0); i++)
        {
            neurons.at(0).at(i) = a[i];
        }
    }

    void FeedInput(std::vector<float>& a)
    {
        if (layout.size() == 0)
            return;

        neurons.at(0) = a;
    }

    void FeedForward(int layerNum)
    {
        if (layerNum < 0 || layerNum >= GetNumLayer())
            // error: no such layer exists
            return;

        int matRowSize = weights.at(layerNum).size() / layout.at(layerNum + 1);

        // Multiply w&a matrices and add bias matrix, then apply sigmoid function
        for (int i = 0; i < layout.at(layerNum + 1); i++)
        {
            float sum = 0;
            for (int j = 0; j < matRowSize; j++)
            {
                sum += weights.at(layerNum).at(i * matRowSize + j) * neurons.at(layerNum).at(j);
            }
            neurons.at(layerNum + 1).at(i) = AFunc(sum + biases.at(layerNum).at(i));
        }
    }

    void Backprop(float y[], std::vector<std::vector<float>>& dW, std::vector<std::vector<float>>& dB)
    {
        int L = GetNumLayer() - 1;

        std::vector<float> tempW;
        std::vector<float> tempB;
        std::vector<float> curr;
        std::vector<float> prev;
        //std::vector<std::vector<float>> dW;
        //std::vector<std::vector<float>> dB;

        std::vector<float> dC_aL;
        for (int j = 0; j < layout.at(L); j++)
        {
            // Compute two first derivitives
            float z = 0;
            for (int k = 0; k < layout.at(L - 1); k++)
                z += weights.at(L - 1).at(j * layout.at(L - 1) + k) * neurons.at(L - 1).at(k);
            z += biases.at(L - 1).at(j);
            curr.push_back(2 * (neurons.at(L).at(j) - y[j]) * AFuncPrime(z));

            // Compute dW and dB for last layer
            for (int k = 0; k < layout.at(L - 1); k++)
                tempW.push_back(curr.at(j) * neurons.at(L - 1).at(k));

            tempB.push_back(curr.at(j));
        }
        dW.push_back(tempW);
        dB.push_back(tempB);

        for (int i = 1; i < L; i++)
        {
            tempW.clear();
            tempB.clear();
            prev = curr;
            curr.clear();

            for (int k = 0; k < layout.at(L - i); k++)
            {
                float sum = 0;
                for (int j = 0; j < layout.at(L - i + 1); j++)
                {
                    sum += weights.at(L - i).at(j * layout.at(L - i) + k) * prev.at(j);
                }

                float z = 0;
                for (int l = 0; l < layout.at(L - i - 1); l++)
                    z += weights.at(L - i - 1).at(k * layout.at(L - i - 1) + l) * neurons.at(L - i - 1).at(l);
                z += biases.at(L - i - 1).at(k);
                curr.push_back(sum * SigmoidPrime(z));


                for (int l = 0; l < layout.at(L - i - 1); l++)
                    tempW.push_back(curr.at(k) * neurons.at(L - i - 1).at(l));

                tempB.push_back(curr.at(k));
            }

            dW.push_back(tempW);
            dB.push_back(tempB);
        }

    }

    void ApplyChanges(std::vector<std::vector<float>>& dW, std::vector<std::vector<float>>& dB, float eta)
    {
        int L = GetNumLayer() - 1;

        for (int i = 0; i < L; i++)
        {
            for (int j = 0; j < layout.at(i + 1); j++)
            {
                biases.at(i).at(j) -= (dB.at(L - 1 - i).at(j)) * eta;

                for (int k = 0; k < layout.at(i); k++)
                {
                    weights.at(i).at(j * layout.at(i) + k) -= (dW.at(L - 1 - i).at(j * layout.at(i) + k)) * eta;
                }
            }
        }

    }

    float GetCost(float y[])
    {
        float res = 0;

        for (int i = 0; i < layout.at(GetNumLayer() - 1); i++)
        {
            res += (neurons.at(GetNumLayer() - 1).at(i) - y[i]) * (neurons.at(GetNumLayer() - 1).at(i) - y[i]);
        }

        return res;
    }

    bool ValidateOutput(int correct)
    {
        bool res = true;
        for (int i = 0; i < layout.at(GetNumLayer() - 1); i++)
        {
            if (!(neurons.at(GetNumLayer() - 1).at(i) >= 0.5f && i == correct)
                && !(neurons.at(GetNumLayer() - 1).at(i) < 0.5f && i != correct))
                res = false;
        }
        return res;
    }

    std::vector<std::pair<std::vector<float>, uint8_t>> GetData(const char fileImg[], const char fileLabel[])
    {
        std::vector<std::pair<std::vector<float>, uint8_t>> result;

        std::ifstream file(fileImg, std::ios::binary);
        std::ifstream lablesfile(fileLabel, std::ios::binary);
        float* out = new float[28 * 28];
        unsigned char* in = new unsigned char[28 * 28];
        char* c = new char;

        file.seekg(16);
        lablesfile.seekg(8);

        while (1)
        {
            if (!file.read((char*)in, 28 * 28))
                break;
            if (!lablesfile.read((char*)c, 1))
                break;

            std::vector<float> temp;
            std::pair<std::vector<float>, uint8_t> pair;
            temp.clear();

            for (int i = 0; i < 28; i++)
            {
                for (int j = 0; j < 28; j++)
                {
                    //out[i * 28 + j] = (float)in[i * 28 + j] / 255;
                    temp.push_back((float)in[i * 28 + j] / 255);
                }
            }

            pair.first = temp;
            pair.second = unsigned(*c);
            result.push_back(pair);
        }

        return result;
    }

    void RunTest()
    {
        std::string img = "";
        float* out = new float[28 * 28];
        unsigned char* in = new unsigned char[28 * 28];
        char* c = new char;

        std::ifstream file(IMAGE_TEST, std::ios::binary);
        file.seekg(16);
        std::ifstream lablesfile(LABLE_TEST, std::ios::binary);
        lablesfile.seekg(8);

        // std::ofstream log("log.txt");

        int counter = 0;
        int correct = 0;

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

            // std::cout << img;
            // std::cout << unsigned(*c) << '\n';
            // log << img;
            // log << unsigned(*c) << '\n';

            FeedInput(out);
            for (int i = 0; i < GetNumLayer() - 1; i++)
            {
                FeedForward(i);
            }
            for (int i = 0; i < layout.at(GetNumLayer()-1); i++)
            {
                // std::cout << "Probability " << i << ": ";
                // log << "Probability " << i << ": ";
                if (neurons.at(GetNumLayer() - 1).at(i) >= 0.1f)
                {
                    // std::cout << neurons.at(GetNumLayer() - 1).at(i);
                    // log << neurons.at(GetNumLayer() - 1).at(i);
                }
                else
                {
                    // std::cout << '0';
                    // log << '0';
                }
                // std::cout << '\n';
                // log << '\n';
            }
            if (ValidateOutput(unsigned(*c)))
                correct++;

            img = "";
        }

        std::cout << "guessed correctly: " << correct << '/' << counter << " (" << ((float)correct / counter) * 100 << "%)\n";
        // log << "guessed correctly: " << correct << '/' << counter << " (" << ((float)correct / counter) * 100 << "%)\n";
    }

    void RunTraining(std::vector<std::pair<std::vector<float>, uint8_t>>& data, size_t mini_batch_size, float eta = 1.0f)
    {
        std::vector<std::vector<float>> dW;
        std::vector<std::vector<float>> dB;
        std::vector<std::vector<float>> tempW;
        std::vector<std::vector<float>> tempB;

        std::shuffle(std::begin(data), std::end(data), rng);

        int counter = 0;
        float desired[10];

        size_t data_size = data.size();
        for (int s = 0; s < data_size; )
        {
            int m;
            //auto start = std::chrono::system_clock::now();
            for (m = 0; m < mini_batch_size; m++)
            {
                counter++;
                for (int i = 0; i < 10; i++)
                {
                    if (i != data.at(s).second)
                        desired[i] = 0.0f;
                    else
                        desired[i] = 1.0f;
                }

                FeedInput(data.at(s).first);
                for (int i = 0; i < GetNumLayer() - 1; i++)
                {
                    FeedForward(i);
                }
                tempW.clear(); tempB.clear();
                Backprop(desired, tempW, tempB);

                if (dW.size() == 0)
                    tempW.swap(dW);
                else
                {
                    for (int i = 0; i < dW.size(); i++)
                    {
                        for (int j = 0; j < dW.at(i).size(); j++)
                        {
                            dW.at(i).at(j) += tempW.at(i).at(j);
                        }
                    }
                }

                if (dB.size() == 0)
                    tempB.swap(dB);
                else
                {
                    for (int i = 0; i < dB.size(); i++)
                    {
                        for (int j = 0; j < dB.at(i).size(); j++)
                        {
                            dB.at(i).at(j) += tempB.at(i).at(j);
                        }
                    }
                }
                s++;
            }
            
            for (int i = 0; i < dW.size(); i++)
            {
                for (int j = 0; j < dW.at(i).size(); j++)
                {
                    dW.at(i).at(j) /= (m + 1);
                }
            }

            for (int i = 0; i < dB.size(); i++)
            {
                for (int j = 0; j < dB.at(i).size(); j++)
                {
                    dB.at(i).at(j) /= m;
                }
            }

            if (dW.size() == 0 || dB.size() == 0)
                break;
            ApplyChanges(dW, dB, eta);
            dW.clear(); dB.clear();

            /*auto end = std::chrono::system_clock::now();
            std::chrono::duration<double> diff = end - start;
            std::cout << "Time: " << diff.count() << " s\n";*/
            
        }

    }

    void RunTrainingOld(size_t mini_batch_size, float eta = 1.0f)
    {
        std::vector<std::vector<float>> dW;
        std::vector<std::vector<float>> dB;
        std::vector<std::vector<float>> tempW;
        std::vector<std::vector<float>> tempB;

        std::string img = "";
        float* out = new float[28 * 28];
        unsigned char* in = new unsigned char[28 * 28];
        char* c = new char;

        std::ifstream file(IMAGE_TRAIN, std::ios::binary);
        file.seekg(16);
        std::ifstream lablesfile(LABLE_TRAIN, std::ios::binary);
        lablesfile.seekg(8);

        int counter = 0;
        float desired[10];

        while (1)
        {
            int m;
            auto start = std::chrono::system_clock::now();
            for (m = 0; m < mini_batch_size; m++)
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

                //std::cout << img;
                //std::cout << unsigned(*c) << '\n';
                for (int i = 0; i < 10; i++)
                {
                    if (i != unsigned(*c))
                        desired[i] = 0.0f;
                    else
                        desired[i] = 1.0f;
                }

                FeedInput(out);
                for (int i = 0; i < GetNumLayer() - 1; i++)
                {
                    FeedForward(i);
                }
                tempW.clear(); tempB.clear();
                Backprop(desired, tempW, tempB);

                if (dW.size() == 0)
                    tempW.swap(dW);
                else
                {
                    for (int i = 0; i < dW.size(); i++)
                    {
                        for (int j = 0; j < dW.at(i).size(); j++)
                        {
                            dW.at(i).at(j) += tempW.at(i).at(j);
                        }
                    }
                }

                if (dB.size() == 0)
                    tempB.swap(dB);
                else
                {
                    for (int i = 0; i < dB.size(); i++)
                    {
                        //std::cout << dB.size() << "\n";
                        //std::cout << tempB.size() << "\n\n";
                        for (int j = 0; j < dB.at(i).size(); j++)
                        {
                            //std::cout << dB.at(i).size() << "\n";
                            //std::cout << tempB.at(i).size() << "\n";
                            dB.at(i).at(j) += tempB.at(i).at(j);
                        }
                    }
                }

                img = "";

                /*if (counter % 1000 == 0)
                    std::cout << ((float)counter / 60000) * 100 << "%\n";*/
            }
            

            for (int i = 0; i < dW.size(); i++)
            {
                for (int j = 0; j < dW.at(i).size(); j++)
                {
                    dW.at(i).at(j) /= m;
                }
            }

            for (int i = 0; i < dB.size(); i++)
            {
                for (int j = 0; j < dB.at(i).size(); j++)
                {
                    dB.at(i).at(j) /= m;
                }
            }

            if (dW.size() == 0 || dB.size() == 0)
                break;
            ApplyChanges(dW, dB, eta);
            dW.clear(); dB.clear();

            if (file.eof())
                break;
            if (lablesfile.eof())
                break;

            auto end = std::chrono::system_clock::now();
            std::chrono::duration<double> diff = end - start;
            std::cout << "Time: " << diff.count() << " s\n";
        }
        //std::cout << "total images: " << counter << '\n';

    }

    void SaveNetwork()
    {
        std::ofstream file(SAVEFILE);

        file << GetNumLayer() << '\n';

        for (int i = 0; i < GetNumLayer(); i++)
        {
            file << layout.at(i);
            if (i != GetNumLayer() - 1)
                file << ' ';
            else
                file << '\n';
        }

        for (int i = 0; i < GetNumLayer() - 1; i++)
        {
            for (int j = 0; j < biases.at(i).size(); j++)
            {
                file << biases.at(i).at(j);
                if (j != biases.at(i).size() - 1)
                    file << ' ';
                else
                    file << '\n';
            }
        }

        for (int i = 0; i < GetNumLayer() - 1; i++)
        {
            for (int j = 0; j < weights.at(i).size(); j++)
            {
                file << weights.at(i).at(j);
                if (j != weights.at(i).size() - 1)
                    file << ' ';
                else
                    file << '\n';
            }
        }
    }

    void LoadNetwork()
    {
        std::ifstream file(SAVEFILE);
        int n;

        if (!file.is_open())
        {
            std::cout << "Can't open a savefile\n";
            return;
        }

        file >> n;
        if (file.fail())
        {
            std::cout << "Error reading a savefile\n";
            return;
        }

        // layout
        layout.clear();
        for (int i = 0; i < n; i++)
        {
            int input;
            file >> input;
            if (file.fail())
            {
                std::cout << "Error reading a savefile\n";
                return;
            }
            layout.push_back(input);
        }

        // biases
        biases.clear();
        for (int i = 0; i < n - 1; i++)
        {
            std::vector<float> temp;
            biases.push_back(temp);

            for (int j = 0; j < layout.at(i + 1); j++)
            {
                float input;
                file >> input;
                if (file.fail())
                {
                    std::cout << "Error reading a savefile\n";
                    return;
                }
                biases.at(i).push_back(input);
            }
        }

        // weights
        weights.clear();
        for (int i = 0; i < n - 1; i++)
        {
            std::vector<float> temp;
            weights.push_back(temp);

            for (int j = 0; j < layout.at(i) * layout.at(i + 1); j++)
            {
                float input;
                file >> input;
                if (file.fail())
                {
                    std::cout << "Error reading a savefile\n";
                    return;
                }
                weights.at(i).push_back(input);
            }
        }

        
        AFunc = Sigmoid;
        AFuncPrime = SigmoidPrime;

       
        neurons.clear();
        std::vector<float> layer;

        for (int i = 0; i < n; i++)
        {
            for (int j = 0; j < layout.at(i); j++)
            {
                layer.push_back(0);
            }
            neurons.push_back(layer);
            layer.clear();
        }
    }
};
