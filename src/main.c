#include "base/base.h"

#include <stdio.h>
#include <math.h>

#define ASSERT_NOT_NAN(x) do { ASSERT((x) == (x)); ASSERT((x) != (-INFINITY)); } while (0)

f32 Sigmoid(f32 x)
{
    f32 result = 1 / (1 + expf(-x));
    ASSERT_NOT_NAN(result);
    return result;
}

f32 SigmoidPrime(f32 x)
{
    f32 S = Sigmoid(x);
    f32 result = S * (1 - S);
    ASSERT_NOT_NAN(result);
    return result;
}

f32 lReLU(f32 x)
{
    f32 result = x < 0 ? 0.01f * x : x;
    return result;
}

f32 lReLUPrime(f32 x)
{
    f32 result = x < 0 ? 0.01f : 1;
    return result;
}

typedef struct Network Network;
struct Network
{
    u32 layer_count;
    u32 *layout;
    f32 *neurons;
    f32 *weights;
    f32 *biases;
};

static void CreateNetwork(MemoryArena *arena, Network *network)
{
    u32 layers[] = {28 * 28, 16, 16, 10};
    // u32 layers[] = {28 * 28, 100, 10}; // 97.5+ accuracy

    u32 total_layers = ARRAY_LENGTH(layers);
    
    u32 *layout = ArenaPushArray(arena, total_layers, u32);
    
    u32 neuron_count = 0;
    u32 weight_count = 0;
    for (int i = 0; i < total_layers; i++)
    {
        layout[i] = layers[i];
        neuron_count += layers[i];

        if (i != 0)
        {
            weight_count += layers[i-1] * layers[i];
        }
    }

    u32 bias_count = neuron_count - layout[0];

    f32 *neurons = ArenaPushArray(arena, neuron_count, f32);
    f32 *biases = ArenaPushArrayNoZero(arena, bias_count, f32);
    f32 *weights = ArenaPushArrayNoZero(arena, weight_count, f32);

    // NOTE: constant seed for debugging
    random_series entropy = {0xF7A46B51};

    for (int i = 0; i < bias_count; i++)
    {
        biases[i] = Random01(&entropy) * 2.0f - 1.0f;
    }

    u32 w_counter = 0;
    for (int i = 1; i < total_layers; i++)
    {
        f32 limit = sqrtf(6.0f / (layout[i-1] + layout[i]));
        for (int j = 0; j < layout[i]*layout[i-1]; j++)
        {
            weights[w_counter++] = Random01(&entropy) * 2.0f * limit - limit;
        }
        
    }
    ASSERT(w_counter == weight_count);

    network->layer_count = total_layers;
    network->layout = layout;
    network->neurons = neurons;
    network->weights = weights;
    network->biases = biases;
}

#include <windows.h>
string ReadEntireFile(MemoryArena *arena, string dir, string filename)
{
    string contents = {};

    // TODO: check correctness of the file path? (no extra slashes)    
    string complete_path = Concat(arena, dir, filename);

    const char *complete_path_cstr = StringToCString(arena, complete_path);
    
    HANDLE file = CreateFileA(
        (LPCSTR)complete_path_cstr,
        GENERIC_READ,
        FILE_SHARE_READ,
        0,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        0
    );

    if (file != INVALID_HANDLE_VALUE)
    {
        LARGE_INTEGER size;
        if (GetFileSizeEx(file, &size))
        {
            u64 bytes_read_total = 0;
            u32 bytes_read = 0;
            contents.data = ArenaPushArray(arena, size.QuadPart, u8);
            while (bytes_read_total < (u64)size.QuadPart)
            {
                u64 remaining = (size_t)size.QuadPart - bytes_read_total;
                DWORD to_read = (remaining > 0xFFFFFFFFu) ? 0xFFFFFFFFu : (DWORD)remaining;

                if (!ReadFile(file, (BYTE *)contents.data + bytes_read_total, to_read,
                              (LPDWORD)&bytes_read, 0))
                {
                    break;
                }

                if (bytes_read == 0)
                {
                    break;
                }

                bytes_read_total += bytes_read;
            }
            contents.count = bytes_read_total;

            ASSERT(size.QuadPart == bytes_read_total);

            CloseHandle(file);
        }
    }
    else
    {
        INVALID_CODE_PATH;
    }

    return contents;
}

