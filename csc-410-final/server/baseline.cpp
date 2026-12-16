#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <vector>

constexpr int INPUT = 784;
constexpr int HIDDEN = 128;
constexpr int OUTPUT = 10;
constexpr int COUNT = 10000;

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

    int correct = 0;
    int agreement = 0;
    int failed_scores = 0;
    float max_error = 0.0f;
    for (int n = 0; n < COUNT; n++) {
        float scores[OUTPUT];
        forward(
            &images[n * INPUT],
            model.data(),
            scores
        );
        int digit = argmax(scores);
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
