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

constexpr int INPUT = 784;
constexpr int HIDDEN = 128;
constexpr int OUTPUT = 10;
constexpr int COUNT = 10000;

// number of threads
#ifndef NUM_THREADS
#define NUM_THREADS 4
#endif
static_assert(NUM_THREADS > 0 && NUM_THREADS <= COUNT);

// number of virtual users
#ifndef NUM_USERS
#define NUM_USERS 8
#endif
constexpr int CAPACITY = 4;
static_assert(NUM_USERS > 0 && NUM_USERS <= COUNT);
static_assert(CAPACITY > 0);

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

void dense(
    const float* x,
    const float* weights,
    const float* bias,
    float* y,
    int inputs,
    int outputs
){
    for (int j = 0; j < outputs; j++) {
        y[j] = bias[j];
    }
    for (int i = 0; i < inputs; i++) {
        for (int j = 0; j < outputs; j++) {
            y[j] += x[i] * weights[i * outputs + j];
        }
    }
}
void forward(
    const unsigned char* image,
    const float* model,
    float* scores
){
    const float* w1 = model;
    const float* b1 = w1 + INPUT * HIDDEN;
    const float* w2 = b1 + HIDDEN;
    const float* b2 = w2 + HIDDEN * OUTPUT;
    float x[INPUT];
    float hidden[HIDDEN];
    for (int i = 0; i < INPUT; i++) {
        x[i] = image[i] / 255.0f;
    }
    dense(x, w1, b1, hidden, INPUT, HIDDEN);
    for (int i = 0; i < HIDDEN; i++) {
        hidden[i] = std::max(0.0f, hidden[i]);
    }
    dense(hidden, w2, b2, scores, HIDDEN, OUTPUT);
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
void worker(
    const unsigned char* images,
    const float* model,
    float* all_scores
) {
    while (true) {
        std::unique_lock<std::mutex> lock(queue_mutex);
        while (pending.empty() && !closing) {
            not_empty.wait(lock);
        }
        if (pending.empty() && closing) {
            return;
        }
        Request req = pending.front();
        pending.pop();
        lock.unlock();
        not_full.notify_one();
        float* scores = &all_scores[req.image * OUTPUT];

        forward(
            &images[req.image * INPUT],
            model,
            scores
        );
        int digit = argmax(scores);
        lock.lock();
        Reply& reply = replies[req.user];
        reply.digit = digit;
        reply.ready.notify_one();
    }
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