typedef struct get_data_result get_data_result;
struct get_data_result
{
    u32 count;
    u8 *images;
    u8 *labels;
};

static get_data_result GetData(MemoryArena *arena, string image_file, string label_file)
{
    string images = ReadEntireFile(arena, STRING(""), image_file);
    string labels = ReadEntireFile(arena, STRING(""), label_file);

    // NOTE: skip the headers
    images.data += 16;
    images.count -= 16;
    
    labels.data += 8;
    labels.count -= 8;

    u32 image_count = images.count / (28*28);
    u32 label_count = labels.count;
    ASSERT(image_count == label_count);

    get_data_result result;
    result.count = image_count;
    result.images = images.data;
    result.labels = labels.data;
    return result;
}

static void FeedInput(Network *network, u8 *bytes)
{
    u32 input_count = network->layout[0];
    for (int i = 0; i < input_count; i++)
    {
        network->neurons[i] = ((f32)bytes[i]) / 255.f;
    }
}

typedef struct neuron_array neuron_array;
struct neuron_array
{
    u32 count;
    f32 *data;
};
typedef struct weight_array weight_array;
struct weight_array
{
    u32 count;
    f32 *data;
};
typedef struct bias_array bias_array;
struct bias_array
{
    u32 count;
    f32 *data;
};

static neuron_array NeuronsAtLayer(Network *network, u32 index)
{
    ASSERT(index < network->layer_count);
    u32 skip_neurons = 0;
    for (int i = 0; i < index; i++)
    {
        skip_neurons += network->layout[i];
    }
    neuron_array result = { network->layout[index], network->neurons + skip_neurons };
    return result;
}
static bias_array BiasesAtLayer(Network *network, u32 index)
{
    ASSERT(index != 0);
    ASSERT(index < network->layer_count);
    u32 skip = 0;
    for (int i = 1; i < index; i++)
    {
        skip += network->layout[i];
    }
    bias_array result = { network->layout[index], network->biases + skip };
    return result;
}
static weight_array WeightsForNeuron(Network *network, u32 layer_index, u32 neuron_index)
{
    ASSERT(layer_index != 0);
    ASSERT(layer_index < network->layer_count);
    u32 skip = 0;
    for (int i = 1; i < layer_index; i++)
    {
        skip += network->layout[i] * network->layout[i-1];
    }
    skip += network->layout[layer_index-1] * neuron_index;
    weight_array result = { network->layout[layer_index-1], network->weights + skip };
    return result;
}

static void FeedForward(Network *network, u32 source_layer_index)
{
    neuron_array prev_neurons = NeuronsAtLayer(network, source_layer_index);
    neuron_array next_neurons = NeuronsAtLayer(network, source_layer_index+1);
    bias_array biases = BiasesAtLayer(network, source_layer_index+1);
    for (int i = 0; i < next_neurons.count; i++)
    {
        float sum = 0;
        weight_array weights = WeightsForNeuron(network, source_layer_index+1, i);
        for (int j = 0; j < weights.count; j++)
        {
            sum += weights.data[j] * prev_neurons.data[j];
        }
        next_neurons.data[i] = Sigmoid(sum + biases.data[i]);
    }
}

typedef struct gradient gradient;
struct gradient
{
    // NOTE: Stored from output layer to input, i.e. reverse layer order from
    // how neural network is stored
    weight_array dW;
    bias_array dB;
};

static gradient AllocateGradient(MemoryArena *arena, Network *network)
{
    u32 weight_count = 0;
    u32 bias_count = 0;
    for (int i = 1; i < network->layer_count; i++)
    {
        weight_count += network->layout[i]*network->layout[i-1];
        bias_count += network->layout[i];
    }
    weight_array dW;
    dW.count = weight_count;
    dW.data = ArenaPushArray(arena, weight_count, f32);
    bias_array dB;
    dB.count = bias_count;
    dB.data = ArenaPushArray(arena, bias_count, f32);

    gradient result = {dW, dB};
    return result;
}

