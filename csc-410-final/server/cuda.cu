#include <cstdio>
#include <cstdlib>
#include <thread>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <vector>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <cuda_runtime.h>
#include <system_error>

constexpr int INPUT = 784;
constexpr int HIDDEN = 128;
constexpr int OUTPUT = 10;
constexpr int COUNT = 10000;

constexpr int NUM_THREADS = 1;
constexpr int TILE = 16;

#ifndef BATCH_SIZE
#define BATCH_SIZE 64
#endif

#ifndef NUM_USERS
#define NUM_USERS 128
#endif

constexpr int CAPACITY = BATCH_SIZE;

static_assert(NUM_USERS > 0 && NUM_USERS <= COUNT);
static_assert(BATCH_SIZE > 0 && BATCH_SIZE <= COUNT);

struct Request {
    int user;
    int image;
};

struct Reply {
    int digit = -1;
    std::condition_variable ready;
};

std::queue<Request> pending;
Reply replies[NUM_USERS];
std::mutex queue_mutex;
std::condition_variable not_empty;
std::condition_variable not_full;

bool closing = false;


void read_file(
    const char* path,
    void* destination,
    std::streamsize bytes
) {
    std::ifstream file(path, std::ios::binary);

    if (!file.read(static_cast<char*>(destination), bytes)
        || file.peek() != EOF) {

        printf("Error reading %s\n", path);
        exit(1);
    }
}

int argmax(const float* scores) {
    int best = 0;
    for (int i=1; i<OUTPUT; i++){
        if (scores[i] > scores[best]){
            best = i;
        }
    }
    return best;
}

void client(int user, int* digits) {
    Reply& reply = replies[user];
    for (int n = user; n < COUNT; n += NUM_USERS) {
        std::unique_lock<std::mutex> lock(queue_mutex);
        while (pending.size() >= CAPACITY) {
            not_full.wait(lock);
        }
        pending.push({user, n});
        not_empty.notify_one();
        while (reply.digit == -1) {
            reply.ready.wait(lock);
        }
        digits[n] = reply.digit;
        reply.digit = -1;
    }
}

void check(cudaError_t status) {

    if (status != cudaSuccess) {

        std::fprintf(
            stderr,
            "CUDA error: %s\n",
            cudaGetErrorString(status)
        );

        std::exit(1);
    }
}

__global__ void normalize(
    const unsigned char* images,
    float* x,
    int n
) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;

    if (i < n) {
        x[i] = images[i] / 255.0f;
    }
}
__global__ void dense_gpu(
    const float* x,
    const float* weights,
    const float* bias,
    float* y,
    int batch,
    int inputs,
    int outputs,
    bool relu
) {
    __shared__ float tileX[TILE][TILE];
    __shared__ float tileW[TILE][TILE];
    int tx = threadIdx.x;
    int ty = threadIdx.y;
    int row = blockIdx.y * TILE + ty;
    int col = blockIdx.x * TILE + tx;
    float sum = (col < outputs) ? bias[col] : 0.0f;
    for (int base = 0; base < inputs; base += TILE) {
        int xCol = base + tx;
        int wRow = base + ty;
        tileX[ty][tx] =
            (row < batch && xCol < inputs)
            ? x[row * inputs + xCol]
            : 0.0f;
        tileW[ty][tx] =
            (wRow < inputs && col < outputs)
            ? weights[wRow * outputs + col]
            : 0.0f;
        __syncthreads();

        for (int k = 0; k < TILE; k++) {
            sum += tileX[ty][k] * tileW[k][tx];
        }
        __syncthreads();
    }
    if (row < batch && col < outputs) {
        if (relu && sum < 0.0f) {
            sum = 0.0f;
        }
        y[row * outputs + col] = sum;
    }
}