static gradient Backprop(MemoryArena *arena, Network *network, f32 *desired)
{
    gradient result = AllocateGradient(arena, network);
    weight_array dW = result.dW;
    bias_array dB = result.dB;
    
    u32 w_counter = 0;
    u32 b_counter = 0;
    
    u32 last_layer_index = network->layer_count - 1;
    neuron_array neurons = NeuronsAtLayer(network, last_layer_index);
    neuron_array prev_neurons = NeuronsAtLayer(network, last_layer_index-1);
    bias_array biases = BiasesAtLayer(network, last_layer_index);

    // temp memory
    f32 temp1[4096];
    f32 temp2[4096];
    f32 *curr = temp1;
    f32 *prev;
    
    for (int j = 0; j < neurons.count; j++)
    {
        weight_array weights = WeightsForNeuron(network, last_layer_index, j);
        f32 z = 0;
        for (int k = 0; k < weights.count; k++)
        {
            z += weights.data[k] * prev_neurons.data[k];
        }
        z += biases.data[j];

        curr[j] = 2 * (neurons.data[j] - desired[j]) * SigmoidPrime(z);
        dB.data[b_counter++] = curr[j];

        ASSERT_NOT_NAN(curr[j]);

        for (int k = 0; k < network->layout[last_layer_index-1]; k++)
        {
            dW.data[w_counter++] = curr[j] * prev_neurons.data[k];
        }
    }
    
    for (int layer_index = last_layer_index-1; layer_index >= 1; layer_index--)
    {
        prev = curr;
        curr = (curr == temp1) ? temp2 : temp1;
        //ZeroMemorySize(4096, curr);

        prev_neurons = NeuronsAtLayer(network, layer_index-1);
        biases = BiasesAtLayer(network, layer_index);
        for (int k = 0; k < network->layout[layer_index]; k++)
        {
            
            f32 sum = 0;
            for (int j = 0; j < network->layout[layer_index+1]; j++)
            {
                weight_array weights = WeightsForNeuron(network, layer_index+1, j);
                sum += weights.data[k] * prev[j];
                ASSERT_NOT_NAN(prev[j]);
                ASSERT_NOT_NAN(sum);
            }

            weight_array weights = WeightsForNeuron(network, layer_index, k);
            f32 z = 0;
            for (int l = 0; l < weights.count; l++)
            {
                z += weights.data[l] * prev_neurons.data[l];
            }
            z += biases.data[k];
            curr[k] = sum * SigmoidPrime(z);

            ASSERT_NOT_NAN(curr[k]);

            for (int l = 0; l < weights.count; l++)
            {
                dW.data[w_counter++] = curr[k] * prev_neurons.data[l];
                ASSERT(k < prev_neurons.count);
            }
            dB.data[b_counter++] = curr[k];
        }
    }

    ASSERT(b_counter == dB.count);
    ASSERT(w_counter == dW.count);

    return result;
}

static void ApplyChanges(Network *network, gradient grad, f32 eta)
{
    u32 last_layer_index = network->layer_count-1;
    u32 bias_counter = 0;
    u32 weight_counter = 0;

    for (int layer_index = last_layer_index; layer_index >= 1; layer_index--)
    {
        bias_array biases = BiasesAtLayer(network, layer_index);
        for (int j = 0; j < biases.count; j++)
        {
            biases.data[j] -= grad.dB.data[bias_counter++] * eta;

            weight_array weights = WeightsForNeuron(network, layer_index, j);
            for (int k = 0; k < weights.count; k++)
            {
                weights.data[k] -= grad.dW.data[weight_counter++] * eta;
            }
        }
        
    }

    ASSERT(bias_counter == grad.dB.count);
    ASSERT(weight_counter == grad.dW.count);
}

static void RunTraining(MemoryArena *arena, Network *network, get_data_result data, u64 mini_batch_size, f32 eta)
{
    u8 *images = data.images;
    u8 *labels = data.labels;
    for (int data_index = 0; data_index < data.count;)
    {
        TempMemory temp1 = BeginTempMemory(arena);
        gradient accumulator = AllocateGradient(arena, network);

        int m;
        for (m = 0; m < mini_batch_size; m++)
        {
            // u32 image_index = data_index;
            u32 image_index = QuickRandomU32() % data.count;
            float desired[10] = {};
            desired[labels[image_index]] = 1.0f;
            FeedInput(network, images + 28*28*image_index);
            for (int i = 0; i < network->layer_count - 1; i++)
            {
                FeedForward(network, i);
            }

            TempMemory temp2 = BeginTempMemory(arena);
            gradient grad = Backprop(arena, network, desired);

            for (int i = 0; i < accumulator.dW.count; i++)
            {
                accumulator.dW.data[i] += grad.dW.data[i];
            }
            for (int i = 0; i < accumulator.dB.count; i++)
            {
                accumulator.dB.data[i] += grad.dB.data[i];
            }

            EndTempMemory(temp2);

            data_index++;
            if (data_index % 1000 == 1)
            {
                u32 percentage = (u32)((f64)data_index / (f64)data.count * 100.0);
                printf("Train progress: %d%%\r", percentage);
            }
            if (data_index >= data.count)
            {
                break;
            }
        }

        for (int i = 0; i < accumulator.dW.count; i++)
        {
            accumulator.dW.data[i] /= m+1;
        }
        for (int i = 0; i < accumulator.dB.count; i++)
        {
            accumulator.dB.data[i] /= m+1;
        }

        ApplyChanges(network, accumulator, eta);
        EndTempMemory(temp1);
    }

    printf("Done training.\n");
}

static i32 GetAnswer(Network *network)
{
    neuron_array output = NeuronsAtLayer(network, network->layer_count-1);
    i32 answer = 0;
    f32 max_value = output.data[0];
    for (int i = 1; i < output.count; i++)
    {
        if (output.data[i] > max_value)
        {
            max_value = output.data[i];
            answer = i;
        }
    }

    return answer;
}

static void RunTest(Network *network, get_data_result data)
{
    u8 *images = data.images;
    u8 *labels = data.labels;
    u32 correct = 0;
    for (int data_index = 0; data_index < data.count; data_index++)
    {
        u32 image_index = data_index;
        FeedInput(network, images + 28*28*image_index);
        for (int i = 0; i < network->layer_count - 1; i++)
        {
            FeedForward(network, i);
        }
        neuron_array output = NeuronsAtLayer(network, network->layer_count-1);
        for (int i = 0; i < output.count; i++)
        {
            //printf("Probability %d: %f\n", i, output.data[i]);
        }
        // printf("Correct answer: %d\n", labels[image_index]);
        u32 answer = GetAnswer(network);
        if (answer != -1)
        {
            // printf("NN guessed: %d\n", answer);
            if (answer == labels[image_index])
            {
                correct++;
            }
        }
    }
    printf("Test over! Correct: %d / %d (%f%%)\n", correct, data.count, (f32)correct/(f32)data.count*100.0f);
}

int main()
{
    string IMAGE_TRAIN = STRING("train-images.idx3-ubyte");
    string LABLE_TRAIN = STRING("train-labels.idx1-ubyte");
    string IMAGE_TEST = STRING("t10k-images.idx3-ubyte");
    string LABLE_TEST = STRING("t10k-labels.idx1-ubyte");

    string SAVEFILE = STRING("network-save2");
    
    u64 arena_size = MEGABYTES(500);
    void *arena_base = VirtualAlloc(0, arena_size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    MemoryArena arena = Arena(arena_size, arena_base);
    
    Network network;
    CreateNetwork(&arena, &network);
    get_data_result data = GetData(&arena, IMAGE_TRAIN, LABLE_TRAIN);
    get_data_result test_data = GetData(&arena, IMAGE_TEST, LABLE_TEST);

    for (int i = 0; i < 20; i++)
    {
        printf("==================\n");
        printf("Epoch #%d\n", i+1);
        RunTraining(&arena, &network, data, 30, 1.0f);
        RunTest(&network, test_data);
    }
    
    return 0;
}