void worker(
    const unsigned char* images,
    const float* model,
    float* all_scores
) {
    unsigned char* d_images;
    float* d_model;
    float* d_x;
    float* d_hidden;
    float* d_scores;
    size_t model_bytes = (
        INPUT * HIDDEN +
        HIDDEN +
        HIDDEN * OUTPUT +
        OUTPUT
    ) * sizeof(float);
    check(cudaMalloc(
        &d_model,
        model_bytes
    ));

    check(cudaMalloc(
        &d_images,
        BATCH_SIZE * INPUT * sizeof(unsigned char)
    ));

    check(cudaMalloc(
        &d_x,
        BATCH_SIZE * INPUT * sizeof(float)
    ));

    check(cudaMalloc(
        &d_hidden,
        BATCH_SIZE * HIDDEN * sizeof(float)
    ));

    check(cudaMalloc(
        &d_scores,
        BATCH_SIZE * OUTPUT * sizeof(float)
    ));
    check(cudaMemcpy(
        d_model,
        model,
        model_bytes,
        cudaMemcpyHostToDevice
    ));
    const float* w1 = d_model;
    const float* b1 = w1 + INPUT * HIDDEN;
    const float* w2 = b1 + HIDDEN;
    const float* b2 = w2 + HIDDEN * OUTPUT;
    dim3 block(TILE, TILE);
    std::vector<Request> requests(BATCH_SIZE);

    std::vector<unsigned char> packed(
        BATCH_SIZE * INPUT
    );

    std::vector<float> results(
        BATCH_SIZE * OUTPUT
    );
    int processed = 0;
    int batches = 0;
    int largest = 0;
    while (true) {
        int batch = 0;
        {
            std::unique_lock<std::mutex> lock(queue_mutex);
            while (pending.empty() && !closing) {
                not_empty.wait(lock);
            }
            if (pending.empty() && closing) {
                break;
            }
            while (!pending.empty() && batch < BATCH_SIZE) {

                requests[batch] = pending.front();

                pending.pop();

                batch++;
            }
        }
        not_full.notify_all();
        for (int r = 0; r < batch; r++) {

            int id = requests[r].image;

            std::copy_n(
                images + id * INPUT,
                INPUT,
                packed.data() + r * INPUT
            );
        }

        int pixels = batch * INPUT;
        check(cudaMemcpy(
            d_images,
            packed.data(),
            pixels * sizeof(unsigned char),
            cudaMemcpyHostToDevice
        ));
        normalize<<<(pixels + 255) / 256, 256>>>(
            d_images,
            d_x,
            pixels
        );

        check(cudaGetLastError());
        dim3 grid1(
            (HIDDEN + TILE - 1) / TILE,
            (batch + TILE - 1) / TILE
        );

        dense_gpu<<<grid1, block>>>(
            d_x,
            w1,
            b1,
            d_hidden,
            batch,
            INPUT,
            HIDDEN,
            true
        );

        check(cudaGetLastError());
        dim3 grid2(
            (OUTPUT + TILE - 1) / TILE,
            (batch + TILE - 1) / TILE
        );

        dense_gpu<<<grid2, block>>>(
            d_hidden,
            w2,
            b2,
            d_scores,
            batch,
            HIDDEN,
            OUTPUT,
            false
        );

        check(cudaGetLastError());
        check(cudaMemcpy(
            results.data(),
            d_scores,
            batch * OUTPUT * sizeof(float),
            cudaMemcpyDeviceToHost
        ));
        for (int r = 0; r < batch; r++) {
            Request req = requests[r];
            const float* scores =
                results.data() + r * OUTPUT;
            std::copy_n(
                scores,
                OUTPUT,
                all_scores + req.image * OUTPUT
            );
            int digit = argmax(scores);

            Reply& reply = replies[req.user];
            {
                std::lock_guard<std::mutex> lock(queue_mutex);

                reply.digit = digit;
            }
            reply.ready.notify_one();
        }
        processed += batch;
        batches++;
        largest = std::max(largest, batch);
    }
    std::printf(
        "Processed %d requests in %d batches. "
        "Largest batch = %d\n",
        processed,
        batches,
        largest
    );
    check(cudaFree(d_scores));
    check(cudaFree(d_hidden));
    check(cudaFree(d_x));
    check(cudaFree(d_images));
    check(cudaFree(d_model));
}

int main() {
    std::vector<float> model(
        INPUT * HIDDEN + HIDDEN +
        HIDDEN * OUTPUT + OUTPUT
    );
    std::vector<unsigned char> images(COUNT * INPUT);
    std::vector<unsigned char> labels(COUNT);
    std::vector<float> reference(COUNT * OUTPUT);

    read_file(
        "data/weights.bin",
        model.data(),
        model.size() * sizeof(float)
    );

    read_file(
        "data/images.bin",
        images.data(),
        images.size()
    );

    read_file(
        "data/labels.bin",
        labels.data(),
        labels.size()
    );

    read_file(
        "data/scores.bin",
        reference.data(),
        reference.size() * sizeof(float)
    );
    std::vector<float> all_scores(COUNT * OUTPUT, NAN);
    std::vector<int> digits(COUNT, -1);
    std::vector<std::thread> workers;
    std::vector<std::thread> clients;
    workers.reserve(NUM_THREADS);
    clients.reserve(NUM_USERS);
    bool started = true;
    try {
        for (int t = 0; t < NUM_THREADS; t++) {
            workers.emplace_back(
                worker,
                images.data(),
                model.data(),
                all_scores.data()
            );
        }
        for (int u = 0; u < NUM_USERS; u++) {
            clients.emplace_back(
                client,
                u,
                digits.data()
            );
        }
    }
    catch (const std::system_error& e) {
        std::fprintf(
            stderr,
            "Thread creation failed: %s\n",
            e.what()
        );
        started = false;
    }
    for (auto& c : clients) {
        c.join();
    }
    {
        std::lock_guard<std::mutex> lock(queue_mutex);
        closing = true;
    }
    not_empty.notify_all();
    for (auto& w : workers) {
        w.join();
    }
    if (!started) {
        return 1;
    }
        int correct = 0;
        int agreement = 0;
        int failed_scores = 0;
        float max_error = 0.0f;
        for (int n = 0; n < COUNT; n++) {
            const float* scores = &all_scores[n * OUTPUT];
            int digit = digits[n];
            const float* expected = &reference[n * OUTPUT];
            if (digit == labels[n]) {
                correct++;
            }

            if (digit == argmax(expected)) {
                agreement++;
            }
            for (int j = 0; j < OUTPUT; j++) {
                float error = std::fabs(
                    scores[j] - expected[j]
                );
                if (!std::isfinite(error) || error > 0.0001f) {
                    failed_scores++;
                }
                max_error = std::max(max_error, error);
            }
        }
        printf("Accuracy: %.2f%%\n",
            100.0 * correct / COUNT);
        printf("Python agreement: %d/%d\n",
            agreement, COUNT);
        printf("Maximum error: %.8g\n", max_error);
        printf("Failed scores: %d\n", failed_scores);
        return (agreement == COUNT && failed_scores == 0)
            ? 0 : 1;
    }
